#pragma once
// Dark panel style modelled on the ImageFlow editor tokens (Photoshop-like).
// It is a QProxyStyle over Fusion and needs no style sheet.
#include <QColor>
#include <QProxyStyle>

// Internal engine of bonates-qt-style (Paneldark). Applications use panel_style.h.
namespace bqs_alt {
namespace PanelTokens {
inline const QColor chrome("#1e1e1e");
inline const QColor pasteboard("#404040");
inline const QColor panel("#323232");
inline const QColor header("#292929");
inline const QColor sub("#2b2b2b");
inline const QColor field("#191919");
inline const QColor fieldEdge("#000000"); // --ps-edge-dark, the border of sunken fields
inline const QColor divider("#1a1a1a");
inline const QColor seam("#242424");
inline const QColor button("#333333");
inline const QColor buttonHi("#3b3b3b");
inline const QColor buttonHover("#454545");
inline const QColor buttonEdge("#232323");
inline const QColor buttonDisabled("#2e2e2e");
inline const QColor edgeLight("#3d3d3d");
inline const QColor hover("#383838");
inline const QColor active("#565656");
inline const QColor selected("#4a4a4a");
inline const QColor accent("#1473e6");
inline const QColor accentHi("#2a82f0");
inline const QColor accentPress("#0d64cc");
inline const QColor text("#d6d6d6");
inline const QColor textDim("#9a9a9a");
inline const QColor textFaint("#6f6f6f");
inline const QColor textDisabled("#5a5a5a");
inline const QColor icon("#c4c4c4");
inline const QColor iconDim("#8c8c8c");
constexpr qreal radius = 2.0;
// Metrics, in device-independent pixels.
constexpr int fontPixels = 11;
constexpr int fieldHeight = 20;
constexpr int buttonHeight = 24;
constexpr int tabHeight = 26;
constexpr int statusHeight = 22;
constexpr int rowHeight = 22;
}

class PanelStyle : public QProxyStyle {
public:
    // Typography of the Palheta design system, embedded in the library: IBM Plex
    // Sans for text, IBM Plex Mono for values and the status bar, Barlow Condensed
    // in capitals with wide tracking for panel tabs, section titles and labels.
    PanelStyle();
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
    // The one boundary between surfaces: a dark line followed by a light line,
    // top-to-bottom for horizontal grooves and left-to-right for vertical ones.
    static void drawGroove(QPainter *painter, const QRect &rect, Qt::Orientation orientation);
    // Fonts.
    static QFont uiFont(int weight = 400);
    static QFont monoFont(qreal pixels = 11, int weight = 400);
    static QFont engraveFont(qreal pixels = 11, int weight = 500, qreal trackingEm = 0.1);
    static QFont tabFont();      // panel tabs and headers
    static QFont sectionFont();  // PanelSection titles
    static QFont labelFont();    // dim field labels (PlaceholderText role)
    static QFont statusFont();
    static void loadFonts();
};
} // namespace bqs_alt
