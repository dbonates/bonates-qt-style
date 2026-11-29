#include "panels.h"
#include "panel_style.h"

#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QHBoxLayout>
#include <QLayout>
#include <QMainWindow>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QSet>
#include <QTabBar>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <memory>

using namespace PanelTokens;

namespace {
// QMainWindow's tab bars store the dock's identity in tabData. Compare it
// against known live docks; never dereference data supplied by a tab bar.
using KnownDocks = QList<QPointer<QDockWidget>>;

QList<QTabBar *> knownTabBars(QMainWindow *window, const KnownDocks &docks) {
    QSet<QTabBar *> bars;
    QSet<QWidget *> hosts;
    hosts.insert(window);
    for (const auto &dock : docks) if (dock && dock->window()) hosts.insert(dock->window());
    for (auto *host : hosts)
        for (auto *bar : host->findChildren<QTabBar *>()) bars.insert(bar);
    return bars.values();
}

QDockWidget *dockForTab(QTabBar *bar, const KnownDocks &docks, QMainWindow *window, int index, bool allowGeometry = true) {
    if (!bar || !window || index < 0 || index >= bar->count()) return nullptr;
    const quintptr id = bar->tabData(index).value<quintptr>();
    for (const auto &known : docks) {
        auto *dock = known.data();
        if (dock && id && id == reinterpret_cast<quintptr>(dock)) return dock;
    }
    if (!allowGeometry) return nullptr;
    // If a Qt version uses another tab-data representation, identify the
    // visible dock in this tab bar's group by its geometry, not its title.
    const QRect tabs(bar->mapToGlobal(QPoint()), bar->size());
    for (const auto &known : docks) {
        auto *dock = known.data();
        if (!dock) continue;
        if (dock->isFloating() || window->tabifiedDockWidgets(dock).isEmpty() || dock->visibleRegion().isEmpty()) continue;
        const QRect rect(dock->mapToGlobal(QPoint()), dock->size());
        if (rect.left() <= tabs.right() && rect.right() >= tabs.left()
            && qAbs(rect.top() - tabs.bottom()) <= 8) return dock;
    }
    return nullptr;
}

// Qt omits an area's resize seam when a tab group has no visible body.
// Paint only that missing seam; keep input routed to the normal dock layout.
class CollapsedDockSeam final : public QWidget {
public:
    CollapsedDockSeam(QWidget *parent, Qt::Orientation orientation)
        : QWidget(parent), orientation(orientation) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        hide();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        BonatesQtStyle::drawGroove(&painter, rect(), orientation);
    }
private:
    Qt::Orientation orientation;
};

class PanelGroupController : public QObject {
public:
    PanelGroupController(QMainWindow *window, const KnownDocks &docks) : QObject(window), window(window), docks(docks) {
        for (int i = 0; i < 4; ++i) {
            auto *seam = new CollapsedDockSeam(window, i < 2 ? Qt::Vertical : Qt::Horizontal);
            seam->setObjectName(QStringLiteral("bonatesCollapsedDockSeam%1").arg(i));
            seams.append(seam);
        }
        window->installEventFilter(this);
    }

    QVariantList saveCollapsed() const {
        QVariantList result;
        for (const auto &group : groups) {
            QStringList names, hidden;
            for (const auto &member : group.members)
                if (member.dock && !member.dock->objectName().isEmpty()) {
                    names.append(member.dock->objectName());
                    if (member.wasHidden) hidden.append(member.dock->objectName());
                }
            if (names.size() == group.members.size())
                result.append(QVariantMap{{"members", names}, {"height", group.height},
                                          {"geometry", group.geometry}, {"hidden", hidden}});
        }
        return result;
    }

    void restoreCollapsed(const QVariantList &state) {
        while (!groups.isEmpty()) expand(groups.size() - 1, false);
        for (const auto &item : state) {
            const auto entry = item.toMap();
            const auto names = entry.value("members").toStringList();
            if (names.isEmpty()) continue;
            QDockWidget *first = nullptr;
            for (const auto &dock : docks)
                if (dock && dock->objectName() == names.first()) { first = dock; break; }
            if (!first || groupFor(first) >= 0) continue;
            QStringList current{first->objectName()};
            for (auto *dock : window->tabifiedDockWidgets(first)) current.append(dock->objectName());
            auto expected = names;
            current.sort(); expected.sort();
            if (current != expected) continue;
            QTabBar *bar = nullptr;
            if (names.size() > 1) {
                for (auto *candidate : knownTabBars(window, docks)) {
                    for (int i = 0; i < candidate->count(); ++i)
                        if (dockForTab(candidate, docks, window, i, false) == first) { bar = candidate; break; }
                    if (bar) break;
                }
            }
            toggle(first, bar);
            const int index = groupFor(first);
            if (index >= 0) {
                const auto hidden = entry.value("hidden").toStringList();
                for (auto &member : groups[index].members)
                    if (member.dock) member.wasHidden = hidden.contains(member.dock->objectName());
                const int height = entry.value("height").toInt();
                if (height > 0) groups[index].height = height;
                const QRect geometry = entry.value("geometry").toRect();
                if (geometry.isValid()) groups[index].geometry = geometry;
            }
        }
    }

    void setRefresh(std::function<void()> refresh) { refreshHeaders = std::move(refresh); }

    void watch(QDockWidget *dock, QWidget *header) {
        dock->installEventFilter(this);
        header->installEventFilter(this);
        connect(dock, &QDockWidget::topLevelChanged, this, [this, dock] { expandFor(dock); });
        connect(dock, &QDockWidget::dockLocationChanged, this, [this] { checkGroupsLater(); if (refreshHeaders) refreshHeaders(); });
        connect(dock, &QDockWidget::visibilityChanged, this, [this] { checkGroupsLater(); if (refreshHeaders) refreshHeaders(); });
    }

    void watch(QTabBar *bar) { bar->installEventFilter(this); }

    void watchHost(QWidget *host) {
        if (!host || host == window || host == window->window() || hosts.contains(host)) return;
        hosts.insert(host);
        host->installEventFilter(this);
        connect(host, &QObject::destroyed, this, [this, host] { hosts.remove(host); });
    }

    void barVisibilityChanged() { checkGroupsLater(); }

    void toggle(QDockWidget *dock, QTabBar *bar = nullptr) {
        if (!dock || busy) return;
        const int existing = groupFor(dock);
        if (existing >= 0) { expand(existing, true); return; }

        QList<QDockWidget *> members = window->tabifiedDockWidgets(dock);
        members.prepend(dock);
        if (bar) {
            for (int i = 0; i < bar->count(); ++i)
                if (auto *member = dockForTab(bar, docks, window, i); member && !members.contains(member)) members.append(member);
        }
        Group group;
        group.bar = bar;
        group.host = bar ? bar->window() : dock->window();
        group.floating = dock->isFloating() || (bar && group.host != window->window());
        group.area = window->dockWidgetArea(dock);
        group.geometry = group.floating && group.host ? group.host->geometry() : dock->geometry();
        if (group.floating && group.host && group.host->layout()) {
            group.hostMinimumHeight = group.host->minimumHeight();
            group.hostMaximumHeight = group.host->maximumHeight();
            group.hostConstraint = group.host->layout()->sizeConstraint();
            group.constrainedHost = true;
        }
        group.height = dock->height();
        if (members.size() > 1) {
            for (auto *member : members)
                if (member && member->geometry().top() >= 0 && member->height() > 0)
                    group.height = member->height();
        }
        for (auto *member : members) {
            if (!member) continue;
            QWidget *body = member->widget();
            group.members.append({member, body, member->minimumHeight(), member->maximumHeight(),
                                  body && body->isHidden()});
        }
        if (group.members.isEmpty()) return;
        groups.append(group);
        if (group.bar) {
            group.bar->setProperty("bonatesCollapsedDockGroup", !group.floating);
            group.bar->update();
        }
        busy = true;
        if (group.constrainedHost && group.host && group.host->layout()) {
            // Floating layouts can constrain their width to the empty dock
            // contents while those contents are hidden.
            group.host->layout()->setSizeConstraint(QLayout::SetNoConstraint);
            group.host->setMinimumHeight(0);
            group.host->setMaximumHeight(QWIDGETSIZE_MAX);
        }
        for (const auto &member : group.members) {
            if (member.body) member.body->hide();
            if (!member.dock) continue;
            auto *header = member.dock->titleBarWidget();
            const int height = members.size() > 1 ? 0 : (header ? header->sizeHint().height() : 0);
            member.dock->setMinimumHeight(height);
            member.dock->setMaximumHeight(height);
        }
        if (!group.floating) window->resizeDocks({dock}, {1}, Qt::Vertical);
        else if (group.host) {
            if (group.host->layout()) group.host->layout()->activate();
            const int compactHeight = group.host == dock
                ? (dock->titleBarWidget() ? dock->titleBarWidget()->sizeHint().height() : 0)
                : qMax(group.host->minimumSizeHint().height(), bar ? bar->height() : 0);
            group.host->resize(group.geometry.width(), compactHeight);
        }
        busy = false;
        updateSeamsLater();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (busy) return false;
        if (watched == window && (event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest
                                 || event->type() == QEvent::Show || event->type() == QEvent::Hide))
            updateSeamsLater();
        if (auto *dock = qobject_cast<QDockWidget *>(watched)) {
            if (event->type() == QEvent::Close || event->type() == QEvent::ParentChange) {
                expandFor(dock);
                if (event->type() == QEvent::ParentChange && refreshHeaders) refreshHeaders();
            }
        }
        if (auto *widget = qobject_cast<QWidget *>(watched)) {
            if (hosts.contains(widget) && (event->type() == QEvent::ChildAdded || event->type() == QEvent::Show)
                && refreshHeaders) refreshHeaders();
            if (event->type() == QEvent::MouseButtonPress) {
                auto *mouse = static_cast<QMouseEvent *>(event);
                if (mouse->button() == Qt::LeftButton) press = mouse->globalPosition().toPoint();
            } else if (event->type() == QEvent::MouseMove) {
                auto *mouse = static_cast<QMouseEvent *>(event);
                if ((mouse->buttons() & Qt::LeftButton)
                    && (mouse->globalPosition().toPoint() - press).manhattanLength() >= QApplication::startDragDistance()) {
                    if (auto *bar = qobject_cast<QTabBar *>(widget)) expandFor(dockForTab(bar, docks, window, bar->currentIndex()));
                    else if (auto *dock = qobject_cast<QDockWidget *>(widget->parentWidget())) expandFor(dock);
                }
            }
        }
        return false;
    }

private:
    struct Member {
        QPointer<QDockWidget> dock;
        QPointer<QWidget> body;
        int minimum, maximum;
        bool wasHidden;
    };
    struct Group {
        QList<Member> members;
        QPointer<QTabBar> bar;
        QPointer<QWidget> host;
        bool floating = false;
        Qt::DockWidgetArea area = Qt::NoDockWidgetArea;
        QRect geometry;
        int height = 0;
        int hostMinimumHeight = 0, hostMaximumHeight = QWIDGETSIZE_MAX;
        QLayout::SizeConstraint hostConstraint = QLayout::SetDefaultConstraint;
        bool constrainedHost = false;
    };
    QMainWindow *window;
    KnownDocks docks;
    QSet<QWidget *> hosts;
    std::function<void()> refreshHeaders;
    QList<Group> groups;
    QPoint press;
    bool busy = false, pendingCheck = false, pendingSeams = false;
    QList<CollapsedDockSeam *> seams;

    void updateSeamsLater() {
        if (pendingSeams) return;
        pendingSeams = true;
        QTimer::singleShot(0, this, [this] { pendingSeams = false; updateSeams(); });
    }

    void updateSeams() {
        const Qt::DockWidgetArea areas[]{Qt::LeftDockWidgetArea, Qt::RightDockWidgetArea,
                                        Qt::TopDockWidgetArea, Qt::BottomDockWidgetArea};
        QSet<Qt::DockWidgetArea> collapsedAreas;
        for (const auto &group : groups) if (!group.floating) collapsedAreas.insert(group.area);
        auto *center = window->centralWidget();
        const QRect central = center ? QRect(center->mapTo(window, QPoint()), center->size()) : QRect();
        for (int i = 0; i < seams.size(); ++i) {
            QRect line;
            if (window->isVisible() && central.isValid() && collapsedAreas.contains(areas[i])) {
                int edge = i == 0 || i == 2 ? -1 : QWIDGETSIZE_MAX;
                auto include = [&](const QRect &rect) {
                    if (rect.x() < 0 || rect.y() < 0 || rect.width() <= 0) return;
                    if (i == 0) edge = qMax(edge, rect.right() + 1);
                    else if (i == 1) edge = qMin(edge, rect.left());
                    else if (i == 2) edge = qMax(edge, rect.bottom() + 1);
                    else edge = qMin(edge, rect.top());
                };
                for (const auto &dock : docks)
                    if (dock && !dock->isHidden() && !dock->isFloating() && dock->window() == window->window()
                        && window->dockWidgetArea(dock) == areas[i])
                        include(QRect(dock->mapTo(window, QPoint()), dock->size()));
                for (const auto &group : groups)
                    if (!group.floating && group.area == areas[i] && group.bar && !group.bar->isHidden())
                        include(QRect(group.bar->mapTo(window, QPoint()), group.bar->size()));
                int gap = -1;
                if (i == 0 && edge >= 0) gap = central.left() - edge;
                if (i == 1 && edge < QWIDGETSIZE_MAX) gap = edge - central.right() - 1;
                if (i == 2 && edge >= 0) gap = central.top() - edge;
                if (i == 3 && edge < QWIDGETSIZE_MAX) gap = edge - central.bottom() - 1;
                if (gap >= 0 && gap <= 2) {
                    if (i == 0) line = QRect(central.left() - 2, central.top(), 2, central.height());
                    if (i == 1) line = QRect(central.right() + 1, central.top(), 2, central.height());
                    if (i == 2) line = QRect(central.left(), central.top() - 2, central.width(), 2);
                    if (i == 3) line = QRect(central.left(), central.bottom() + 1, central.width(), 2);
                }
            }
            if (line.isValid()) {
                seams[i]->setGeometry(line);
                seams[i]->show();
                seams[i]->raise();
            } else seams[i]->hide();
        }
    }


    int groupFor(QDockWidget *dock) const {
        if (!dock) return -1;
        for (int i = 0; i < groups.size(); ++i)
            for (const auto &member : groups[i].members)
                if (member.dock == dock) return i;
        return -1;
    }

    void expandFor(QDockWidget *dock) {
        if (busy) return;
        const int index = groupFor(dock);
        if (index >= 0) expand(index, false);
    }

    int availableHeight(const Group &group) const {
        // Other vertical siblings keep at least their minimum sizes. Keeping the
        // temporary constraint within this space avoids growing a resized window.
        int available = window->contentsRect().height();
        QRect groupRect;
        if (group.bar && !group.bar->isHidden())
            groupRect = QRect(group.bar->mapTo(window, QPoint()), group.bar->size());
        else if (group.members.first().dock) {
            auto *dock = group.members.first().dock.data();
            groupRect = QRect(dock->mapTo(window, QPoint()), dock->size());
        }
        QSet<QDockWidget *> counted;
        for (const auto &member : group.members) if (member.dock) counted.insert(member.dock);
        for (const auto &known : docks) {
            auto *dock = known.data();
            if (!dock || counted.contains(dock) || dock->isHidden() || dock->isFloating()
                || window->dockWidgetArea(dock) != group.area) continue;
            const auto siblings = window->tabifiedDockWidgets(dock);
            int minimum = qMax(dock->minimumHeight(), dock->minimumSizeHint().height());
            counted.insert(dock);
            QRect peerRect;
            if (dock->geometry().top() >= 0 && dock->width() > 0)
                peerRect = QRect(dock->mapTo(window, QPoint()), dock->size());
            for (auto *sibling : siblings) {
                counted.insert(sibling);
                minimum = qMax(minimum, qMax(sibling->minimumHeight(), sibling->minimumSizeHint().height()));
                if (!peerRect.isValid() && sibling->geometry().top() >= 0 && sibling->width() > 0)
                    peerRect = QRect(sibling->mapTo(window, QPoint()), sibling->size());
            }
            if (!peerRect.isValid() && !siblings.isEmpty()) {
                for (auto *bar : knownTabBars(window, docks)) {
                    if (bar->isHidden()) continue;
                    for (int i = 0; i < bar->count(); ++i)
                        if (dockForTab(bar, docks, window, i, false) == dock)
                            peerRect = QRect(bar->mapTo(window, QPoint()), bar->size());
                }
            }
            if (groupRect.isValid() && peerRect.isValid()
                && (peerRect.right() < groupRect.left() || peerRect.left() > groupRect.right())) continue;
            if (!siblings.isEmpty()) minimum += tabHeight;
            available -= qMax(0, minimum) + 4;
        }
        if (group.members.size() > 1) available -= tabHeight;
        return qMax(0, available);
    }

    void expand(int index, bool restoreSize) {
        if (index < 0 || index >= groups.size() || busy) return;
        const Group group = groups.takeAt(index);
        if (group.bar) {
            group.bar->setProperty("bonatesCollapsedDockGroup", false);
            group.bar->update();
        }
        busy = true;
        QDockWidget *representative = nullptr;
        const int floatingWidth = group.floating && group.host ? group.host->width() : 0;
        int height = group.height;
        if (restoreSize && !group.floating) height = qMin(height, availableHeight(group));
        for (const auto &member : group.members) {
            if (!member.dock) continue;
            if (!representative) representative = member.dock;
            if (restoreSize && !group.floating) {
                const int bounded = qBound(member.minimum, height, member.maximum);
                member.dock->setMaximumHeight(bounded);
                member.dock->setMinimumHeight(bounded);
            } else {
                member.dock->setMaximumHeight(member.maximum);
                member.dock->setMinimumHeight(member.minimum);
            }
            if (member.body && !member.wasHidden) member.body->show();
        }
        if (restoreSize && representative && !group.floating) window->layout()->activate();
        for (const auto &member : group.members) {
            if (!member.dock) continue;
            member.dock->setMaximumHeight(member.maximum);
            member.dock->setMinimumHeight(member.minimum);
        }
        if (group.constrainedHost && group.host && group.host->layout()) {
            group.host->setMaximumHeight(group.hostMaximumHeight);
            group.host->setMinimumHeight(group.hostMinimumHeight);
            group.host->layout()->setSizeConstraint(group.hostConstraint);
        }
        if (restoreSize && representative) {
            if (group.floating && group.host) {
                if (group.host->layout()) group.host->layout()->activate();
                group.host->resize(floatingWidth, group.geometry.height());
            }
        }
        busy = false;
        updateSeamsLater();
    }

    void checkGroupsLater() {
        if (busy || pendingCheck) return;
        pendingCheck = true;
        QTimer::singleShot(0, this, [this] {
            pendingCheck = false;
            for (int i = groups.size() - 1; i >= 0; --i) {
                const Group &group = groups[i];
                QDockWidget *first = group.members.first().dock;
                const bool floating = first && (first->isFloating()
                    || (group.bar && group.bar->window() != window->window()));
                if (!first || floating != group.floating || window->dockWidgetArea(first) != group.area) {
                    expand(i, false);
                    continue;
                }
                auto current = window->tabifiedDockWidgets(first);
                if (group.bar && !group.bar->isHidden()) {
                    for (int j = 0; j < group.bar->count(); ++j)
                        if (auto *member = dockForTab(group.bar, docks, window, j);
                            member && member != first && !current.contains(member)) current.append(member);
                }
                if (current.size() != group.members.size() - 1) { expand(i, false); continue; }
                bool same = true;
                for (int j = 1; j < group.members.size(); ++j)
                    if (!group.members[j].dock || !current.contains(group.members[j].dock)) same = false;
                if (!same) expand(i, false);
            }
        });
    }
};

QToolButton *menuButtonFor(QWidget *parent) {
    auto *button = new QToolButton(parent);
    button->setAutoRaise(true); button->setIcon(BonatesQtStyle::menuIcon()); button->setIconSize(QSize(16, 16)); button->setFixedSize(24, 22);
    button->setToolTip("Opções do painel"); button->setFocusPolicy(Qt::NoFocus);
    return button;
}

// Desacoplar/Acoplar and Fechar for one dock, popped up under the button
// by hand so the button shows no menu arrow.
void popupPanelMenu(QDockWidget *dock, QToolButton *button) {
    if (!dock) return;
    QMenu menu(button);
    menu.addAction(dock->isFloating() ? "Acoplar" : "Desacoplar", dock, [dock] { dock->setFloating(!dock->isFloating()); });
    menu.addAction("Fechar", dock, &QDockWidget::close);
    menu.exec(button->mapToGlobal(QPoint(0, button->height())));
}

// Qt draws the tab bar of a dock group itself, with no room for buttons, so
// the panel menu is placed over its right end and acts on the current tab.
class TabGroupMenu : public QObject {
public:
    TabGroupMenu(QTabBar *bar, QMainWindow *window, const KnownDocks &docks, PanelGroupController *controller,
                 std::function<void()> refresh)
        : QObject(bar), bar(bar), window(window), docks(docks), controller(controller),
          refresh(std::move(refresh)), button(menuButtonFor(bar)) {
        setObjectName("panelTabGroupMenu"); bar->installEventFilter(this); place(); button->show();
        if (controller) controller->watch(bar);
        connect(button, &QToolButton::clicked, this, [this] { popupPanelMenu(currentDock(), button); });
    }
    QDockWidget *currentDock() const {
        return dockForTab(bar, docks, window, bar->currentIndex());
    }
protected:
    bool eventFilter(QObject *, QEvent *event) override {
        if (event->type() == QEvent::Resize || event->type() == QEvent::Show || event->type() == QEvent::LayoutRequest) place();
        if (event->type() == QEvent::Show || event->type() == QEvent::Hide) {
            if (controller) controller->barVisibilityChanged();
            if (refresh) refresh();
        }
        if (controller && event->type() == QEvent::MouseButtonDblClick) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            const int index = bar->tabAt(mouse->position().toPoint());
            if (mouse->button() == Qt::LeftButton && index >= 0) {
                bar->setCurrentIndex(index);
                if (auto *dock = dockForTab(bar, docks, window, index)) controller->toggle(dock, bar);
                return true;
            }
        }
        return false;
    }
private:
    void place() {
        const QSize size(24, std::max(20, bar->height() - 4));
        button->setGeometry(bar->width() - size.width() - 2, (bar->height() - size.height()) / 2, size.width(), size.height());
        button->raise();
    }
    QTabBar *bar;
    QMainWindow *window;
    KnownDocks docks;
    QPointer<PanelGroupController> controller;
    std::function<void()> refresh;
    QToolButton *button;
};
}

PanelTitleBar::PanelTitleBar(QDockWidget *dock, QMainWindow *window)
    : QWidget(dock), dock(dock), window(window), menuButton(menuButtonFor(this)) {
    auto *layout = new QHBoxLayout(this); layout->setContentsMargins(0, 0, 2, 0); layout->addStretch();
    connect(menuButton, &QToolButton::clicked, this, [this] { popupPanelMenu(this->dock, menuButton); });
    layout->addWidget(menuButton);
}

QSize PanelTitleBar::sizeHint() const { return collapsed ? QSize(0, 0) : QSize(120, tabHeight); }
QSize PanelTitleBar::minimumSizeHint() const { return sizeHint(); }

void PanelTitleBar::refresh(bool groupTabBar) {
    const bool tabbed = groupTabBar || (!dock->isFloating() && window && !window->tabifiedDockWidgets(dock).isEmpty());
    if (tabbed == collapsed) return;
    collapsed = tabbed; menuButton->setVisible(!collapsed); updateGeometry(); update();
}

void PanelTitleBar::paintEvent(QPaintEvent *) {
    if (collapsed) return;
    QPainter p(this);
    p.fillRect(rect(), header);
    const QFont font = BonatesQtStyle::tabFont(); p.setFont(font);
    const QFontMetrics metrics(font);
    const int tabWidth = std::min(width() - 30, metrics.horizontalAdvance(dock->windowTitle()) + tabTextPadding);
    const QRect tab(0, 0, tabWidth, height());
    p.fillRect(tab, panel);
    if (tabTopLight.isValid()) p.fillRect(QRect(0, 0, tab.width() - 1, 1), tabTopLight); // lit top edge of the active tab
    p.fillRect(QRect(tab.right(), 0, 1, height() - 2), divider);
    // Same bottom groove as dock tab bars, across the whole header.
    p.fillRect(QRect(0, height() - 2, width(), 1), divider);
    p.fillRect(QRect(0, height() - 1, width(), 1), edgeLight);
    p.setPen(text);
    p.drawText(tab.adjusted(12, 0, -6, 0), Qt::AlignLeft | Qt::AlignVCenter,
               metrics.elidedText(dock->windowTitle(), Qt::ElideRight, tab.width() - 18));
}

void PanelTitleBar::mouseDoubleClickEvent(QMouseEvent *event) {
    if (doubleClickHandler && event->button() == Qt::LeftButton) doubleClickHandler(dock);
    else if (!doubleClickHandler && (dock->features() & QDockWidget::DockWidgetFloatable)) dock->setFloating(!dock->isFloating());
    event->accept();
}

void PanelTitleBar::setDoubleClickHandler(std::function<void(QDockWidget *)> handler) {
    doubleClickHandler = std::move(handler);
}

void installPanelHeaders(QMainWindow *window, bool collapseGroupsOnDoubleClick) {
    window->setDockOptions(window->dockOptions() | QMainWindow::AllowTabbedDocks | QMainWindow::GroupedDragging);
    window->setTabPosition(Qt::AllDockWidgetAreas, QTabWidget::North);
    window->setDocumentMode(true);
    KnownDocks docks;
    for (auto *dock : window->findChildren<QDockWidget *>(Qt::FindDirectChildrenOnly)) docks.append(dock);
    auto *controller = collapseGroupsOnDoubleClick ? new PanelGroupController(window, docks) : nullptr;
    QList<QPointer<PanelTitleBar>> bars;
    for (const auto &known : docks) {
        auto *dock = known.data();
        if (!dock) continue;
        auto *bar = new PanelTitleBar(dock, window); dock->setTitleBarWidget(bar); bars.append(bar);
        if (controller) {
            bar->setDoubleClickHandler([controller](QDockWidget *item) { controller->toggle(item); });
            controller->watch(dock, bar);
        }
    }
    auto refresh = std::make_shared<std::function<void()>>();
    const std::weak_ptr<std::function<void()>> weakRefresh = refresh;
    *refresh = [window, docks, controller, weakRefresh] {
        QTimer::singleShot(0, window, [window, docks, controller, weakRefresh] {
            QSet<QDockWidget *> grouped;
            if (controller) for (const auto &dock : docks) if (dock) controller->watchHost(dock->window());
            for (auto *tabs : knownTabBars(window, docks)) {
                if (tabs->isHidden()) continue;
                QList<QDockWidget *> members;
                for (int i = 0; i < tabs->count(); ++i)
                    if (auto *dock = dockForTab(tabs, docks, window, i, false)) members.append(dock);
                if (members.size() > 1 && tabs->window() != window->window())
                    for (auto *dock : members) grouped.insert(dock);
                if (!members.isEmpty() && !tabs->findChild<QObject *>("panelTabGroupMenu", Qt::FindDirectChildrenOnly))
                    new TabGroupMenu(tabs, window, docks, controller, [weakRefresh] {
                        if (auto callback = weakRefresh.lock()) (*callback)();
                    });
            }
            for (const auto &known : docks)
                if (known) if (auto *bar = dynamic_cast<PanelTitleBar *>(known->titleBarWidget()))
                    bar->refresh(grouped.contains(known));
        });
    };
    if (controller) controller->setRefresh([refresh] { (*refresh)(); });
    for (const auto &known : docks) {
        auto *dock = known.data();
        if (!dock) continue;
        QObject::connect(dock, &QDockWidget::dockLocationChanged, window, [refresh] { (*refresh)(); });
        QObject::connect(dock, &QDockWidget::topLevelChanged, window, [refresh] { (*refresh)(); });
        QObject::connect(dock, &QDockWidget::visibilityChanged, window, [refresh] { (*refresh)(); });
    }
    QObject::connect(window, &QMainWindow::tabifiedDockWidgetActivated, window, [refresh] { (*refresh)(); });
    (*refresh)();
}

QVariantList saveCollapsedPanelGroups(const QMainWindow *window) {
    for (auto *child : window->children())
        if (auto *controller = dynamic_cast<PanelGroupController *>(child)) return controller->saveCollapsed();
    return {};
}

void restoreCollapsedPanelGroups(QMainWindow *window, const QVariantList &state) {
    for (auto *child : window->children())
        if (auto *controller = dynamic_cast<PanelGroupController *>(child)) { controller->restoreCollapsed(state); return; }
}

PanelSection::PanelSection(const QString &title, QWidget *parent)
    : QWidget(parent), header(new QToolButton(this)), content(new QWidget(this)) {
    auto *layout = new QVBoxLayout(this); layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(0);
    header->setText(title); header->setAutoRaise(true); header->setProperty("expanded", true);
    header->setToolButtonStyle(Qt::ToolButtonTextBesideIcon); header->setArrowType(Qt::DownArrow);
    header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed); header->setFocusPolicy(Qt::NoFocus);
    header->setFont(BonatesQtStyle::sectionFont()); header->setFixedHeight(sectionHeight);
    header->setProperty("panelSectionHeader", true); header->setIconSize(QSize(12, 12));
    layout->addWidget(header); layout->addWidget(content);
    connect(header, &QToolButton::clicked, this, [this] { setExpanded(!isExpanded()); });
}

void PanelSection::setExpanded(bool expanded) {
    header->setProperty("expanded", expanded);
    header->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
    content->setVisible(expanded);
}

bool PanelSection::isExpanded() const { return header->property("expanded").toBool(); }

void PanelSection::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(QRect(0, height() - 2, width(), 1), divider);
    p.fillRect(QRect(0, height() - 1, width(), 1), edgeLight);
}
