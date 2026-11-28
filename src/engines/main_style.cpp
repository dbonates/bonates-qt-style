#include "main_style.h"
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
#include <QPushButton>
#include <QStatusBar>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QToolBar>
#include <QToolButton>
#include <cmath>
#include <tuple>

namespace bqs_main {

using namespace PanelTokens;

// Relief (the paneldark rules in Palheta tones): raised controls have a short
// vertical gradient, a dark edge and a gloss line under the top edge; sunken
// fields have a black edge, a 3-row inner shadow and a light chamfer underneath;
// bars are lit along the top. Surfaces meet at an engraved groove.

namespace {
const QColor fieldShade1(0, 0, 0, 0x66);        // inner shadow of pressed controls and boxes
const QColor disabledField("#13151a");

QString sansFamily = "IBM Plex Sans", monoFamily = "IBM Plex Mono", condFamily = "Barlow Condensed";

QRectF half(const QRect &rect) { return QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5); }

bool inToolBar(const QWidget *widget) { return widget && qobject_cast<const QToolBar *>(widget->parentWidget()); }

bool isDockTabBar(const QWidget *widget) {
    return qobject_cast<const QTabBar *>(widget) && qobject_cast<const QMainWindow *>(widget->parentWidget());
}

qreal controlRound(const QRectF &r) { return std::min(controlRadius, std::min(r.width(), r.height()) / 3.5); }

QColor mix(const QColor &a, const QColor &b, qreal t) {
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}

// A raised control: btn-top to btn-bottom gradient, gloss line, dark edge.
// The default button is the one filled with the theme colour.
void raisedButton(QPainter *p, const QRect &rect, QStyle::State state, bool checked = false, bool primary = false) {
    p->save(); p->setRenderHint(QPainter::Antialiasing);
    QRectF r = half(rect);
    const qreal round = controlRound(r);
    QPainterPath shape; shape.addRoundedRect(r, round, round);
    const bool enabled = state & QStyle::State_Enabled;
    const bool hot = state & QStyle::State_MouseOver, down = state & QStyle::State_Sunken;
    if (!enabled) {
        p->fillPath(shape, buttonDisabled);
        p->setPen(edgeLight);
    } else if (primary) {
        p->fillPath(shape, down ? accentPress : hot ? accentHi : accent);
        p->setPen(down ? accentPress : accent);
    } else if (down || checked) {
        // Pressed into the panel: sunken fill, inner shadow, dark edge.
        p->fillPath(shape, checked && !down ? active : field);
        p->setClipPath(shape); p->setPen(fieldShade1); p->drawLine(QPointF(r.left(), r.top() + 1), QPointF(r.right(), r.top() + 1));
        p->setClipping(false);
        p->setPen(bevelEdge);
    } else {
        // Solid face; the relief is the gloss line and the dark edge.
        p->fillPath(shape, hot ? buttonHover : buttonHi);
        p->setPen(bevelGloss); p->drawLine(QPointF(r.left() + round, r.top() + 1), QPointF(r.right() - round, r.top() + 1));
        p->setPen(bevelEdge);
    }
    p->setBrush(Qt::NoBrush); p->drawPath(shape);
    p->restore();
}

// Ghost button: no fill until hovered, then panel-2.
void flatHover(QPainter *p, const QRect &rect, QStyle::State state) {
    if (!(state & QStyle::State_Enabled)) return;
    QColor fill;
    if (state & (QStyle::State_Sunken | QStyle::State_On)) fill = active;
    else if (state & QStyle::State_MouseOver) fill = panel2;
    else return;
    p->save(); p->setRenderHint(QPainter::Antialiasing); p->setPen(Qt::NoPen); p->setBrush(fill);
    const QRectF r(rect); p->drawRoundedRect(r, controlRound(r), controlRound(r)); p->restore();
}

void filledTriangle(QPainter *p, const QRectF &rect, const QColor &color) {
    const QPointF c = rect.center();
    QPainterPath path; path.moveTo(c.x() - 3.5, c.y() - 1.75); path.lineTo(c.x() + 3.5, c.y() - 1.75); path.lineTo(c.x(), c.y() + 2.25); path.closeSubpath();
    p->save(); p->setRenderHint(QPainter::Antialiasing); p->fillPath(path, color); p->restore();
}

// A bottom edge shared by bars: dark band then light band, the last two rows of rect.
void bottomGroove(QPainter *p, const QRect &rect) {
    p->fillRect(QRect(rect.left(), rect.bottom() - 1, rect.width(), 1), divider);
    p->fillRect(QRect(rect.left(), rect.bottom(), rect.width(), 1), edgeLight);
}
}

// ---- themes ----------------------------------------------------------------

void PanelStyle::applyTheme(Theme theme) {
    switch (theme) {
    case Mint: accent = QColor("#008d0f"); break;
    case Phosphor: accent = QColor("#0376bb"); break;
    default: accent = QColor("#ff9414"); break;
    }
    accentHi = mix(accent, Qt::white, 0.12);
    accentPress = mix(accent, Qt::black, 0.15);
    accentSoft = mix(panel, accent, 0.14);
}

PanelStyle::PanelStyle() : PanelStyle(Default) {}

PanelStyle::PanelStyle(Theme theme) : QProxyStyle(QStyleFactory::create("Fusion")) {
    setObjectName("bonates-qt-style");
    applyTheme(theme);
    loadFonts();
}

// ---- fonts -----------------------------------------------------------------

void PanelStyle::loadFonts() { bqs_loadFonts(sansFamily, monoFamily, condFamily); }

QFont PanelStyle::uiFont(int weight) {
    loadFonts();
    QFont font(sansFamily); font.setPixelSize(fontPixels); font.setWeight(QFont::Weight(weight));
    font.setStyleHint(QFont::SansSerif);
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

QFont PanelStyle::legendFont() { return engraveFont(12, 600, 0.13); }
QFont PanelStyle::labelFont() { return engraveFont(11, 500, 0.12); }

// ---- surfaces --------------------------------------------------------------

void PanelStyle::drawSunkenField(QPainter *p, const QRect &rect, bool enabled, bool focus) {
    p->save(); p->setRenderHint(QPainter::Antialiasing);
    // The field sits 1 px higher and a light chamfer catches the bottom edge.
    const QRectF r = half(rect.adjusted(0, 0, 0, -1));
    const qreal round = std::min<qreal>(radius, r.height() / 4);
    QPainterPath shape; shape.addRoundedRect(r, round, round);
    QPainterPath chamfer; chamfer.addRoundedRect(QRectF(rect).adjusted(0, 1, 0, 0), round, round);
    p->fillPath(chamfer, bevelHighlight);
    p->fillPath(shape, enabled ? field : disabledField);
    p->setClipPath(shape);
    // Inset, inset 0 1px 3px: three fading rows under the top edge and a faint
    // shade down the left side, so the value sits below the panel.
    const QColor rows[] = {QColor(0, 0, 0, 0x99), QColor(0, 0, 0, 0x4d), QColor(0, 0, 0, 0x1f)};
    for (int i = 0; i < 3; ++i) { p->setPen(rows[i]); p->drawLine(QPointF(r.left(), r.top() + 1 + i), QPointF(r.right(), r.top() + 1 + i)); }
    p->setPen(QColor(0, 0, 0, 0x33)); p->drawLine(QPointF(r.left() + 1, r.top() + 1), QPointF(r.left() + 1, r.bottom() - 1));
    p->setClipping(false);
    // Focus is a silk ring, as everywhere in Palheta; the accent stays for live state.
    p->setPen(focus ? QColor(text.red(), text.green(), text.blue(), 0xb0) : sunkenEdge);
    p->setBrush(Qt::NoBrush); p->drawPath(shape);
    p->restore();
}

void PanelStyle::drawRaisedBar(QPainter *p, const QRect &rect, bool topEdge, bool bottomEdge) {
    // Flat: one solid colour; the relief is the lit top line and the groove.
    p->fillRect(rect, panel);
    if (topEdge) {
        p->fillRect(QRect(rect.left(), rect.top(), rect.width(), 1), divider);
        p->fillRect(QRect(rect.left(), rect.top() + 1, rect.width(), 1), edgeLight);
    } else {
        p->fillRect(QRect(rect.left(), rect.top(), rect.width(), 1), bevelHighlight); // lit top edge
    }
    if (bottomEdge) bottomGroove(p, rect);
}

void PanelStyle::drawGroove(QPainter *p, const QRect &rect, Qt::Orientation orientation) {
    // Filled 1 px bands, not lines, so each band is exactly one logical pixel at any scale.
    p->fillRect(rect, panel);
    if (orientation == Qt::Horizontal) {
        const int y = rect.top() + std::max(0, rect.height() / 2 - 1);
        p->fillRect(QRect(rect.left(), y, rect.width(), 1), divider);
        p->fillRect(QRect(rect.left(), y + 1, rect.width(), 1), edgeLight);
    } else {
        const int x = rect.left() + std::max(0, rect.width() / 2 - 1);
        p->fillRect(QRect(x, rect.top(), 1, rect.height()), divider);
        p->fillRect(QRect(x + 1, rect.top(), 1, rect.height()), edgeLight);
    }
}

// ---- palette and polish ----------------------------------------------------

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
    set(QPalette::PlaceholderText, textFaint, textDisabled);
    set(QPalette::Button, buttonHi, buttonDisabled);
    set(QPalette::ButtonText, text, textDisabled);
    set(QPalette::BrightText, Qt::white, Qt::white);
    set(QPalette::Light, edgeLight, edgeLight);
    set(QPalette::Midlight, buttonHi, buttonHi);
    set(QPalette::Mid, sub, sub);
    set(QPalette::Dark, divider, divider);
    set(QPalette::Shadow, Qt::black, Qt::black);
    set(QPalette::Highlight, mix(panel, accent, 0.32), selected);
    set(QPalette::HighlightedText, text, textDim);
    set(QPalette::Link, accent, textDisabled);
    set(QPalette::LinkVisited, accent, textDisabled);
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
        || qobject_cast<QToolButton *>(widget) || qobject_cast<QTabBar *>(widget) || qobject_cast<QPushButton *>(widget))
        widget->setAttribute(Qt::WA_Hover);
    // Values are readouts: typed fields use the mono face, without step arrows.
    if (auto *spin = qobject_cast<QAbstractSpinBox *>(widget)) {
        spin->setButtonSymbols(QAbstractSpinBox::NoButtons); spin->setFont(monoFont(12));
    }
    if (qobject_cast<QLineEdit *>(widget) && !qobject_cast<QAbstractSpinBox *>(widget->parentWidget())
        && !qobject_cast<QComboBox *>(widget->parentWidget()))
        widget->setFont(monoFont(12));
    if (auto *view = qobject_cast<QAbstractItemView *>(widget)) {
        view->setAttribute(Qt::WA_Hover); view->viewport()->setAttribute(Qt::WA_Hover);
        QPalette p = view->palette(); p.setColor(QPalette::Base, panel); view->setPalette(p);
    }
    if (isDockTabBar(widget)) {
        auto *bar = static_cast<QTabBar *>(widget);
        bar->setExpanding(false); bar->setDrawBase(true); bar->setAutoFillBackground(true);
        QPalette p = bar->palette(); p.setColor(QPalette::Window, header); bar->setPalette(p);
        bar->setFont(engraveFont(11, 500, 0.1));
    }
    // Dim labels (PlaceholderText role) are field labels: silk-screen engraving.
    // The role is usually set after construction, so it is checked when shown.
    if (qobject_cast<QLabel *>(widget)) widget->installEventFilter(this);
    if (qobject_cast<QStatusBar *>(widget) || qobject_cast<QToolBar *>(widget)) {
        widget->installEventFilter(this);
        if (qobject_cast<QStatusBar *>(widget)) {
            QPalette p = widget->palette(); p.setColor(QPalette::WindowText, textDim); widget->setPalette(p);
            widget->setFont(monoFont(11)); widget->setFixedHeight(statusHeight);
        }
    }
}

void PanelStyle::unpolish(QWidget *widget) {
    if (qobject_cast<QStatusBar *>(widget) || qobject_cast<QToolBar *>(widget) || qobject_cast<QLabel *>(widget))
        widget->removeEventFilter(this);
    QProxyStyle::unpolish(widget);
}

bool PanelStyle::eventFilter(QObject *object, QEvent *event) {
    if (event->type() == QEvent::Show) {
        if (auto *label = qobject_cast<QLabel *>(object);
            label && label->foregroundRole() == QPalette::PlaceholderText && !label->property("palhetaLabel").toBool()) {
            label->setProperty("palhetaLabel", true);
            // Short labels are engraved; wrapped or long text is a hint (Plex Sans 11.5 px, silk-3).
            const bool hint = label->wordWrap() || label->text().simplified().count(' ') >= 3;
            if (hint) { QFont f = uiFont(); f.setPixelSize(11); label->setFont(f); }
            else label->setFont(labelFont());
        }
    }
    // QStatusBar paints only its item frames, so its bar is drawn here first.
    if (event->type() == QEvent::Paint) {
        if (auto *bar = qobject_cast<QStatusBar *>(object)) {
            QPainter p(bar); drawRaisedBar(&p, bar->rect(), true, false);
        }
    }
    return QProxyStyle::eventFilter(object, event);
}

// ---- metrics ---------------------------------------------------------------

int PanelStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const {
    switch (metric) {
    case PM_ScrollBarExtent: return 9;
    case PM_ScrollBarSliderMin: return 24;
    case PM_SplitterWidth: return 2;
    case PM_DockWidgetSeparatorExtent: return 2;
    case PM_DockWidgetFrameWidth: return 0;
    case PM_DockWidgetTitleMargin: return 6;
    case PM_SliderThickness: return 18;
    case PM_SliderLength: return 14;
    case PM_SliderControlThickness: return 14;
    case PM_IndicatorWidth: case PM_IndicatorHeight: return 15;
    case PM_ExclusiveIndicatorWidth: case PM_ExclusiveIndicatorHeight: return 15;
    case PM_CheckBoxLabelSpacing: case PM_RadioButtonLabelSpacing: return 7;
    case PM_ToolBarIconSize: return 16;
    case PM_SmallIconSize: return 16;
    case PM_ButtonIconSize: return 16;
    case PM_ToolBarHandleExtent: return 0;
    case PM_ToolBarItemSpacing: return 8;
    case PM_ToolBarItemMargin: return 0;
    case PM_ToolBarFrameWidth: return 4;
    case PM_ToolBarSeparatorExtent: return 15;
    case PM_TabBarTabHSpace: return 28;
    case PM_TabBarTabVSpace: return tabHeight - QFontMetrics(engraveFont(11, 500, 0.1)).height();
    case PM_TabBarBaseOverlap: return 2;
    case PM_TabBarBaseHeight: return 2;
    case PM_TabBarTabShiftVertical: case PM_TabBarTabShiftHorizontal: return 0;
    case PM_ButtonShiftVertical: return 1; // pressing moves the label down 1 px
    case PM_ButtonShiftHorizontal: return 0;
    case PM_MenuBarPanelWidth: return 0;
    case PM_TitleBarHeight: return tabHeight;
    case PM_MdiSubWindowFrameWidth: return 3;
    case PM_DefaultFrameWidth:
        // Scroll areas sit flush; their edges are the grooves around them.
        if (qobject_cast<const QAbstractScrollArea *>(widget)) return 0;
        return 1;
    case PM_SpinBoxFrameWidth: case PM_ComboBoxFrameWidth: return 2;
    case PM_ButtonMargin: return 13;
    case PM_LayoutHorizontalSpacing: case PM_LayoutVerticalSpacing: return 8;
    default: return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

QSize PanelStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget) const {
    QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
    switch (type) {
    case CT_LineEdit: case CT_SpinBox:
        result.setHeight(fieldHeight); break;
    case CT_ComboBox:
        result = QSize(size.width() + 8 + 8 + 14, fieldHeight); break;
    case CT_PushButton:
        result = QSize(std::max(size.width() + 26, 64), buttonHeight); break;
    case CT_ToolButton:
        if (inToolBar(widget)) {
            const auto *tool = qstyleoption_cast<const QStyleOptionToolButton *>(option);
            const bool iconOnly = tool && (tool->toolButtonStyle == Qt::ToolButtonIconOnly || tool->text.isEmpty());
            result = QSize(iconOnly ? 30 : size.width() + 22, buttonHeight);
        }
        break;
    case CT_CheckBox: case CT_RadioButton:
        result.setHeight(std::max(result.height(), 18)); break;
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
    // Scroll bars overlay the content (no gutter); the style always draws the
    // thumb, so it stays visible instead of fading out.
    case SH_ScrollBar_Transient: return 1;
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

// ---- glyphs ----------------------------------------------------------------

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
        p.setPen(QPen(textDim, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.setBrush(Qt::NoBrush);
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

// ---- drawing ---------------------------------------------------------------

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
    case PE_PanelButtonCommand: {
        const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
        const bool primary = button && (button->features & QStyleOptionButton::DefaultButton);
        raisedButton(painter, option->rect, option->state, option->state & State_On, primary);
        return;
    }
    case PE_PanelButtonTool:
        if (inToolBar(widget)) raisedButton(painter, option->rect, option->state, option->state & State_On);
        else flatHover(painter, option->rect, option->state);
        return;
    case PE_IndicatorCheckBox: {
        painter->save(); painter->setRenderHint(QPainter::Antialiasing);
        const QRectF box = half(option->rect);
        const bool on = option->state & State_On, partial = option->state & State_NoChange;
        QPainterPath shape; shape.addRoundedRect(box, tagRadius, tagRadius);
        if ((on || partial) && enabled) {
            painter->fillPath(shape, accent); painter->setPen(accentPress);
        } else {
            painter->fillPath(shape, enabled ? field : disabledField);
            painter->setClipPath(shape); painter->setPen(fieldShade1);
            painter->drawLine(QPointF(box.left(), box.top() + 1), QPointF(box.right(), box.top() + 1)); painter->setClipping(false);
            painter->setPen(option->state & State_MouseOver ? buttonEdge : sunkenEdge);
        }
        painter->setBrush(Qt::NoBrush); painter->drawPath(shape);
        painter->setPen(QPen(enabled ? onAccent : textDisabled, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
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
        painter->setPen(on && enabled ? accentPress : sunkenEdge); painter->setBrush(on && enabled ? accent : field); painter->drawEllipse(box);
        if (on) { painter->setPen(Qt::NoPen); painter->setBrush(enabled ? onAccent : textDisabled); painter->drawEllipse(box.center(), 2.5, 2.5); }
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
        const QRect r = option->rect;
        if (option->state & State_Horizontal) {
            const int x = r.center().x(), top = r.center().y() - 10;
            painter->fillRect(QRect(x, top, 1, 20), divider);
            painter->fillRect(QRect(x + 1, top, 1, 20), edgeLight);
        } else {
            const int y = r.center().y();
            painter->fillRect(QRect(r.left() + 4, y, r.width() - 8, 1), divider);
            painter->fillRect(QRect(r.left() + 4, y + 1, r.width() - 8, 1), edgeLight);
        }
        return;
    }
    case PE_IndicatorToolBarHandle: return;
    case PE_IndicatorDockWidgetResizeHandle:
        drawGroove(painter, option->rect, option->rect.width() >= option->rect.height() ? Qt::Horizontal : Qt::Vertical); return;
    case PE_FrameDockWidget: return;
    case PE_FrameStatusBarItem: return;
    case PE_PanelMenu: painter->fillRect(option->rect, panel); return;
    case PE_FrameMenu: painter->save(); painter->setPen(buttonEdge); painter->drawRect(option->rect.adjusted(0, 0, -1, -1)); painter->restore(); return;
    case PE_PanelTipLabel: painter->save(); painter->setPen(buttonEdge); painter->setBrush(chrome); painter->drawRect(option->rect.adjusted(0, 0, -1, -1)); painter->restore(); return;
    case PE_PanelItemViewItem: {
        const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (option->state & State_Selected) {
            // Palheta selection: white 5.5% with an inset gloss on top.
            painter->fillRect(option->rect, selected);
            painter->fillRect(QRect(option->rect.left(), option->rect.top(), option->rect.width(), 1), QColor(255, 255, 255, 13));
        } else if (option->state & State_MouseOver) {
            painter->fillRect(option->rect, hover);
        } else if (item && (item->features & QStyleOptionViewItem::Alternate)) {
            painter->fillRect(option->rect, sub);
        }
        return;
    }
    case PE_PanelItemViewRow: return;
    case PE_FrameWindow: {
        // Subwindow frame: raised, a dark outer edge with a light line inside.
        const QRect r = option->rect;
        painter->fillRect(r, panel);
        painter->save(); painter->setPen(bevelEdge); painter->drawRect(r.adjusted(0, 0, -1, -1));
        painter->setPen(edgeLight); painter->drawRect(r.adjusted(1, 1, -2, -2)); painter->restore();
        return;
    }
    case PE_Frame:
        if (qobject_cast<const QAbstractScrollArea *>(widget)) return;
        painter->save(); painter->setPen(edgeLight); painter->drawRect(option->rect.adjusted(0, 0, -1, -1)); painter->restore(); return;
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
    case CE_MenuBarEmptyArea: painter->fillRect(option->rect, header); return;
    case CE_Splitter: drawGroove(painter, option->rect, option->rect.width() >= option->rect.height() ? Qt::Horizontal : Qt::Vertical); return;
    case CE_DockWidgetTitle: {
        const auto *dock = qstyleoption_cast<const QStyleOptionDockWidget *>(option);
        painter->fillRect(option->rect, header);
        if (dock) {
            painter->save(); painter->setPen(text); painter->setFont(engraveFont(11, 500, 0.1));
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
        painter->fillRect(r, current ? panel : (tab->state & State_MouseOver ? hover : header));
        if (current) painter->fillRect(QRect(r.left(), r.top(), r.width() - 1, 1), bevelHighlight);
        painter->fillRect(QRect(r.right(), r.top(), 1, r.height() - 2), divider);
        if (!widget || !widget->property("bonatesCollapsedDockGroup").toBool()) bottomGroove(painter, r);
        return;
    }
    case CE_TabBarTabLabel: {
        const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
        if (!tab) break;
        QStyleOptionTab copy(*tab);
        const QColor color = tab->state & State_Selected ? text : tab->state & State_MouseOver ? textDim : textFaint;
        copy.palette.setColor(QPalette::WindowText, color); copy.palette.setColor(QPalette::ButtonText, color);
        QProxyStyle::drawControl(element, &copy, painter, widget);
        return;
    }
    case CE_HeaderSection:
        painter->fillRect(option->rect, header);
        painter->fillRect(QRect(option->rect.right(), option->rect.top(), 1, option->rect.height()), divider);
        bottomGroove(painter, option->rect);
        return;
    case CE_HeaderLabel: {
        const auto *headerOption = qstyleoption_cast<const QStyleOptionHeader *>(option);
        if (!headerOption) break;
        painter->save(); painter->setFont(engraveFont(10.5, 500, 0.12)); painter->setPen(textFaint);
        painter->drawText(option->rect.adjusted(4, 0, -4, 0), int(headerOption->textAlignment) | Qt::AlignVCenter, headerOption->text);
        painter->restore(); return;
    }
    case CE_HeaderEmptyArea: painter->fillRect(option->rect, header); return;
    case CE_ShapedFrame:
        if (qobject_cast<const QAbstractScrollArea *>(widget)) return;
        break;
    case CE_PushButtonLabel: {
        QStyleOptionButton copy(*qstyleoption_cast<const QStyleOptionButton *>(option));
        const bool primary = copy.features & QStyleOptionButton::DefaultButton;
        const bool enabled = option->state & State_Enabled;
        copy.palette.setColor(QPalette::ButtonText, !enabled ? textDisabled : primary ? onAccent : text);
        if (primary && enabled) {
            painter->save(); QFont bold = painter->font(); bold.setWeight(QFont::DemiBold); painter->setFont(bold);
            QProxyStyle::drawControl(element, &copy, painter, widget);
            painter->restore(); return;
        }
        QProxyStyle::drawControl(element, &copy, painter, widget);
        return;
    }
    case CE_MenuItem: {
        // Fusion draws the highlight in Highlight; Palheta tints with accent-soft.
        const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        if (!item) break;
        QStyleOptionMenuItem copy(*item);
        copy.palette.setColor(QPalette::Highlight, accentSoft);
        copy.palette.setColor(QPalette::HighlightedText, text);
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
        case SC_ComboBoxArrow: return QRect(r.right() - 19, r.top(), 18, r.height());
        case SC_ComboBoxEditField: return QRect(r.left() + 8, r.top() + 1, r.width() - 8 - 20, r.height() - 2);
        case SC_ComboBoxFrame: return r;
        default: break;
        }
    }
    if (control == CC_SpinBox) {
        const auto *spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
        if (spin && spin->buttonSymbols == QAbstractSpinBox::NoButtons && sub == SC_SpinBoxEditField)
            return option->rect.adjusted(4, 1, -6, -1);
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
        // No track: a thin flat thumb of translucent silk over the content,
        // 3 px wide, 5 px while hovered or dragged.
        if (bar->maximum == bar->minimum) return;
        const bool hot = bar->state & (State_MouseOver | State_Sunken);
        const qreal thickness = hot ? 5 : 3;
        const QRectF slot = subControlRect(control, option, SC_ScrollBarSlider, widget);
        const QRectF handle = bar->orientation == Qt::Vertical
            ? QRectF(slot.right() + 1 - 2 - thickness, slot.top() + 2, thickness, slot.height() - 4)
            : QRectF(slot.left() + 2, slot.bottom() + 1 - 2 - thickness, slot.width() - 4, thickness);
        if (handle.isEmpty()) return;
        painter->save(); painter->setRenderHint(QPainter::Antialiasing); painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(text.red(), text.green(), text.blue(), (bar->state & State_Sunken) ? 0x70 : hot ? 0x55 : 0x38));
        painter->drawRoundedRect(handle, 1, 1); painter->restore();
        return;
    }
    case CC_Slider: {
        const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!slider) break;
        const bool horizontal = slider->orientation == Qt::Horizontal;
        const QRect groove = subControlRect(control, option, SC_SliderGroove, widget);
        const QRect handle = subControlRect(control, option, SC_SliderHandle, widget);
        painter->save(); painter->setRenderHint(QPainter::Antialiasing);
        // Track: 8 px, radius 2, black edge, inner shadow and chamfer; the filled part is lit.
        const QRectF trackRect = horizontal ? QRectF(groove.left() + 0.5, groove.center().y() - 3.5, groove.width() - 1, 8)
                                            : QRectF(groove.center().x() - 3.5, groove.top() + 0.5, 8, groove.height() - 1);
        painter->setPen(Qt::NoPen); painter->setBrush(bevelHighlight); painter->drawRoundedRect(trackRect.translated(0, 1), tagRadius, tagRadius);
        painter->setPen(sunkenEdge); painter->setBrush(field); painter->drawRoundedRect(trackRect, tagRadius, tagRadius);
        painter->setPen(QColor(0, 0, 0, 0x80));
        painter->drawLine(QPointF(trackRect.left() + 1, trackRect.top() + 1), QPointF(trackRect.right() - 1, trackRect.top() + 1));
        const QPointF c = QRectF(handle).center();
        // Lit from the minimum to the thumb: left to right, or bottom to top.
        const QRectF filled = horizontal
            ? QRectF(trackRect.left() + 1, trackRect.top() + 1, std::max<qreal>(0, c.x() - trackRect.left() - 1), trackRect.height() - 2)
            : QRectF(trackRect.left() + 1, c.y(), trackRect.width() - 2, std::max<qreal>(0, trackRect.bottom() - 1 - c.y()));
        painter->setPen(Qt::NoPen); painter->setBrush(enabled ? accent : textDisabled); painter->drawRoundedRect(filled, 1, 1);
        // Thumb: a round raised button, the same fill, dark edge and gloss as push buttons.
        const bool hot = slider->state & State_MouseOver;
        const bool down = (slider->activeSubControls & SC_SliderHandle) && (slider->state & State_Sunken);
        const QColor face = !enabled ? buttonDisabled : down ? button : hot ? buttonHover : buttonHi;
        painter->setPen(QPen(bevelEdge, 1)); painter->setBrush(face); painter->drawEllipse(c, 7, 7);
        if (enabled && !down) {
            painter->setPen(QPen(bevelGloss, 1)); painter->setBrush(Qt::NoBrush);
            painter->drawArc(QRectF(c.x() - 5.5, c.y() - 5.5, 11, 11), 40 * 16, 100 * 16);
        }
        painter->restore();
        return;
    }
    case CC_Dial: {
        // Palheta knob: a dark flat face (app-fill) with the bevel edge, a lit
        // pointer in the theme colour and engraved notches around it.
        const auto *dial = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!dial) break;
        const QRectF area = QRectF(option->rect).adjusted(1, 1, -1, -1);
        const qreal side = std::min(area.width(), area.height());
        const QPointF c = area.center();
        const bool notches = dial->subControls & SC_DialTickmarks;
        const qreal r = side / 2 - (notches ? 9 : 2);
        if (r < 6) break;
        const int range = dial->maximum - dial->minimum;
        qreal a = range > 0 ? qreal(dial->sliderPosition - dial->minimum) / range : 0;
        if (dial->upsideDown) a = 1 - a;
        auto angleAt = [&](qreal t) { return dial->dialWrapping ? M_PI * 1.5 - t * 2 * M_PI : (M_PI * 8 - t * 10 * M_PI) / 6; };
        auto pointAt = [&](qreal angle, qreal radius) { return c + QPointF(std::cos(angle) * radius, -std::sin(angle) * radius); };
        painter->save(); painter->setRenderHint(QPainter::Antialiasing);
        if (notches && range > 0) {
            const int step = std::max(1, dial->tickInterval > 0 ? dial->tickInterval : dial->pageStep);
            const int count = std::clamp(range / step, 2, 60);
            for (int i = 0; i <= count; ++i) {
                const qreal t = qreal(i) / count;
                const bool major = i == 0 || i == count || (count >= 8 && i % (count / 4 ? count / 4 : 1) == 0);
                painter->setPen(QPen(major ? textFaint : edgeLight, major ? 1.4 : 1.1, Qt::SolidLine, Qt::RoundCap));
                painter->drawLine(pointAt(angleAt(t), r + 3), pointAt(angleAt(t), r + (major ? 8 : 6)));
                if (dial->dialWrapping && i == count) break;
            }
        }
        // Chamfer below, then the face with its dark edge and a gloss arc on top.
        painter->setPen(Qt::NoPen); painter->setBrush(bevelHighlight); painter->drawEllipse(c + QPointF(0, 1), r, r);
        const bool hot = option->state & State_MouseOver;
        painter->setBrush(!enabled ? buttonDisabled : hot ? QColor("#2a2d32") : QColor("#25272b"));
        painter->setPen(QPen(bevelEdge, 1)); painter->drawEllipse(c, r, r);
        painter->setPen(QPen(bevelGloss, 1)); painter->setBrush(Qt::NoBrush);
        painter->drawArc(QRectF(c.x() - r + 1.5, c.y() - r + 1.5, 2 * r - 3, 2 * r - 3), 30 * 16, 120 * 16);
        // Pointer: 2 px line in the theme colour, from inside the face to near its edge.
        const qreal angle = angleAt(a);
        painter->setPen(QPen(enabled ? accent : textDisabled, 2.2, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(pointAt(angle, r * 0.38), pointAt(angle, r - 4));
        if (option->state & State_HasFocus) {
            painter->setPen(QPen(QColor(text.red(), text.green(), text.blue(), 0x90), 1)); painter->setBrush(Qt::NoBrush);
            painter->drawEllipse(c, r + 1.5, r + 1.5);
        }
        painter->restore();
        return;
    }
    case CC_TitleBar: {
        // Subwindow title bar: a flat bar lit along the top, a pilot light in the
        // theme colour on the active window, the title engraved, flat bevel buttons.
        const auto *bar = qstyleoption_cast<const QStyleOptionTitleBar *>(option);
        if (!bar) break;
        const bool activeWindow = (bar->titleBarState & Qt::WindowActive) || (option->state & State_Active);
        const QRect r = option->rect;
        painter->fillRect(r, activeWindow ? panel2 : header);
        painter->fillRect(QRect(r.left(), r.top(), r.width(), 1), bevelHighlight);
        bottomGroove(painter, r);
        painter->save(); painter->setRenderHint(QPainter::Antialiasing);
        if (bar->subControls & SC_TitleBarSysMenu) {
            const QRect menu = proxy()->subControlRect(control, option, SC_TitleBarSysMenu, widget);
            if (menu.isValid()) {
                const QPointF c = QRectF(menu).center();
                if (activeWindow) {
                    // Luz-piloto: an accent disc inside a solid translucent halo.
                    painter->setPen(Qt::NoPen); painter->setBrush(QColor(accent.red(), accent.green(), accent.blue(), 0x38));
                    painter->drawEllipse(c, 7, 7);
                    painter->setBrush(accent); painter->drawEllipse(c, 4, 4);
                } else {
                    painter->setPen(QPen(buttonEdge, 1)); painter->setBrush(QColor(255, 255, 255, 14)); painter->drawEllipse(c, 4, 4);
                }
            }
        }
        if (bar->subControls & SC_TitleBarLabel) {
            QRect label = proxy()->subControlRect(control, option, SC_TitleBarLabel, widget);
            const QFont font = engraveFont(12, 600, 0.14);
            painter->setFont(font); painter->setPen(activeWindow ? text : textFaint);
            painter->drawText(label.adjusted(4, 0, -4, -1), Qt::AlignLeft | Qt::AlignVCenter,
                              QFontMetrics(font).elidedText(bar->text, Qt::ElideRight, label.width() - 8));
        }
        struct Button { SubControl sub; int glyph; };
        const Button buttons[] = {{SC_TitleBarCloseButton, 0}, {SC_TitleBarMaxButton, 1}, {SC_TitleBarMinButton, 2},
                                  {SC_TitleBarNormalButton, 3}, {SC_TitleBarShadeButton, 4}, {SC_TitleBarUnshadeButton, 5},
                                  {SC_TitleBarContextHelpButton, 6}};
        for (const Button &b : buttons) {
            if (!(bar->subControls & b.sub)) continue;
            const QRect br = proxy()->subControlRect(control, option, b.sub, widget);
            if (!br.isValid()) continue;
            const QRect button = br.adjusted(1, 1, -1, -1);
            QStyle::State st = option->state & State_Enabled;
            if (bar->activeSubControls & b.sub) st |= option->state & (State_MouseOver | State_Sunken);
            raisedButton(painter, button, st);
            const QRectF g = QRectF(button).adjusted(5.5, 5.5, -5.5, -5.5).translated(0, (st & State_Sunken) ? 1 : 0);
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(QPen(activeWindow ? icon : iconDim, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); painter->setBrush(Qt::NoBrush);
            switch (b.glyph) {
            case 0: painter->drawLine(g.topLeft(), g.bottomRight()); painter->drawLine(g.topRight(), g.bottomLeft()); break;
            case 1: painter->drawRect(g); break;
            case 2: painter->drawLine(QPointF(g.left(), g.bottom()), QPointF(g.right(), g.bottom())); break;
            case 3: {
                const qreal d = g.width() * 0.3;
                painter->drawRect(QRectF(g.left(), g.top() + d, g.width() - d, g.height() - d));
                painter->drawPolyline(QPolygonF({QPointF(g.left() + d, g.top() + d), QPointF(g.left() + d, g.top()),
                                                 QPointF(g.right(), g.top()), QPointF(g.right(), g.bottom() - d), QPointF(g.right() - d, g.bottom() - d)}));
                break;
            }
            case 4: drawChevron(painter, g, Qt::UpArrow, activeWindow ? icon : iconDim); break;
            case 5: drawChevron(painter, g, Qt::DownArrow, activeWindow ? icon : iconDim); break;
            default: painter->drawText(g.adjusted(-2, -2, 2, 2), Qt::AlignCenter, QStringLiteral("?")); break;
            }
        }
        painter->restore();
        return;
    }
    case CC_ComboBox: {
        const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
        if (!combo) break;
        drawSunkenField(painter, option->rect, enabled, option->state & State_HasFocus);
        const QRect arrow = subControlRect(control, option, SC_ComboBoxArrow, widget);
        filledTriangle(painter, arrow, enabled ? (option->state & State_MouseOver ? text : textDim) : textDisabled);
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
        // Section headers (PanelSection) are legends, not buttons: no hover fill.
        const bool legend = widget && widget->property("panelSectionHeader").toBool();
        if (!legend) proxy()->drawPrimitive(PE_PanelButtonTool, &panelOption, painter, widget);
        QStyleOptionToolButton label(*tool); label.rect = button.adjusted(legend ? 6 : 2, 1, -2, -1);
        if (legend) label.rect.adjust(0, 0, 0, -2);
        label.palette.setColor(QPalette::ButtonText, !enabled ? textDisabled
                                                     : legend ? (tool->state & State_MouseOver ? text : textDim) : text);
        if ((tool->state & State_Sunken) && !legend && inToolBar(widget)) label.rect.translate(0, 1);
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

} // namespace bqs_main
