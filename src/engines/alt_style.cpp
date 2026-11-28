#include "alt_style.h"
#include "fonts.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QFontDatabase>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QStatusBar>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QToolBar>
#include <QToolButton>
#include <cmath>
#include <tuple>

namespace bqs_alt {

using namespace PanelTokens;

// The look follows the ImageFlow editor stylesheet. Two lines carry the relief
// everywhere: raised surfaces have a light line on top and a dark border, and
// sunken fields have a black border with a 1 px inner shadow under the top edge.

namespace {
const QColor innerShadow(0, 0, 0, 0x66);        // inset 0 1px 1px #0006
const QColor buttonGloss(255, 255, 255, 0x0f);  // inset 0 1px #ffffff0f
const QColor disabledField("#262626");

QRectF half(const QRect &rect) { return QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5); }

bool inToolBar(const QWidget *widget) { return widget && qobject_cast<const QToolBar *>(widget->parentWidget()); }

bool isDockTabBar(const QWidget *widget) {
    return qobject_cast<const QTabBar *>(widget) && qobject_cast<const QMainWindow *>(widget->parentWidget());
}

// A raised button: vertical gradient, dark edge and a faint gloss line.
void raisedButton(QPainter *p, const QRect &rect, QStyle::State state, bool checked = false) {
    p->save(); p->setRenderHint(QPainter::Antialiasing);
    const QRectF r = half(rect);
    QPainterPath shape; shape.addRoundedRect(r, radius, radius);
    if (!(state & QStyle::State_Enabled)) {
        p->fillPath(shape, buttonDisabled);
    } else if (state & QStyle::State_Sunken) {
        p->fillPath(shape, sub);
        p->setClipPath(shape); p->setPen(innerShadow); p->drawLine(QPointF(r.left(), r.top() + 1), QPointF(r.right(), r.top() + 1));
        p->setClipping(false);
    } else if (checked) {
        p->fillPath(shape, active);
    } else {
        // Solid face; the relief is the gloss line and the dark edge.
        const bool hot = state & QStyle::State_MouseOver;
        p->fillPath(shape, hot ? buttonHover : buttonHi);
        p->setPen(buttonGloss); p->drawLine(QPointF(r.left() + 1.5, r.top() + 1), QPointF(r.right() - 1.5, r.top() + 1));
    }
    p->setPen(buttonEdge); p->setBrush(Qt::NoBrush); p->drawPath(shape);
    p->restore();
}

void flatHover(QPainter *p, const QRect &rect, QStyle::State state) {
    if (!(state & QStyle::State_Enabled)) return;
    QColor fill;
    if (state & (QStyle::State_Sunken | QStyle::State_On)) fill = active;
    else if (state & QStyle::State_MouseOver) fill = hover;
    else return;
    p->save(); p->setRenderHint(QPainter::Antialiasing); p->setPen(Qt::NoPen); p->setBrush(fill);
    p->drawRoundedRect(QRectF(rect), radius, radius); p->restore();
}

void filledTriangle(QPainter *p, const QRectF &rect, const QColor &color) {
    const QPointF c = rect.center();
    QPainterPath path; path.moveTo(c.x() - 3.5, c.y() - 1.75); path.lineTo(c.x() + 3.5, c.y() - 1.75); path.lineTo(c.x(), c.y() + 2.25); path.closeSubpath();
    p->save(); p->setRenderHint(QPainter::Antialiasing); p->fillPath(path, color); p->restore();
}
}

namespace {
QString sansFamily = "IBM Plex Sans", monoFamily = "IBM Plex Mono", condFamily = "Barlow Condensed";
}

PanelStyle::PanelStyle() : QProxyStyle(QStyleFactory::create("Fusion")) {
    setObjectName("bonates-qt-style-alt");
    loadFonts();
}

void PanelStyle::loadFonts() { bqs_loadFonts(sansFamily, monoFamily, condFamily); }

QFont PanelStyle::uiFont(int weight) {
    loadFonts();
    QFont font(sansFamily); font.setPixelSize(12); font.setWeight(QFont::Weight(weight)); font.setStyleHint(QFont::SansSerif);
    return font;
}

QFont PanelStyle::monoFont(qreal pixels, int weight) {
    loadFonts();
    QFont font(monoFamily); font.setPixelSize(int(std::round(pixels))); font.setWeight(QFont::Weight(weight));
    font.setStyleHint(QFont::Monospace); font.setFixedPitch(true);
    return font;
}

QFont PanelStyle::engraveFont(qreal pixels, int weight, qreal trackingEm) {
    loadFonts();
    QFont font(condFamily); font.setPixelSize(int(std::round(pixels))); font.setWeight(QFont::Weight(weight));
    font.setCapitalization(QFont::AllUppercase);
    font.setLetterSpacing(QFont::AbsoluteSpacing, pixels * trackingEm);
    return font;
}

QFont PanelStyle::tabFont() { return engraveFont(11, 500, 0.1); }
QFont PanelStyle::sectionFont() { return engraveFont(12, 600, 0.13); }
QFont PanelStyle::labelFont() { return engraveFont(11, 500, 0.12); }
QFont PanelStyle::statusFont() { return monoFont(11); }

void PanelStyle::drawSunkenField(QPainter *p, const QRect &rect, bool enabled, bool focus) {
    p->save(); p->setRenderHint(QPainter::Antialiasing);
    const QRectF r = half(rect);
    QPainterPath shape; shape.addRoundedRect(r, radius, radius);
    p->fillPath(shape, enabled ? field : disabledField);
    p->setClipPath(shape);
    p->setPen(innerShadow); p->drawLine(QPointF(r.left(), r.top() + 1), QPointF(r.right(), r.top() + 1));
    p->setClipping(false);
    p->setPen(focus ? accent : fieldEdge); p->setBrush(Qt::NoBrush); p->drawPath(shape);
    if (focus) { p->setPen(QColor(accent.red(), accent.green(), accent.blue(), 90)); p->drawRoundedRect(r.adjusted(1, 1, -1, -1), radius - 1, radius - 1); }
    p->restore();
}

void PanelStyle::drawRaisedBar(QPainter *p, const QRect &rect, bool topEdge, bool bottomEdge) {
    p->fillRect(rect, panel);
    if (topEdge) {
        p->fillRect(QRect(rect.left(), rect.top(), rect.width(), 1), divider);
        p->fillRect(QRect(rect.left(), rect.top() + 1, rect.width(), 1), edgeLight);
    } else {
        p->fillRect(QRect(rect.left(), rect.top(), rect.width(), 1), edgeLight);
    }
    if (bottomEdge) {
        p->fillRect(QRect(rect.left(), rect.bottom() - 1, rect.width(), 1), divider);
        p->fillRect(QRect(rect.left(), rect.bottom(), rect.width(), 1), edgeLight);
    }
}

void PanelStyle::drawGroove(QPainter *p, const QRect &rect, Qt::Orientation orientation) {
    // Filled 1 px bands, not lines, so each band is exactly one logical pixel at any scale.
    if (orientation == Qt::Horizontal) {
        const int y = rect.top() + std::max(0, rect.height() / 2 - 1);
        p->fillRect(rect, panel);
        p->fillRect(QRect(rect.left(), y, rect.width(), 1), divider);
        p->fillRect(QRect(rect.left(), y + 1, rect.width(), 1), edgeLight);
    } else {
        const int x = rect.left() + std::max(0, rect.width() / 2 - 1);
        p->fillRect(rect, panel);
        p->fillRect(QRect(x, rect.top(), 1, rect.height()), divider);
        p->fillRect(QRect(x + 1, rect.top(), 1, rect.height()), edgeLight);
    }
}

// A bottom edge shared by bars: dark band then light band, the last two rows of rect.
static void bottomGroove(QPainter *p, const QRect &rect) {
    p->fillRect(QRect(rect.left(), rect.bottom() - 1, rect.width(), 1), divider);
    p->fillRect(QRect(rect.left(), rect.bottom(), rect.width(), 1), edgeLight);
}

QPalette PanelStyle::standardPalette() const {
    QPalette p;
    auto set = [&p](QPalette::ColorRole role, const QColor &normal, const QColor &disabled) {
        p.setColor(QPalette::Active, role, normal); p.setColor(QPalette::Inactive, role, normal);
        p.setColor(QPalette::Disabled, role, disabled);
    };
    set(QPalette::Window, panel, panel);
    set(QPalette::WindowText, text, textDisabled);
    set(QPalette::Base, field, disabledField);
    set(QPalette::AlternateBase, sub, sub);
    set(QPalette::Text, text, textDisabled);
    set(QPalette::PlaceholderText, textDim, textDisabled);
    set(QPalette::Button, button, buttonDisabled);
    set(QPalette::ButtonText, text, textDisabled);
    set(QPalette::BrightText, Qt::white, Qt::white);
    set(QPalette::Light, edgeLight, edgeLight);
    set(QPalette::Midlight, buttonHi, buttonHi);
    set(QPalette::Mid, sub, sub);
    set(QPalette::Dark, divider, divider);
    set(QPalette::Shadow, Qt::black, Qt::black);
    set(QPalette::Highlight, accent, selected);
    set(QPalette::HighlightedText, Qt::white, textDim);
    set(QPalette::Link, accentHi, textDisabled);
    set(QPalette::LinkVisited, accentHi, textDisabled);
    set(QPalette::ToolTipBase, chrome, chrome);
    set(QPalette::ToolTipText, text, textDisabled);
    set(QPalette::Accent, accent, selected);
    return p;
}

void PanelStyle::polish(QPalette &palette) { palette = standardPalette(); }

void PanelStyle::polish(QApplication *app) {
    QProxyStyle::polish(app);
    app->setFont(uiFont());
}

void PanelStyle::polish(QWidget *widget) {
    QProxyStyle::polish(widget);
    if (qobject_cast<QAbstractSpinBox *>(widget) || qobject_cast<QComboBox *>(widget) || qobject_cast<QLineEdit *>(widget)
        || qobject_cast<QToolButton *>(widget) || qobject_cast<QTabBar *>(widget))
        widget->setAttribute(Qt::WA_Hover);
    // Fields are typed or scrubbed with the keyboard and wheel, without step arrows.
    if (auto *spin = qobject_cast<QAbstractSpinBox *>(widget)) {
        spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
        spin->setFont(monoFont(11));
    }
    // Values read in mono; dim labels become engraved capitals when shown (the
    // role is usually set after construction).
    if (qobject_cast<QLineEdit *>(widget) && !qobject_cast<QAbstractSpinBox *>(widget->parentWidget())
        && !qobject_cast<QComboBox *>(widget->parentWidget()))
        widget->setFont(monoFont(11));
    if (qobject_cast<QLabel *>(widget)) widget->installEventFilter(this);
    if (auto *view = qobject_cast<QAbstractItemView *>(widget)) {
        view->setAttribute(Qt::WA_Hover); view->viewport()->setAttribute(Qt::WA_Hover);
        QPalette p = view->palette(); p.setColor(QPalette::Base, panel); view->setPalette(p);
    }
    if (isDockTabBar(widget)) {
        auto *bar = static_cast<QTabBar *>(widget);
        bar->setExpanding(false); bar->setDrawBase(true); bar->setAutoFillBackground(true);
        QPalette p = bar->palette(); p.setColor(QPalette::Window, header); bar->setPalette(p);
        bar->setFont(tabFont());
    }
    if (qobject_cast<QStatusBar *>(widget) || qobject_cast<QToolBar *>(widget)) {
        widget->installEventFilter(this);
        if (qobject_cast<QStatusBar *>(widget)) {
            QPalette p = widget->palette(); p.setColor(QPalette::WindowText, textDim); widget->setPalette(p);
            widget->setFixedHeight(statusHeight);
            widget->setFont(statusFont());
        }
    }
}

void PanelStyle::unpolish(QWidget *widget) {
    if (qobject_cast<QStatusBar *>(widget) || qobject_cast<QToolBar *>(widget) || qobject_cast<QLabel *>(widget))
        widget->removeEventFilter(this);
    QProxyStyle::unpolish(widget);
}

// QStatusBar paints only its item frames, so its bar is drawn here first.
bool PanelStyle::eventFilter(QObject *object, QEvent *event) {
    if (event->type() == QEvent::Show) {
        if (auto *label = qobject_cast<QLabel *>(object);
            label && label->foregroundRole() == QPalette::PlaceholderText && !label->property("paneldarkLabel").toBool()) {
            label->setProperty("paneldarkLabel", true);
            // Short labels are engraved; wrapped or long text is a hint in Plex Sans.
            const bool hint = label->wordWrap() || label->text().simplified().count(' ') >= 3;
            if (hint) { QFont f = uiFont(); f.setPixelSize(11); label->setFont(f); }
            else label->setFont(labelFont());
        }
    }
    if (event->type() == QEvent::Paint) {
        if (auto *bar = qobject_cast<QStatusBar *>(object)) {
            QPainter p(bar); drawRaisedBar(&p, bar->rect(), true, false);
        }
    }
    return QProxyStyle::eventFilter(object, event);
}

int PanelStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const {
    switch (metric) {
    case PM_ScrollBarExtent: return 8;
    case PM_ScrollBarSliderMin: return 24;
    case PM_SplitterWidth: return 2;
    case PM_DockWidgetSeparatorExtent: return 2;
    case PM_DockWidgetFrameWidth: return 0;
    case PM_DockWidgetTitleMargin: return 6;
    case PM_SliderThickness: return 14;
    case PM_SliderLength: return 11;
    case PM_SliderControlThickness: return 11;
    case PM_IndicatorWidth: case PM_IndicatorHeight: return 14;
    case PM_ExclusiveIndicatorWidth: case PM_ExclusiveIndicatorHeight: return 14;
    case PM_CheckBoxLabelSpacing: case PM_RadioButtonLabelSpacing: return 6;
    case PM_ToolBarIconSize: return 16;
    case PM_SmallIconSize: return 16;
    case PM_ButtonIconSize: return 16;
    case PM_ToolBarHandleExtent: return 0;
    case PM_ToolBarItemSpacing: return 6;
    case PM_ToolBarItemMargin: return 0;
    case PM_ToolBarFrameWidth: return 3;
    case PM_ToolBarSeparatorExtent: return 13;
    case PM_TabBarTabHSpace: return 24;
    case PM_TabBarTabVSpace: return tabHeight - QFontMetrics(tabFont()).height();
    case PM_TabBarBaseOverlap: return 2;
    case PM_TabBarBaseHeight: return 2;
    case PM_TabBarTabShiftVertical: case PM_TabBarTabShiftHorizontal: return 0;
    case PM_MenuBarPanelWidth: return 0;
    case PM_DefaultFrameWidth:
        // Scroll areas sit flush; their edges are the grooves around them.
        if (qobject_cast<const QAbstractScrollArea *>(widget)) return 0;
        return 1;
    case PM_SpinBoxFrameWidth: case PM_ComboBoxFrameWidth: return 2;
    case PM_ButtonMargin: return 12;
    case PM_LayoutHorizontalSpacing: case PM_LayoutVerticalSpacing: return 6;
    default: return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

QSize PanelStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget) const {
    QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
    switch (type) {
    case CT_LineEdit: case CT_SpinBox:
        result.setHeight(fieldHeight); break;
    case CT_ComboBox:
        result = QSize(size.width() + 6 + 6 + 14, fieldHeight); break;
    case CT_PushButton:
        result = QSize(std::max(size.width() + 24, 64), buttonHeight); break;
    case CT_ToolButton:
        if (inToolBar(widget)) {
            const auto *tool = qstyleoption_cast<const QStyleOptionToolButton *>(option);
            const bool iconOnly = tool && (tool->toolButtonStyle == Qt::ToolButtonIconOnly || tool->text.isEmpty());
            result = QSize(iconOnly ? 26 : size.width() + 20, buttonHeight);
        }
        break;
    case CT_CheckBox: case CT_RadioButton:
        result.setHeight(std::max(result.height(), 16)); break;
    case CT_TabBarTab:
        result.setHeight(tabHeight); break;
    case CT_ItemViewItem:
        result.setHeight(std::max(result.height(), rowHeight)); break;
    default: break;
    }
    return result;
}

int PanelStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *data) const {
    switch (hint) {
    case SH_ScrollBar_Transient: return 0;
    case SH_ScrollBar_LeftClickAbsolutePosition: return 1;
    case SH_Slider_AbsoluteSetButtons: return Qt::LeftButton;
    case SH_ItemView_ShowDecorationSelected: return 1;
    case SH_ComboBox_Popup: return 0;
    case SH_DockWidget_ButtonsHaveFrame: return 0;
    case SH_TabBar_Alignment: return Qt::AlignLeft;
    case SH_Widget_Animation_Duration: return 0;
    case SH_ToolBox_SelectedPageTitleBold: return 1;
    default: return QProxyStyle::styleHint(hint, option, widget, data);
    }
}

void PanelStyle::drawChevron(QPainter *painter, const QRectF &rect, Qt::ArrowType direction, const QColor &color) {
    const QPointF c = rect.center();
    const qreal h = std::min(rect.width(), rect.height()) * 0.2 + 1.0;
    QPainterPath path;
    switch (direction) {
    case Qt::DownArrow: path.moveTo(c.x() - h, c.y() - h / 2); path.lineTo(c.x(), c.y() + h / 2); path.lineTo(c.x() + h, c.y() - h / 2); break;
    case Qt::UpArrow: path.moveTo(c.x() - h, c.y() + h / 2); path.lineTo(c.x(), c.y() - h / 2); path.lineTo(c.x() + h, c.y() + h / 2); break;
    case Qt::LeftArrow: path.moveTo(c.x() + h / 2, c.y() - h); path.lineTo(c.x() - h / 2, c.y()); path.lineTo(c.x() + h / 2, c.y() + h); break;
    default: path.moveTo(c.x() - h / 2, c.y() - h); path.lineTo(c.x() + h / 2, c.y()); path.lineTo(c.x() - h / 2, c.y() + h); break;
    }
    painter->save(); painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(color, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); painter->setBrush(Qt::NoBrush);
    painter->drawPath(path); painter->restore();
}

QIcon PanelStyle::folderIcon(bool open) {
    QIcon result;
    for (const qreal dpr : {1.0, 2.0}) for (const int size : {16, 24, 32}) {
        QPixmap pixmap(QSize(size, size) * dpr); pixmap.setDevicePixelRatio(dpr); pixmap.fill(Qt::transparent);
        QPainter p(&pixmap); p.setRenderHint(QPainter::Antialiasing); p.scale(size / 24.0, size / 24.0);
        p.setPen(QPen(icon, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.setBrush(Qt::NoBrush);
        QPainterPath path;
        if (open) {
            path.moveTo(3, 18); path.lineTo(3, 6); path.lineTo(9, 6); path.lineTo(11, 8); path.lineTo(18, 8); path.lineTo(18, 10.5);
            path.moveTo(3, 18); path.lineTo(6.5, 10.5); path.lineTo(21.5, 10.5); path.lineTo(18, 18); path.closeSubpath();
        } else {
            path.moveTo(3, 6); path.lineTo(9, 6); path.lineTo(11, 8); path.lineTo(21, 8); path.lineTo(21, 18); path.lineTo(3, 18); path.closeSubpath();
        }
        p.drawPath(path); p.end();
        result.addPixmap(pixmap);
    }
    return result;
}

QIcon PanelStyle::menuIcon() {
    QIcon result;
    for (const qreal dpr : {1.0, 2.0}) {
        QPixmap pixmap(QSize(16, 16) * dpr); pixmap.setDevicePixelRatio(dpr); pixmap.fill(Qt::transparent);
        QPainter p(&pixmap); p.setRenderHint(QPainter::Antialiasing); p.setPen(QPen(iconDim, 1.2, Qt::SolidLine, Qt::FlatCap));
        for (const qreal y : {4.5, 8.0, 11.5}) p.drawLine(QPointF(2.5, y), QPointF(13.5, y));
        p.end(); result.addPixmap(pixmap);
    }
    return result;
}

QIcon PanelStyle::standardIcon(StandardPixmap pixmap, const QStyleOption *option, const QWidget *widget) const {
    switch (pixmap) {
    case SP_DirIcon: case SP_DirClosedIcon: return folderIcon(false);
    case SP_DirOpenIcon: return folderIcon(true);
    default: return QProxyStyle::standardIcon(pixmap, option, widget);
    }
}

void PanelStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const bool enabled = option->state & State_Enabled;
    switch (element) {
    case PE_PanelLineEdit:
        if (widget && (qobject_cast<const QAbstractSpinBox *>(widget->parentWidget()) || qobject_cast<const QComboBox *>(widget->parentWidget()))) return;
        if (auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option); frame && frame->lineWidth <= 0) {
            painter->fillRect(option->rect, field); return;
        }
        drawSunkenField(painter, option->rect, enabled, option->state & State_HasFocus); return;
    case PE_FrameLineEdit: case PE_FrameFocusRect: case PE_FrameButtonTool: return;
    case PE_PanelButtonCommand: raisedButton(painter, option->rect, option->state, option->state & State_On); return;
    case PE_PanelButtonTool:
        if (inToolBar(widget)) raisedButton(painter, option->rect, option->state, option->state & State_On);
        else flatHover(painter, option->rect, option->state);
        return;
    case PE_IndicatorCheckBox: {
        painter->save(); painter->setRenderHint(QPainter::Antialiasing);
        const QRectF box = half(option->rect);
        const bool on = option->state & State_On, partial = option->state & State_NoChange;
        QPainterPath shape; shape.addRoundedRect(box, radius, radius);
        if ((on || partial) && enabled) {
            painter->fillPath(shape, accent); painter->setPen(accentPress);
        } else {
            painter->fillPath(shape, enabled ? field : disabledField);
            painter->setClipPath(shape); painter->setPen(innerShadow);
            painter->drawLine(QPointF(box.left(), box.top() + 1), QPointF(box.right(), box.top() + 1)); painter->setClipping(false);
            painter->setPen(fieldEdge);
        }
        painter->setBrush(Qt::NoBrush); painter->drawPath(shape);
        painter->setPen(QPen(enabled ? QColor(Qt::white) : textDisabled, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        if (on) {
            QPainterPath tick; tick.moveTo(box.left() + box.width() * 0.25, box.center().y() + 0.3);
            tick.lineTo(box.left() + box.width() * 0.43, box.bottom() - box.height() * 0.28);
            tick.lineTo(box.right() - box.width() * 0.24, box.top() + box.height() * 0.3);
            painter->drawPath(tick);
        } else if (partial) {
            painter->drawLine(QPointF(box.left() + 3.5, box.center().y()), QPointF(box.right() - 3.5, box.center().y()));
        }
        painter->restore(); return;
    }
    case PE_IndicatorRadioButton: {
        painter->save(); painter->setRenderHint(QPainter::Antialiasing);
        const QRectF box = half(option->rect);
        const bool on = option->state & State_On;
        painter->setPen(on && enabled ? accentPress : fieldEdge); painter->setBrush(on && enabled ? accent : field); painter->drawEllipse(box);
        if (on) { painter->setPen(Qt::NoPen); painter->setBrush(Qt::white); painter->drawEllipse(box.center(), 2.5, 2.5); }
        painter->restore(); return;
    }
    case PE_IndicatorBranch: {
        if (!(option->state & State_Children)) return;
        const QRect r(option->rect.center() - QPoint(6, 6), QSize(12, 12));
        drawChevron(painter, r, option->state & State_Open ? Qt::DownArrow : Qt::RightArrow, option->state & State_MouseOver ? text : iconDim);
        return;
    }
    case PE_IndicatorArrowDown: drawChevron(painter, option->rect, Qt::DownArrow, enabled ? iconDim : textDisabled); return;
    case PE_IndicatorArrowUp: drawChevron(painter, option->rect, Qt::UpArrow, enabled ? iconDim : textDisabled); return;
    case PE_IndicatorArrowLeft: drawChevron(painter, option->rect, Qt::LeftArrow, enabled ? iconDim : textDisabled); return;
    case PE_IndicatorArrowRight: drawChevron(painter, option->rect, Qt::RightArrow, enabled ? iconDim : textDisabled); return;
    case PE_IndicatorToolBarSeparator: {
        // A groove: dark line with a light line beside it.
        painter->save();
        const QRect r = option->rect;
        if (option->state & State_Horizontal) {
            const int x = r.center().x(), top = r.center().y() - 10, bottom = r.center().y() + 9;
            painter->setPen(divider); painter->drawLine(x, top, x, bottom);
            painter->setPen(edgeLight); painter->drawLine(x + 1, top, x + 1, bottom);
        } else {
            const int y = r.center().y();
            painter->setPen(divider); painter->drawLine(r.left() + 4, y, r.right() - 4, y);
            painter->setPen(edgeLight); painter->drawLine(r.left() + 4, y + 1, r.right() - 4, y + 1);
        }
        painter->restore(); return;
    }
    case PE_IndicatorToolBarHandle: return;
    case PE_IndicatorDockWidgetResizeHandle:
        // The handle state says how the separator lies: Horizontal means a vertical line between columns.
        drawGroove(painter, option->rect, option->rect.width() >= option->rect.height() ? Qt::Horizontal : Qt::Vertical); return;
    case PE_FrameDockWidget: return;
    case PE_FrameStatusBarItem: return;
    case PE_PanelMenu: painter->fillRect(option->rect, header); return;
    case PE_FrameMenu: painter->save(); painter->setPen(divider); painter->drawRect(option->rect.adjusted(0, 0, -1, -1)); painter->restore(); return;
    case PE_PanelTipLabel: painter->save(); painter->setPen(divider); painter->setBrush(chrome); painter->drawRect(option->rect.adjusted(0, 0, -1, -1)); painter->restore(); return;
    case PE_PanelItemViewItem: {
        const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        QColor fill;
        if (option->state & State_Selected) fill = selected;
        else if (option->state & State_MouseOver) fill = hover;
        else if (item && (item->features & QStyleOptionViewItem::Alternate)) fill = sub;
        if (fill.isValid()) painter->fillRect(option->rect, fill);
        return;
    }
    case PE_PanelItemViewRow: return;
    case PE_Frame: case PE_FrameWindow:
        if (qobject_cast<const QAbstractScrollArea *>(widget)) return;
        painter->save(); painter->setPen(divider); painter->drawRect(option->rect.adjusted(0, 0, -1, -1)); painter->restore(); return;
    case PE_FrameTabWidget: painter->fillRect(option->rect, panel); return;
    case PE_FrameTabBarBase:
        if (!widget || !widget->property("bonatesCollapsedDockGroup").toBool()) bottomGroove(painter, option->rect);
        return;
    case PE_PanelScrollAreaCorner: painter->fillRect(option->rect, panel); return;
    default: QProxyStyle::drawPrimitive(element, option, painter, widget);
    }
}

void PanelStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    switch (element) {
    case CE_ToolBar: drawRaisedBar(painter, option->rect, false, true); return;
    case CE_MenuBarEmptyArea: painter->fillRect(option->rect, chrome); return;
    case CE_Splitter: drawGroove(painter, option->rect, option->rect.width() >= option->rect.height() ? Qt::Horizontal : Qt::Vertical); return;
    case CE_DockWidgetTitle: {
        const auto *dock = qstyleoption_cast<const QStyleOptionDockWidget *>(option);
        painter->fillRect(option->rect, header);
        if (dock) {
            painter->save(); painter->setPen(text); painter->setFont(tabFont());
            painter->drawText(option->rect.adjusted(12, 0, -12, 0), Qt::AlignLeft | Qt::AlignVCenter, dock->title);
            painter->restore();
        }
        return;
    }
    case CE_TabBarTabShape: {
        const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
        if (!tab) break;
        const bool current = tab->state & State_Selected;
        const QRect r = option->rect;
        painter->fillRect(r, current ? panel : header);
        painter->fillRect(QRect(r.right(), r.top(), 1, r.height() - 2), divider);
        if (!widget || !widget->property("bonatesCollapsedDockGroup").toBool()) bottomGroove(painter, r);
        return;
    }
    case CE_TabBarTabLabel: {
        const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
        if (!tab) break;
        QStyleOptionTab copy(*tab);
        const QColor color = (tab->state & (State_Selected | State_MouseOver)) ? text : textDim;
        copy.palette.setColor(QPalette::WindowText, color); copy.palette.setColor(QPalette::ButtonText, color);
        QProxyStyle::drawControl(element, &copy, painter, widget);
        return;
    }
    case CE_HeaderSection: painter->fillRect(option->rect, header);
        painter->save(); painter->setPen(divider); painter->drawLine(option->rect.topRight(), option->rect.bottomRight());
        painter->drawLine(option->rect.bottomLeft(), option->rect.bottomRight()); painter->restore(); return;
    case CE_HeaderEmptyArea: painter->fillRect(option->rect, header); return;
    case CE_ShapedFrame:
        if (qobject_cast<const QAbstractScrollArea *>(widget)) return;
        break;
    case CE_PushButtonLabel: {
        QStyleOptionButton copy(*qstyleoption_cast<const QStyleOptionButton *>(option));
        copy.palette.setColor(QPalette::ButtonText, option->state & State_Enabled ? text : textDisabled);
        QProxyStyle::drawControl(element, &copy, painter, widget);
        return;
    }
    default: break;
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

QRect PanelStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl sub, const QWidget *widget) const {
    if (control == CC_ScrollBar) {
        const auto *bar = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!bar) return QProxyStyle::subControlRect(control, option, sub, widget);
        const bool horizontal = bar->orientation == Qt::Horizontal;
        const QRect r = bar->rect;
        const int length = horizontal ? r.width() : r.height();
        const int range = bar->maximum - bar->minimum;
        int slider = range > 0 ? int(qint64(length) * bar->pageStep / (range + bar->pageStep)) : length;
        slider = std::clamp(slider, std::min(length, proxy()->pixelMetric(PM_ScrollBarSliderMin, bar, widget)), length);
        const int start = sliderPositionFromValue(bar->minimum, bar->maximum, bar->sliderPosition, length - slider, bar->upsideDown);
        auto along = [&](int from, int size) {
            return horizontal ? QRect(r.left() + from, r.top(), size, r.height()) : QRect(r.left(), r.top() + from, r.width(), size);
        };
        switch (sub) {
        case SC_ScrollBarGroove: return r;
        case SC_ScrollBarSlider: return along(start, slider);
        case SC_ScrollBarSubPage: return along(0, start);
        case SC_ScrollBarAddPage: return along(start + slider, length - start - slider);
        case SC_ScrollBarAddLine: case SC_ScrollBarSubLine: case SC_ScrollBarFirst: case SC_ScrollBarLast: return {};
        default: break;
        }
    }
    if (control == CC_ComboBox) {
        const QRect r = option->rect;
        switch (sub) {
        case SC_ComboBoxArrow: return QRect(r.right() - 17, r.top(), 16, r.height());
        case SC_ComboBoxEditField: return QRect(r.left() + 6, r.top() + 1, r.width() - 6 - 18, r.height() - 2);
        case SC_ComboBoxFrame: return r;
        default: break;
        }
    }
    if (control == CC_SpinBox) {
        const auto *spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
        if (spin && spin->buttonSymbols == QAbstractSpinBox::NoButtons && sub == SC_SpinBoxEditField)
            return option->rect.adjusted(2, 1, -4, -1);
    }
    return QProxyStyle::subControlRect(control, option, sub, widget);
}

QStyle::SubControl PanelStyle::hitTestComplexControl(ComplexControl control, const QStyleOptionComplex *option, const QPoint &pos, const QWidget *widget) const {
    if (control == CC_ScrollBar) {
        for (const SubControl sub : {SC_ScrollBarSlider, SC_ScrollBarSubPage, SC_ScrollBarAddPage})
            if (subControlRect(control, option, sub, widget).contains(pos)) return sub;
        return SC_None;
    }
    return QProxyStyle::hitTestComplexControl(control, option, pos, widget);
}

void PanelStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const {
    const bool enabled = option->state & State_Enabled;
    switch (control) {
    case CC_ScrollBar: {
        const auto *bar = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!bar) break;
        // A quiet track: the panel colour with a groove along its inner edge.
        painter->fillRect(option->rect, panel);
        painter->save();
        if (bar->orientation == Qt::Vertical) { painter->setPen(divider); painter->drawLine(option->rect.topLeft(), option->rect.bottomLeft()); }
        else { painter->setPen(divider); painter->drawLine(option->rect.topLeft(), option->rect.topRight()); }
        painter->restore();
        if (bar->maximum == bar->minimum) return;
        const QRectF handle = bar->orientation == Qt::Vertical
            ? QRectF(subControlRect(control, option, SC_ScrollBarSlider, widget)).adjusted(2.5, 2, -1.5, -2)
            : QRectF(subControlRect(control, option, SC_ScrollBarSlider, widget)).adjusted(2, 2.5, -2, -1.5);
        if (handle.isEmpty()) return;
        const bool hot = (bar->activeSubControls & SC_ScrollBarSlider) && (bar->state & (State_MouseOver | State_Sunken));
        painter->save(); painter->setRenderHint(QPainter::Antialiasing); painter->setPen(Qt::NoPen);
        painter->setBrush(hot ? QColor("#5a5a5a") : selected);
        const qreal round = std::min(handle.width(), handle.height()) / 2;
        painter->drawRoundedRect(handle, round, round); painter->restore();
        return;
    }
    case CC_Slider: {
        const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!slider || slider->orientation != Qt::Horizontal) break;
        const QRect groove = subControlRect(control, option, SC_SliderGroove, widget);
        const QRect handle = subControlRect(control, option, SC_SliderHandle, widget);
        painter->save(); painter->setRenderHint(QPainter::Antialiasing);
        const QRectF track(groove.left() + 0.5, groove.center().y() - 2, groove.width() - 1, 4);
        painter->setPen(fieldEdge); painter->setBrush(field); painter->drawRoundedRect(track, 2, 2);
        const QPointF c = QRectF(handle).center();
        const QRectF filled(track.left() + 0.5, track.top() + 0.5, std::max<qreal>(0, c.x() - track.left()), track.height() - 1);
        painter->setPen(Qt::NoPen); painter->setBrush(enabled ? QColor("#7c7c7c") : selected); painter->drawRoundedRect(filled, 1.5, 1.5);
        // Thumb: solid light disc with a dark ring and a 1 px shade below.
        painter->setBrush(QColor(0, 0, 0, 0x80)); painter->drawEllipse(c + QPointF(0, 1), 5.8, 5.8);
        const bool hot = slider->state & State_MouseOver;
        painter->setPen(QPen(divider, 1)); painter->setBrush(!enabled ? textDisabled : hot ? QColor("#f2f2f2") : QColor("#dedede"));
        painter->drawEllipse(c, 5.5, 5.5);
        painter->restore();
        return;
    }
    case CC_ComboBox: {
        const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
        if (!combo) break;
        drawSunkenField(painter, option->rect, enabled, option->state & State_HasFocus);
        const QRect arrow = subControlRect(control, option, SC_ComboBoxArrow, widget);
        filledTriangle(painter, arrow, enabled ? (option->state & State_MouseOver ? text : icon) : textDisabled);
        return;
    }
    case CC_SpinBox: {
        const auto *spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
        if (!spin) break;
        drawSunkenField(painter, option->rect, enabled, option->state & State_HasFocus);
        if (spin->buttonSymbols == QAbstractSpinBox::NoButtons) return;
        for (const auto &[sub, flag, arrow] : {std::tuple{SC_SpinBoxUp, QAbstractSpinBox::StepUpEnabled, Qt::UpArrow},
                                               std::tuple{SC_SpinBoxDown, QAbstractSpinBox::StepDownEnabled, Qt::DownArrow}}) {
            const QRect r = subControlRect(control, option, sub, widget);
            drawChevron(painter, QRectF(r.center().x() - 4, r.center().y() - 3.5, 8, 7), arrow,
                        enabled && (spin->stepEnabled & flag) ? iconDim : textDisabled);
        }
        return;
    }
    case CC_ToolButton: {
        const auto *tool = qstyleoption_cast<const QStyleOptionToolButton *>(option);
        if (!tool) break;
        const QRect button = subControlRect(control, option, SC_ToolButton, widget);
        QStyleOption panelOption(*option); panelOption.rect = button;
        if (!(tool->activeSubControls & SC_ToolButton)) panelOption.state &= ~State_Sunken;
        proxy()->drawPrimitive(PE_PanelButtonTool, &panelOption, painter, widget);
        QStyleOptionToolButton label(*tool); label.rect = button.adjusted(2, 1, -2, -1);
        label.palette.setColor(QPalette::ButtonText, enabled ? text : textDisabled);
        proxy()->drawControl(CE_ToolButtonLabel, &label, painter, widget);
        if (tool->subControls & SC_ToolButtonMenu) {
            const QRect menu = subControlRect(control, option, SC_ToolButtonMenu, widget);
            filledTriangle(painter, menu, iconDim);
        } else if (tool->features & QStyleOptionToolButton::HasMenu) {
            filledTriangle(painter, QRectF(button.right() - 9, button.bottom() - 8, 8, 6), iconDim);
        }
        return;
    }
    default: break;
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

} // namespace bqs_alt
