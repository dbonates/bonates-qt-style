# Integração do Bonates Qt Style

`<repo>` é um clone local do repositório `bonates-qt-style` ou, sem o repositório, a pasta `assets/bonates-qt-style/` desta skill.

## CMake

```cmake
set(BONATES_QT_STYLE_DIR "${CMAKE_SOURCE_DIR}/../bonates-qt-style" CACHE PATH "pasta do bonates-qt-style")
add_subdirectory(${BONATES_QT_STYLE_DIR} bonates-qt-style)
target_link_libraries(MeuApp PRIVATE BonatesQtStyle::PanelStyle)
```

O plugin `bonatesqtstyle` sai em `<build>/plugins/styles/`.

## qmake

```qmake
include(../bonates-qt-style/bonates-qt-style.pri)
```

## main()

```cpp
#include "panel_style.h"
#include "panels.h"

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    BonatesQtStyle::apply(BonatesQtStyle::Variant::Default);   // Mint, Phosphor, Alt
    MainWindow window;  // cria os QDockWidget no construtor
    window.show();
    return app.exec();
}
```

Variante por ambiente, com padrão: `BonatesQtStyle::apply(BonatesQtStyle::variantFromEnvironment(BonatesQtStyle::Variant::Alt));` e `BONATES_STYLE=bonates-qt-style-mint`.

## Janela com painéis

```cpp
// No construtor, depois de criar todos os docks:
splitDockWidget(infoDock, layersDock, Qt::Vertical);
tabifyDockWidget(infoDock, propertiesDock);   // Info | Propriedades como abas
propertiesDock->raise();                      // aba inicial
installPanelHeaders(this);                    // cabeçalhos em aba + menu ☰
```

`installPanelHeaders` troca a barra de título de cada dock por `PanelTitleBar`, liga `AllowTabbedDocks | GroupedDragging`, põe as abas no topo e coloca o ☰ na barra de abas dos grupos. Num grupo de abas, o Qt mantém `isVisible()` verdadeiro para o painel de trás; para saber qual está à frente, use `visibleRegion().isEmpty()`.

## Seção de inspetor com grade de campos

```cpp
auto *section = new PanelSection("Transformação");
auto *body = new QVBoxLayout(section->body());
body->setContentsMargins(10, 4, 10, 8);
auto *grid = new QGridLayout; grid->setHorizontalSpacing(6); grid->setVerticalSpacing(6);
auto field = [&](int row, int col, const QString &shortName, const QString &tip, QAbstractSpinBox *spin) {
    auto *label = new QLabel(shortName);
    label->setForegroundRole(QPalette::PlaceholderText); label->setFixedWidth(14); label->setToolTip(tip);
    spin->setAlignment(Qt::AlignRight | Qt::AlignVCenter); spin->setToolTip(tip);
    grid->addWidget(label, row, col * 2); grid->addWidget(spin, row, col * 2 + 1);
};
field(0, 0, "L", "Largura", width); field(0, 1, "X", "X", x);
field(1, 0, "A", "Altura", height); field(1, 1, "Y", "Y", y);
grid->setColumnStretch(1, 1); grid->setColumnStretch(3, 1); grid->setColumnMinimumWidth(2, 14);
body->addLayout(grid);
```

Painel com seções: `QVBoxLayout` com margens `0, 4, 0, 4`, espaçamento 0 e `addStretch()` no fim.

## Barra de ferramentas

```cpp
auto *label = new QLabel("Captura");
label->setForegroundRole(QPalette::PlaceholderText);   // gravado em caixa alta
label->setContentsMargins(6, 0, 4, 0);
toolbar->addWidget(label);
toolbar->addSeparator();                                // vira sulco
```

## Delegate com linhas separadas

```cpp
void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
    QStyledItemDelegate::paint(p, option, index);
    const QRect r = option.rect;
    p->fillRect(QRect(r.left(), r.bottom() - 1, r.width(), 1), PanelTokens::divider);
    p->fillRect(QRect(r.left(), r.bottom(), r.width(), 1), PanelTokens::edgeLight);
}
```

## Tokens e funções

`PanelTokens` (preenchido por `apply`): `chrome`, `pasteboard`, `panel`, `header`, `sub`, `field`, `fieldEdge`, `divider`, `edgeLight`, `seam`, `button`, `buttonHi`, `buttonHover`, `buttonEdge`, `buttonDisabled`, `hover`, `selected`, `active`, `text`, `textDim`, `textFaint`, `textDisabled`, `icon`, `iconDim`, `accent`, `accentHi`, `accentPress`, `fieldHeight`, `buttonHeight`, `tabHeight`, `statusHeight`, `rowHeight`.

`BonatesQtStyle`: `apply`, `createStyle`, `activeVariant`, `key`, `displayName`, `variantFromKey`, `variantFromEnvironment`, `uiFont`, `monoFont`, `tabFont`, `sectionFont`, `labelFont`, `menuIcon`, `drawGroove`, `drawSunkenField`, `drawRaisedBar`.

## Plugin sem recompilar o app

Copie `libbonatesqtstyle.dylib` (ou `.so`/`.dll`) para `styles/` num diretório de plugins do app (no macOS, `MeuApp.app/Contents/PlugIns/styles/`) e rode `MeuApp -style bonates-qt-style` (ou `bonates-qt-style-mint`, `-phosphor`, `-alt`). Mesma versão de Qt do app. Cores, fontes e controles; cabeçalhos de painel e seções exigem a biblioteca.
