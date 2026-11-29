#pragma once
// Palheta for Qt 6 Widgets: a dark instrument panel with engraved grooves,
// silk-screen labels and a single lit colour (the theme accent). Port of the
// Palheta design system. It is a QProxyStyle
// over Fusion, needs no style sheet, and keeps the API of bonates-qt-style
// (paneldark) so apps can switch between the two.
#include <QColor>
#include <QProxyStyle>

// Internal engine of bonates-qt-style (Palheta, Palheta Mint, Palheta Fósforo). Applications use panel_style.h.
namespace bqs_main {
namespace PanelTokens {
// Neutral chrome. Translucent Palheta tokens are given here already blended
// over the surface they sit on, so painting needs no alpha.
inline const QColor chrome("#24272d");      // panel-3: tooltips, raised neutral blocks
inline const QColor pasteboard("#0d0e10");  // ink: stage behind the document
inline const QColor panel("#16181c");       // columns, bars, dialogs
inline const QColor panel2("#1d2025");
inline const QColor header("#131518");      // header-bottom: tab strip behind panel tabs
inline const QColor headerTop("#1b1e22");   // header-top: top of bar gradients
inline const QColor sub("#1d2025");         // alternate rows, pressed buttons
inline const QColor field("#0f1114");       // sunken inputs
inline const QColor fieldEdge("#222428");   // engrave over field
inline const QColor divider("#08090b");     // dark line of the engraved groove
inline const QColor edgeLight("#272a2e");   // light line of the groove (engrave over panel)
inline const QColor seam("#1d2025");
// Raised controls are nearly flat: a 3-level gradient; the relief comes from
// the dark edge and the gloss line, not from the fill.
inline const QColor button("#232629");      // bottom of the fill
inline const QColor buttonHi("#26292d");    // top of the fill
inline const QColor buttonHover("#2d3035");
inline const QColor buttonHoverLo("#2a2d32");
inline const QColor buttonEdge("#36393d");  // engrave-2 over panel
inline const QColor buttonDisabled("#1a1c20");
inline const QColor hover("#1d1f23");       // white 3% over panel
inline const QColor selected("#25272b");    // white 5.5% over panel
inline const QColor active("#31353c");      // pressed segment, checked button
inline const QColor text("#e9e5dc");        // silk
inline const QColor textDim("#a8a49c");     // silk-2
inline const QColor textFaint("#6f6e6b");   // silk-3: short labels only
inline const QColor textDisabled("#4a4946");
inline const QColor icon("#c9c5bc");
inline const QColor iconDim("#8a8780");
inline const QColor onAccent("#111111");
inline const QColor danger("#c9705c");
inline const QColor ok("#7fa88c");
inline const QColor track("#2a2e34");
inline const QColor thumbTop("#f2eee4");
inline const QColor thumbBottom("#c3bdb0");
// The lit colour, set by the theme (PanelStyle constructor). It only marks what
// is active or live: checked boxes and radios, slider fill, the default button.
inline const QColor defaultAccent("#f8c9a2");
inline QColor accent = defaultAccent;
inline QColor accentHi("#f9cfad");
inline QColor accentPress("#d3ab8a");
inline QColor accentSoft("#36312f");        // accent 14% over panel: text selection, menu hover
// Relief: the paneldark rules in Palheta tones.
inline const QColor bevelEdge("#060708");   // dark edge of raised controls
inline const QColor bevelGloss(255, 255, 255, 0x17); // light line under the top edge of raised surfaces
inline const QColor bevelHighlight("#2c2f34");       // top light line of bars and the active tab
inline const QColor sunkenEdge("#000000");  // border of sunken fields

constexpr qreal radius = 3.0;        // fields, combos (Palheta radius-field is 5)
constexpr qreal controlRadius = 3.0; // buttons (Palheta radius-control is 7)
constexpr qreal tagRadius = 2.0;     // check boxes, tags
// Metrics, in device-independent pixels.
constexpr int fontPixels = 12;
constexpr int fieldHeight = 24;
constexpr int buttonHeight = 26;
constexpr int tabHeight = 28;
constexpr int statusHeight = 24;
constexpr int rowHeight = 24;
}

class PanelStyle : public QProxyStyle {
public:
    enum Theme { Default, Mint, Phosphor };
    PanelStyle();
    explicit PanelStyle(Theme theme);
    static void applyTheme(Theme theme);

    QPalette standardPalette() const override;
    void polish(QPalette &palette) override;
    void polish(QApplication *app) override;
    void polish(QWidget *widget) override;
    void unpolish(QWidget *widget) override;
    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size,
                           const QWidget *widget = nullptr) const override;
    bool eventFilter(QObject *object, QEvent *event) override;
    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override;
    int styleHint(StyleHint hint, const QStyleOption *option = nullptr, const QWidget *widget = nullptr,
                  QStyleHintReturn *data = nullptr) const override;
    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
                       const QWidget *widget = nullptr) const override;
    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
                     const QWidget *widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter,
                            const QWidget *widget = nullptr) const override;
    QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl sub,
                         const QWidget *widget = nullptr) const override;
    SubControl hitTestComplexControl(ComplexControl control, const QStyleOptionComplex *option, const QPoint &pos,
                                     const QWidget *widget = nullptr) const override;
    QIcon standardIcon(StandardPixmap icon, const QStyleOption *option = nullptr,
                       const QWidget *widget = nullptr) const override;

    // Shared glyphs, also used by panel widgets.
    static void drawChevron(QPainter *painter, const QRectF &rect, Qt::ArrowType direction, const QColor &color);
    static QIcon folderIcon(bool open);
    static QIcon menuIcon();
    // Shared surfaces, also used by panel widgets.
    static void drawSunkenField(QPainter *painter, const QRect &rect, bool enabled, bool focus);
    static void drawRaisedBar(QPainter *painter, const QRect &rect, bool topEdge, bool bottomEdge);
    // The one boundary between surfaces: an engraved groove, a dark line followed
    // by a light line, top-to-bottom or left-to-right.
    static void drawGroove(QPainter *painter, const QRect &rect, Qt::Orientation orientation);
    // Fonts. IBM Plex Sans is the text, IBM Plex Mono the readout (values, code,
    // status) and Barlow Condensed the engraving (tabs, legends, field labels),
    // always upper case with wide tracking. All three ship inside the library.
    static QFont uiFont(int weight = 400);
    static QFont monoFont(qreal pixels = 12, int weight = 400);
    static QFont engraveFont(qreal pixels = 11, int weight = 500, qreal trackingEm = 0.1);
    static QFont legendFont();      // section titles: 12 px, 600, 0.13em
    static QFont labelFont();       // field labels: 10.5 px, 500, 0.12em
    static void loadFonts();
};
} // namespace bqs_main
