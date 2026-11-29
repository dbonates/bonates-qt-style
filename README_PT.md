<div align="center">

# Bonates Qt Style

Estilos para apps C++ com `Qt 6 Widgets` em uma biblioteca `QStyle` sem folha de estilo.

[English](README.md) · **Português**

![Qt](https://img.shields.io/badge/Qt-6.6%2B-41cd52?style=flat-square&logo=qt&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599c?style=flat-square&logo=cplusplus&logoColor=white)
![Widgets](https://img.shields.io/badge/Qt%20Widgets-QStyle-2b2e33?style=flat-square)

<img src="images/bonates-qt-style.png" alt="Janela de exemplo com a variante bonates-qt-style" width="920">

</div>

---

## Variantes

| Variante | Chave | Superfícies | Cor acesa |
| --- | --- | --- | --- |
| **default** | `bonates-qt-style` | quase pretos azulados `#16181c` | âmbar suave `#f8c9a2` |
| **Mint** | `bonates-qt-style-mint` | quase pretos azulados `#16181c` | verde-menta `#9be4d9` |
| **Phosphor** | `bonates-qt-style-phosphor` | quase pretos azulados `#16181c` | azul suave `#b2d9fb` |
| **Alt** | `bonates-qt-style-alt` | cinzas neutros `#323232` | azul `#1473e6` |

<table>
  <tr>
    <td width="50%"><img src="images/bonates-qt-style-mint.png" alt="Bonates Mint"><br><sub><b>Bonates Mint</b></sub></td>
    <td width="50%"><img src="images/bonates-qt-style-phosphor.png" alt="Bonates Phosphor"><br><sub><b>Bonates Phosphor</b></sub></td>
  </tr>
  <tr>
    <td colspan="2"><img src="images/bonates-qt-style-alt.png" alt="Bonates Alt"><br><sub><b>Bonates Alt</b>: cinzas de editor de imagem, mais compacto.</sub></td>
  </tr>
</table>

Detalhe do inspetor em tamanho real (2×), nas quatro variantes:

<table>
  <tr>
    <td><img src="images/bonates-qt-style-detalhe.png" alt="Inspetor Bonates"></td>
    <td><img src="images/bonates-qt-style-mint-detalhe.png" alt="Inspetor Bonates Mint"></td>
    <td><img src="images/bonates-qt-style-phosphor-detalhe.png" alt="Inspetor Bonates Phosphor"></td>
    <td><img src="images/bonates-qt-style-alt-detalhe.png" alt="Inspetor Bonates Alt"></td>
  </tr>
</table>


## Começar

Requisitos: Qt 6.6 ou mais novo com Qt Widgets, compilador C++17 e CMake 3.21 (ou qmake). Testado no macOS 26 com Qt 6.12 do Homebrew.

**1. Ligue a biblioteca.** Com CMake, deixe este repositório ao lado do seu app:

```cmake
set(BONATES_QT_STYLE_DIR "${CMAKE_SOURCE_DIR}/../bonates-qt-style" CACHE PATH "pasta do bonates-qt-style")
add_subdirectory(${BONATES_QT_STYLE_DIR} bonates-qt-style)
target_link_libraries(MeuApp PRIVATE BonatesQtStyle::PanelStyle)
```

Com qmake: `include(../bonates-qt-style/bonates-qt-style.pri)`.

**2. Aplique a variante** no `main()`, depois do `QApplication` e antes de criar janelas:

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

**3. Ligue os painéis** no construtor da janela, depois de criar os `QDockWidget`:

```cpp
splitDockWidget(infoDock, layersDock, Qt::Vertical);
tabifyDockWidget(infoDock, propertiesDock);   // Info | Propriedades como abas
propertiesDock->raise();
installPanelHeaders(this);                    // cabeçalho em aba com menu ☰
```

Os painéis continuam empilháveis em abas, empilháveis na vertical e destacáveis. O menu ☰ tem Desacoplar/Acoplar e Fechar, e o duplo clique no cabeçalho também desacopla.

## Usar cada variante

Há três formas de escolher a variante, e elas valem para as quatro.

- **No código:** `BonatesQtStyle::apply(BonatesQtStyle::Variant::<Variante>)`.
- **Pelo ambiente**, sem recompilar, quando o app usa `variantFromEnvironment`: `BONATES_STYLE=<chave>`.
- **Pelo plugin**, sem recompilar o app, só com cores, fontes e controles: `MeuApp -style <chave>`.

| Variante | No código | Ambiente / plugin |
| --- | --- | --- |
| default | `Variant::Default` | `bonates-qt-style` |
| Mint | `Variant::Mint` | `bonates-qt-style-mint` |
| Phosphor | `Variant::Phosphor` | `bonates-qt-style-phosphor` |
| Alt | `Variant::Alt` | `bonates-qt-style-alt` |

Para deixar a variante configurável por ambiente, com um padrão:

```cpp
BonatesQtStyle::apply(BonatesQtStyle::variantFromEnvironment(BonatesQtStyle::Variant::Alt));
```

```sh
BONATES_STYLE=bonates-qt-style-mint ./MeuApp
```

**Plugin.** O build gera `build/plugins/styles/libbonatesqtstyle.dylib`, com as quatro chaves. Copie-o para `styles/` num diretório de plugins do app (no macOS, `MeuApp.app/Contents/PlugIns/styles/`) e rode `MeuApp -style bonates-qt-style`. Ele precisa ter a mesma versão do Qt do app. O plugin não traz os cabeçalhos de painel nem as seções, que são widgets; para eles o app precisa linkar a biblioteca.

## Inspetores e rótulos

```cpp
auto *section = new PanelSection("Transformação");       // título gravado, recolhível
auto *grid = new QGridLayout(section->body());
grid->setContentsMargins(10, 4, 10, 8);
auto *label = new QLabel("L");
label->setForegroundRole(QPalette::PlaceholderText);      // vira rótulo gravado
grid->addWidget(label, 0, 0);
grid->addWidget(widthSpin, 0, 1);                         // valores em Plex Mono
```

Um painel com seções usa `QVBoxLayout` com margens `0, 4, 0, 4`, espaçamento 0 e `addStretch()` no fim. Na barra de ferramentas, rótulos de opção com o mesmo `PlaceholderText` ficam gravados, e `addSeparator()` vira sulco. Para o botão principal de um grupo, use `setDefault(true)`: ele ganha a cor acesa.

## Desenho próprio

`PanelTokens` traz as cores e medidas da variante ativa, preenchidas por `apply()`:

```cpp
void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
    QStyledItemDelegate::paint(p, option, index);
    const QRect r = option.rect;                           // sulco sob cada linha
    p->fillRect(QRect(r.left(), r.bottom() - 1, r.width(), 1), PanelTokens::divider);
    p->fillRect(QRect(r.left(), r.bottom(), r.width(), 1), PanelTokens::edgeLight);
}
```

| Grupo | Tokens |
| --- | --- |
| Superfícies | `chrome`, `pasteboard` (área de trabalho), `panel`, `header`, `sub`, `field` |
| Fronteiras | `divider` e `edgeLight` (os dois fios do sulco), `fieldEdge`, `seam` |
| Controles | `button`, `buttonHi`, `buttonHover`, `buttonEdge`, `buttonDisabled`, `hover`, `selected`, `active` |
| Texto | `text`, `textDim`, `textFaint`, `textDisabled`, `icon`, `iconDim` |
| Cor acesa | `accent`, `accentHi`, `accentPress` |
| Medidas | `fieldHeight`, `buttonHeight`, `tabHeight`, `statusHeight`, `rowHeight` |

Para fontes e superfícies, use as funções de `BonatesQtStyle`:
- fontes: `uiFont()`, `monoFont()`, `tabFont()`, `sectionFont()`, `labelFont()`;
- desenho: `drawGroove()`, `drawSunkenField()`, `drawRaisedBar()`, `menuIcon()`.

Desenhe fronteiras com `fillRect` de 1 px, nunca com `drawLine`, para a espessura ser exata em telas 2×. Pinte faces com cor sólida, sem gradiente.

## Skill para agentes

`skill/bonates-qt-style/` ensina Claude Code e Codex a aplicar o estilo em outros apps Qt Widgets: escolher a variante, integrar, montar painéis e inspetores, seguir as regras de desenho e verificar por captura. Para instalar ou atualizar nos dois:

```sh
skill/bonates-qt-style/install.sh
```

O instalador copia a skill e uma cópia das fontes do estilo para `~/.claude/skills/bonates-qt-style` e `~/.codex/skills/bonates-qt-style`. Rode de novo depois de mudar o estilo.

## Estrutura

Tudo fica num pacote só, porque as quatro variantes compartilham fontes, painéis e API.

| Caminho | O que é |
| --- | --- |
| `src/panel_style.h` | API pública: `BonatesQtStyle::apply`, variantes, fontes, `PanelTokens` |
| `src/panels.h` | `installPanelHeaders` e `PanelSection` |
| `src/engines/` | os dois motores de desenho: `main_style` (Bonates, Mint, Phosphor) e `alt_style` (Alt), internos |
| `fonts/` | IBM Plex Sans, IBM Plex Mono, Barlow Condensed (SIL OFL) |
| `plugin/` | plugin de estilo Qt com as quatro chaves |
| `bonates-qt-style.pri` | inclusão para qmake |
| `skill/` | skill para agentes |

## Limites

- A variante é global ao processo: todas as janelas usam a mesma, e trocar no meio da execução exige recriar as janelas.
- O arraste e o encaixe dos painéis são os do sistema de docks do Qt.
- Não afeta telas em Qt Quick/QML.
