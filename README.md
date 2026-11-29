<div align="center">

# Bonates Qt Style

Styles for C++ `Qt 6 Widgets` apps, in a `QStyle` library with no style sheet.

**English** · [Português](README_PT.md)

![Qt](https://img.shields.io/badge/Qt-6.6%2B-41cd52?style=flat-square&logo=qt&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599c?style=flat-square&logo=cplusplus&logoColor=white)
![Widgets](https://img.shields.io/badge/Qt%20Widgets-QStyle-2b2e33?style=flat-square)

<img src="images/bonates-qt-style.png" alt="Sample window with the bonates-qt-style variant" width="920">

</div>

---

## Variants

| Variant | Key | Surfaces | Accent color |
| --- | --- | --- | --- |
| **default** | `bonates-qt-style` | bluish near-blacks `#16181c` | soft amber `#f8c9a2` |
| **Mint** | `bonates-qt-style-mint` | bluish near-blacks `#16181c` | mint green `#9be4d9` |
| **Phosphor** | `bonates-qt-style-phosphor` | bluish near-blacks `#16181c` | soft blue `#b2d9fb` |
| **Alt** | `bonates-qt-style-alt` | neutral grays `#323232` | blue `#1473e6` |

<table>
  <tr>
    <td width="50%"><img src="images/bonates-qt-style-mint.png" alt="Bonates Mint"><br><sub><b>Bonates Mint</b></sub></td>
    <td width="50%"><img src="images/bonates-qt-style-phosphor.png" alt="Bonates Phosphor"><br><sub><b>Bonates Phosphor</b></sub></td>
  </tr>
  <tr>
    <td colspan="2"><img src="images/bonates-qt-style-alt.png" alt="Bonates Alt"><br><sub><b>Bonates Alt</b>: image-editor grays, more compact.</sub></td>
  </tr>
</table>

Inspector detail at actual size (2×), in all four variants:

<table>
  <tr>
    <td><img src="images/bonates-qt-style-detalhe.png" alt="Bonates inspector"></td>
    <td><img src="images/bonates-qt-style-mint-detalhe.png" alt="Bonates Mint inspector"></td>
    <td><img src="images/bonates-qt-style-phosphor-detalhe.png" alt="Bonates Phosphor inspector"></td>
    <td><img src="images/bonates-qt-style-alt-detalhe.png" alt="Bonates Alt inspector"></td>
  </tr>
</table>


## Getting started

Requirements: Qt 6.6 or newer with Qt Widgets, a C++17 compiler and CMake 3.21 (or qmake). Tested on macOS 26 with Qt 6.12 from Homebrew.

**1. Link the library.** With CMake, keep this repository next to your app:

```cmake
set(BONATES_QT_STYLE_DIR "${CMAKE_SOURCE_DIR}/../bonates-qt-style" CACHE PATH "bonates-qt-style directory")
add_subdirectory(${BONATES_QT_STYLE_DIR} bonates-qt-style)
target_link_libraries(MyApp PRIVATE BonatesQtStyle::PanelStyle)
```

With qmake: `include(../bonates-qt-style/bonates-qt-style.pri)`.

**2. Apply the variant** in `main()`, after `QApplication` and before creating any windows:

```cpp
#include "panel_style.h"
#include "panels.h"

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    BonatesQtStyle::apply(BonatesQtStyle::Variant::Default);
    MainWindow window;
    window.show();
    return app.exec();
}
```

**3. Hook up the panels** in the window constructor, after creating the `QDockWidget`s:

```cpp
splitDockWidget(infoDock, layersDock, Qt::Vertical);
tabifyDockWidget(infoDock, propertiesDock);   // Info | Properties as tabs
propertiesDock->raise();
installPanelHeaders(this);                    // tab-style header with ☰ menu
```

Panels can still be stacked as tabs, stacked vertically and floated. The ☰ menu has Float/Dock and Close, and double-clicking the header also floats the panel.

## Using each variant

There are three ways to pick the variant, and they work for all four.

- **In code:** `BonatesQtStyle::apply(BonatesQtStyle::Variant::<Variant>)`.
- **Through the environment**, without recompiling, when the app uses `variantFromEnvironment`: `BONATES_STYLE=<key>`.
- **Through the plugin**, without recompiling the app, with colors, fonts and controls only: `MyApp -style <key>`.

| Variant | In code | Environment / plugin |
| --- | --- | --- |
| default | `Variant::Default` | `bonates-qt-style` |
| Mint | `Variant::Mint` | `bonates-qt-style-mint` |
| Phosphor | `Variant::Phosphor` | `bonates-qt-style-phosphor` |
| Alt | `Variant::Alt` | `bonates-qt-style-alt` |

To make the variant configurable through the environment, with a default:

```cpp
BonatesQtStyle::apply(BonatesQtStyle::variantFromEnvironment(BonatesQtStyle::Variant::Alt));
```

```sh
BONATES_STYLE=bonates-qt-style-mint ./MyApp
```

**Plugin.** The build produces `build/plugins/styles/libbonatesqtstyle.dylib`, with all four keys. Copy it to `styles/` in one of the app's plugin directories (on macOS, `MyApp.app/Contents/PlugIns/styles/`) and run `MyApp -style bonates-qt-style`. It must be built against the same Qt version as the app. The plugin does not include the panel headers or the sections, which are widgets; for those the app has to link the library.

## Inspectors and labels

```cpp
auto *section = new PanelSection("Transform");            // engraved, collapsible title
auto *grid = new QGridLayout(section->body());
grid->setContentsMargins(10, 4, 10, 8);
auto *label = new QLabel("W");
label->setForegroundRole(QPalette::PlaceholderText);      // becomes an engraved label
grid->addWidget(label, 0, 0);
grid->addWidget(widthSpin, 0, 1);                         // values in Plex Mono
```

A panel with sections uses a `QVBoxLayout` with margins `0, 4, 0, 4`, spacing 0 and `addStretch()` at the end. In the toolbar, option labels with the same `PlaceholderText` role are engraved, and `addSeparator()` becomes a groove. For the primary button in a group, use `setDefault(true)`: it gets the accent color.

## Custom painting

`PanelTokens` holds the colors and metrics of the active variant, filled in by `apply()`:

```cpp
void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
    QStyledItemDelegate::paint(p, option, index);
    const QRect r = option.rect;                           // groove under each row
    p->fillRect(QRect(r.left(), r.bottom() - 1, r.width(), 1), PanelTokens::divider);
    p->fillRect(QRect(r.left(), r.bottom(), r.width(), 1), PanelTokens::edgeLight);
}
```

| Group | Tokens |
| --- | --- |
| Surfaces | `chrome`, `pasteboard` (work area), `panel`, `header`, `sub`, `field` |
| Borders | `divider` and `edgeLight` (the groove's two lines), `fieldEdge`, `seam` |
| Controls | `button`, `buttonHi`, `buttonHover`, `buttonEdge`, `buttonDisabled`, `hover`, `selected`, `active` |
| Text | `text`, `textDim`, `textFaint`, `textDisabled`, `icon`, `iconDim` |
| Accent | `accent`, `accentHi`, `accentPress` |
| Metrics | `fieldHeight`, `buttonHeight`, `tabHeight`, `statusHeight`, `rowHeight` |

For fonts and surfaces, use the `BonatesQtStyle` functions:
- fonts: `uiFont()`, `monoFont()`, `tabFont()`, `sectionFont()`, `labelFont()`;
- painting: `drawGroove()`, `drawSunkenField()`, `drawRaisedBar()`, `menuIcon()`.

Draw borders with 1 px `fillRect` calls, never `drawLine`, so the thickness is exact on 2× screens. Paint faces with solid colors, no gradients.

## Agent skill

`skill/bonates-qt-style/` teaches Claude Code and Codex to apply the style to other Qt Widgets apps: pick the variant, integrate it, build panels and inspectors, follow the painting rules and verify with screenshots. To install or update it for both:

```sh
skill/bonates-qt-style/install.sh
```

The installer copies the skill, plus a copy of the style sources, to `~/.claude/skills/bonates-qt-style` and `~/.codex/skills/bonates-qt-style`. Run it again after changing the style.

## Layout

Everything lives in a single package, because the four variants share fonts, panels and API.

| Path | What it is |
| --- | --- |
| `src/panel_style.h` | Public API: `BonatesQtStyle::apply`, variants, fonts, `PanelTokens` |
| `src/panels.h` | `installPanelHeaders` and `PanelSection` |
| `src/engines/` | The two internal painting engines: `main_style` (Bonates, Mint, Phosphor) and `alt_style` (Alt) |
| `fonts/` | IBM Plex Sans, IBM Plex Mono, Barlow Condensed (SIL OFL) |
| `plugin/` | Qt style plugin with all four keys |
| `bonates-qt-style.pri` | qmake include |
| `skill/` | Agent skill |

## Limitations

- The variant is process-wide: every window uses the same one, and switching at runtime requires recreating the windows.
- Panel dragging and docking come from Qt's dock system.
- Qt Quick/QML screens are not affected.
