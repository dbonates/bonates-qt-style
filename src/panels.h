#pragma once
// Panel widgets for bonates-qt-style: a dock header drawn as a tab with a
// panel menu, and a collapsible section. They work with any QStyle.
#include <QWidget>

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
    void refresh();
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;
private:
    QDockWidget *dock;
    QMainWindow *window;
    QToolButton *menuButton;
    bool collapsed = false;
};

// Gives every dock of the window a PanelTitleBar and keeps them in sync with
// tabbing and floating.
void installPanelHeaders(QMainWindow *window);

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
