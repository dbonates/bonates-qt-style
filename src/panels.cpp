#include "panels.h"
#include "panel_style.h"

#include <QAction>
#include <QDockWidget>
#include <QHBoxLayout>
#include <QMainWindow>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QTabBar>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

using namespace PanelTokens;

namespace {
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
    TabGroupMenu(QTabBar *bar, QMainWindow *window) : QObject(bar), bar(bar), window(window), button(menuButtonFor(bar)) {
        setObjectName("panelTabGroupMenu"); bar->installEventFilter(this); place(); button->show();
        connect(button, &QToolButton::clicked, this, [this] { popupPanelMenu(currentDock(), button); });
    }
    QDockWidget *currentDock() const {
        const QString title = bar->tabText(bar->currentIndex());
        for (auto *dock : window->findChildren<QDockWidget *>(Qt::FindDirectChildrenOnly))
            if (!dock->isFloating() && dock->windowTitle() == title && !window->tabifiedDockWidgets(dock).isEmpty()) return dock;
        return nullptr;
    }
protected:
    bool eventFilter(QObject *, QEvent *event) override {
        if (event->type() == QEvent::Resize || event->type() == QEvent::Show || event->type() == QEvent::LayoutRequest) place();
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

void PanelTitleBar::refresh() {
    const bool tabbed = !dock->isFloating() && window && !window->tabifiedDockWidgets(dock).isEmpty();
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
    if (dock->features() & QDockWidget::DockWidgetFloatable) dock->setFloating(!dock->isFloating());
    event->accept();
}

void installPanelHeaders(QMainWindow *window) {
    window->setDockOptions(window->dockOptions() | QMainWindow::AllowTabbedDocks | QMainWindow::GroupedDragging);
    window->setTabPosition(Qt::AllDockWidgetAreas, QTabWidget::North);
    window->setDocumentMode(true);
    QList<QPointer<PanelTitleBar>> bars;
    for (auto *dock : window->findChildren<QDockWidget *>(Qt::FindDirectChildrenOnly)) {
        auto *bar = new PanelTitleBar(dock, window); dock->setTitleBarWidget(bar); bars.append(bar);
    }
    auto refresh = [window] {
        QTimer::singleShot(0, window, [window] {
            for (auto *dock : window->findChildren<QDockWidget *>(Qt::FindDirectChildrenOnly))
                if (auto *bar = dynamic_cast<PanelTitleBar *>(dock->titleBarWidget())) bar->refresh();
            for (auto *tabs : window->findChildren<QTabBar *>(Qt::FindDirectChildrenOnly))
                if (!tabs->findChild<QObject *>("panelTabGroupMenu", Qt::FindDirectChildrenOnly)) new TabGroupMenu(tabs, window);
        });
    };
    for (auto *dock : window->findChildren<QDockWidget *>(Qt::FindDirectChildrenOnly)) {
        QObject::connect(dock, &QDockWidget::dockLocationChanged, window, refresh);
        QObject::connect(dock, &QDockWidget::topLevelChanged, window, refresh);
        QObject::connect(dock, &QDockWidget::visibilityChanged, window, refresh);
    }
    QObject::connect(window, &QMainWindow::tabifiedDockWidgetActivated, window, refresh);
    refresh();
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
