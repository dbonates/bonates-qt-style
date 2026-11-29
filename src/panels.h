#pragma once
// Panel widgets for bonates-qt-style: a dock header drawn as a tab with a
// panel menu, and a collapsible section. They work with any QStyle.
#include <QWidget>
#include <QVariantList>
#include <functional>

class QDockWidget;
class QMainWindow;
class QToolButton;
class QVBoxLayout;

class PanelTitleBar : public QWidget {
    Q_OBJECT
public:
    PanelTitleBar(QDockWidget *dock, QMainWindow *window);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    // Hides the header while the dock shares a tab bar with others.
    void refresh(bool groupTabBar = false);
    void setDoubleClickHandler(std::function<void(QDockWidget *)> handler);
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;
private:
    QDockWidget *dock;
    QMainWindow *window;
    QToolButton *menuButton;
    bool collapsed = false;
    std::function<void(QDockWidget *)> doubleClickHandler;
};

// Gives every dock of the window a PanelTitleBar and keeps them in sync with
// tabbing and floating.
void installPanelHeaders(QMainWindow *window, bool collapseGroupsOnDoubleClick = false);

#define BONATES_COLLAPSED_PANEL_GROUPS_API 1

// Persist the controller state separately from QMainWindow::saveState().
QVariantList saveCollapsedPanelGroups(const QMainWindow *window);
void restoreCollapsedPanelGroups(QMainWindow *window, const QVariantList &state);

class PanelSection : public QWidget {
    Q_OBJECT
public:
    explicit PanelSection(const QString &title, QWidget *parent = nullptr);
    QWidget *body() const { return content; }
    void setExpanded(bool expanded);
    bool isExpanded() const;
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QToolButton *header;
    QWidget *content;
};
