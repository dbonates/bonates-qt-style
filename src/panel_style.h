#pragma once
// Bonates Qt Style: dark editor styles for Qt 6 Widgets, in four variants.
//
//   Default   near-black instrument panel, amber light    (key "bonates-qt-style")
//   Mint      the same, green light                       (key "bonates-qt-style-mint")
//   Phosphor  the same, blue light                        (key "bonates-qt-style-phosphor")
//   Alt       neutral greys of an image editor, blue      (key "bonates-qt-style-alt")
//
// All four share the typography (IBM Plex Sans, IBM Plex Mono and Barlow Condensed
// in capitals, embedded), the panel widgets in panels.h and the rule that every
// boundary is a two-line groove. Apply one at startup:
//
//   QApplication app(argc, argv);
//   BonatesQtStyle::apply(BonatesQtStyle::Variant::Default);
#include <QColor>
#include <QFont>
#include <QIcon>
#include <QString>
#include <optional>

class QPainter;
class QRect;
class QStyle;

// Colours and metrics of the active variant, filled by createStyle()/apply().
// Use them for custom painting so it follows the style.
namespace PanelTokens {
inline QColor chrome, pasteboard, panel, header, sub, field, fieldEdge, divider, edgeLight, seam;
inline QColor button, buttonHi, buttonHover, buttonEdge, buttonDisabled, hover, selected, active;
inline QColor text, textDim, textFaint, textDisabled, icon, iconDim, accent, accentHi, accentPress;
inline int fieldHeight = 0, buttonHeight = 0, tabHeight = 0, statusHeight = 0, rowHeight = 0;
// Panel widgets (panels.h).
inline int sectionHeight = 0, tabTextPadding = 0;
inline QColor tabTopLight;  // lit top edge of the active panel tab; invalid when the variant has none
}

namespace BonatesQtStyle {
enum class Variant { Default, Mint, Phosphor, Alt };

// Creates the style of a variant and fills PanelTokens. The caller owns it
// (QApplication::setStyle takes ownership).
QStyle *createStyle(Variant variant);
// createStyle + QApplication::setStyle + the variant palette. Call it after
// constructing QApplication and before creating windows.
QStyle *apply(Variant variant);
Variant activeVariant();

QString key(Variant variant);          // "bonates-qt-style", "bonates-qt-style-mint", "bonates-qt-style-phosphor", "bonates-qt-style-alt"
QString displayName(Variant variant);  // "Bonates", "Bonates Mint", "Bonates Phosphor", "Bonates Alt"
std::optional<Variant> variantFromKey(const QString &key);
// BONATES_STYLE=<key>, or the fallback when unset or unknown.
Variant variantFromEnvironment(Variant fallback = Variant::Default);

// Fonts of the active variant.
QFont uiFont(int weight = 400);        // IBM Plex Sans 12 px
QFont monoFont(qreal pixels = 11, int weight = 400);  // IBM Plex Mono, for values and readouts
QFont tabFont();                       // Barlow Condensed capitals: panel tabs
QFont sectionFont();                   // Barlow Condensed capitals: section titles
QFont labelFont();                     // Barlow Condensed capitals: field labels

// Drawing helpers of the active variant.
QIcon menuIcon();
void drawGroove(QPainter *painter, const QRect &rect, Qt::Orientation orientation);
void drawSunkenField(QPainter *painter, const QRect &rect, bool enabled, bool focus);
void drawRaisedBar(QPainter *painter, const QRect &rect, bool topEdge, bool bottomEdge);
}
