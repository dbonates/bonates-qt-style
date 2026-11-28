#include "panel_style.h"
#include "engines/main_style.h"
#include "engines/alt_style.h"

#include <QApplication>

namespace BonatesQtStyle {
namespace {
Variant active = Variant::Default;
bool isAlt() { return active == Variant::Alt; }

#define BQS_COPY(ns)                                                                                       \
    PanelTokens::chrome = ns::PanelTokens::chrome; PanelTokens::pasteboard = ns::PanelTokens::pasteboard;  \
    PanelTokens::panel = ns::PanelTokens::panel; PanelTokens::header = ns::PanelTokens::header;            \
    PanelTokens::sub = ns::PanelTokens::sub; PanelTokens::field = ns::PanelTokens::field;                  \
    PanelTokens::fieldEdge = ns::PanelTokens::fieldEdge; PanelTokens::divider = ns::PanelTokens::divider;  \
    PanelTokens::edgeLight = ns::PanelTokens::edgeLight; PanelTokens::seam = ns::PanelTokens::seam;        \
    PanelTokens::button = ns::PanelTokens::button; PanelTokens::buttonHi = ns::PanelTokens::buttonHi;      \
    PanelTokens::buttonHover = ns::PanelTokens::buttonHover; PanelTokens::buttonEdge = ns::PanelTokens::buttonEdge; \
    PanelTokens::buttonDisabled = ns::PanelTokens::buttonDisabled; PanelTokens::hover = ns::PanelTokens::hover; \
    PanelTokens::selected = ns::PanelTokens::selected; PanelTokens::active = ns::PanelTokens::active;      \
    PanelTokens::text = ns::PanelTokens::text; PanelTokens::textDim = ns::PanelTokens::textDim;            \
    PanelTokens::textFaint = ns::PanelTokens::textFaint; PanelTokens::textDisabled = ns::PanelTokens::textDisabled; \
    PanelTokens::icon = ns::PanelTokens::icon; PanelTokens::iconDim = ns::PanelTokens::iconDim;            \
    PanelTokens::accent = ns::PanelTokens::accent; PanelTokens::accentHi = ns::PanelTokens::accentHi;      \
    PanelTokens::accentPress = ns::PanelTokens::accentPress;                                               \
    PanelTokens::fieldHeight = ns::PanelTokens::fieldHeight; PanelTokens::buttonHeight = ns::PanelTokens::buttonHeight; \
    PanelTokens::tabHeight = ns::PanelTokens::tabHeight; PanelTokens::statusHeight = ns::PanelTokens::statusHeight; \
    PanelTokens::rowHeight = ns::PanelTokens::rowHeight;
}

QStyle *createStyle(Variant variant) {
    active = variant;
    if (variant == Variant::Alt) {
        auto *style = new bqs_alt::PanelStyle;
        BQS_COPY(bqs_alt)
        PanelTokens::sectionHeight = 24; PanelTokens::tabTextPadding = 24; PanelTokens::tabTopLight = QColor();
        return style;
    }
    const auto theme = variant == Variant::Mint ? bqs_main::PanelStyle::Mint
                     : variant == Variant::Phosphor ? bqs_main::PanelStyle::Phosphor : bqs_main::PanelStyle::Default;
    auto *style = new bqs_main::PanelStyle(theme);
    BQS_COPY(bqs_main)
    PanelTokens::sectionHeight = 28; PanelTokens::tabTextPadding = 28; PanelTokens::tabTopLight = bqs_main::PanelTokens::bevelHighlight;
    return style;
}

QStyle *apply(Variant variant) {
    QStyle *style = createStyle(variant);
    QApplication::setStyle(style);
    QApplication::setPalette(style->standardPalette());
    return style;
}

Variant activeVariant() { return active; }

QString key(Variant variant) {
    switch (variant) {
    case Variant::Mint: return "bonates-qt-style-mint";
    case Variant::Phosphor: return "bonates-qt-style-phosphor";
    case Variant::Alt: return "bonates-qt-style-alt";
    default: return "bonates-qt-style";
    }
}

QString displayName(Variant variant) {
    switch (variant) {
    case Variant::Mint: return "Bonates Mint";
    case Variant::Phosphor: return "Bonates Phosphor";
    case Variant::Alt: return "Bonates Alt";
    default: return "Bonates";
    }
}

std::optional<Variant> variantFromKey(const QString &name) {
    const QString k = name.trimmed().toLower();
    for (Variant v : {Variant::Default, Variant::Mint, Variant::Phosphor, Variant::Alt})
        if (k == key(v)) return v;
    return std::nullopt;
}

Variant variantFromEnvironment(Variant fallback) {
    return variantFromKey(qEnvironmentVariable("BONATES_STYLE")).value_or(fallback);
}

QFont uiFont(int weight) { return isAlt() ? bqs_alt::PanelStyle::uiFont(weight) : bqs_main::PanelStyle::uiFont(weight); }
QFont monoFont(qreal pixels, int weight) {
    return isAlt() ? bqs_alt::PanelStyle::monoFont(pixels, weight) : bqs_main::PanelStyle::monoFont(pixels, weight);
}
QFont tabFont() { return isAlt() ? bqs_alt::PanelStyle::tabFont() : bqs_main::PanelStyle::engraveFont(11, 500, 0.1); }
QFont sectionFont() { return isAlt() ? bqs_alt::PanelStyle::sectionFont() : bqs_main::PanelStyle::legendFont(); }
QFont labelFont() { return isAlt() ? bqs_alt::PanelStyle::labelFont() : bqs_main::PanelStyle::labelFont(); }

QIcon menuIcon() { return isAlt() ? bqs_alt::PanelStyle::menuIcon() : bqs_main::PanelStyle::menuIcon(); }
void drawGroove(QPainter *p, const QRect &r, Qt::Orientation o) {
    if (isAlt()) bqs_alt::PanelStyle::drawGroove(p, r, o); else bqs_main::PanelStyle::drawGroove(p, r, o);
}
void drawSunkenField(QPainter *p, const QRect &r, bool enabled, bool focus) {
    if (isAlt()) bqs_alt::PanelStyle::drawSunkenField(p, r, enabled, focus);
    else bqs_main::PanelStyle::drawSunkenField(p, r, enabled, focus);
}
void drawRaisedBar(QPainter *p, const QRect &r, bool top, bool bottom) {
    if (isAlt()) bqs_alt::PanelStyle::drawRaisedBar(p, r, top, bottom);
    else bqs_main::PanelStyle::drawRaisedBar(p, r, top, bottom);
}
}
