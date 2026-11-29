---
name: bonates-qt-style
description: Aplica o Bonates Qt Style a aplicações C++ com Qt 6 Widgets. São quatro variantes de tema escuro de editor (bonates-qt-style, bonates-qt-style-mint, bonates-qt-style-phosphor, bonates-qt-style-alt) com painéis encaixáveis em abas, cabeçalhos com menu ☰, seções recolhíveis, controles planos de cor sólida com relevo de pixel, sulcos de dois fios e tipografia IBM Plex Sans/Mono e Barlow Condensed em caixa alta. Use quando o usuário pedir para aplicar o "bonates-qt-style" (ou uma das variantes mint, phosphor, alt), o visual do room-viewer a um app Qt Widgets, ou para revisar a aderência de um app a esse estilo. Não serve para Qt Quick/QML.
metadata:
  version: "1.1.0"
---

# Bonates Qt Style

Biblioteca `QStyle` para Qt 6 Widgets com quatro variantes. A tipografia é a mesma em todas (IBM Plex Sans, IBM Plex Mono e Barlow Condensed em caixa alta, embutidas):

| Variante | Chave | `BonatesQtStyle::Variant` | Superfícies / cor acesa |
| --- | --- | --- | --- |
| Bonates | `bonates-qt-style` | `Default` | quase pretos `#16181c` / âmbar suave `#f8c9a2` |
| Bonates Mint | `bonates-qt-style-mint` | `Mint` | quase pretos / verde-menta `#9be4d9` |
| Bonates Phosphor | `bonates-qt-style-phosphor` | `Phosphor` | quase pretos / azul suave `#b2d9fb` |
| Bonates Alt | `bonates-qt-style-alt` | `Alt` | cinzas `#323232` / azul `#1473e6`, mais compacto |

Se o usuário não disser qual quer, pergunte. Não invente outras variantes nem misture partes de uma com outra.

## Onde está o código

- Repositório: um clone local de `bonates-qt-style` (fonte de verdade; README com imagens de cada variante).
- Cópia instalada com esta skill: `assets/bonates-qt-style/` (src, fonts, plugin, CMakeLists.txt, bonates-qt-style.pri). Use-a só quando o repositório não existir na máquina. Se existir, referencie o repositório em vez de copiar código para dentro do app.

## Quando a skill se aplica

Apps C++ com Qt 6.6+ e Qt Widgets (`QApplication`, `QMainWindow`, `QWidget`), em CMake ou qmake. Antes de mexer, confirme:

1. Qt 6 (`find_package(Qt6 ...)` ou qmake com Qt 6). Qt 5 não é suportado.
2. A interface é Widgets. Telas QML/Qt Quick não são afetadas; diga isso em vez de tentar.
3. PySide6/PyQt6: só o plugin (`-style <chave>`), compilado com a mesma versão de Qt da biblioteca Python. Sem painéis nem seções. Avise antes de prometer o visual completo.

## Fluxo de aplicação

Leia `references/integration.md` para os trechos de código. Em resumo:

1. **Inventário do app.** Procure `setStyleSheet`, `setPalette`, `setStyle`, cores fixas (`QColor(`, `#rrggbb`), `setFont` e tamanhos de fonte, `setFrameShape`, delegates com `paint()` próprio e ícones desenhados à mão. Folhas de estilo têm precedência sobre o `QStyle`; anote cada uma.
2. **Ligar a biblioteca.** CMake: `add_subdirectory(<repo> bonates-qt-style)` e `target_link_libraries(App PRIVATE BonatesQtStyle::PanelStyle)`. qmake: `include(<repo>/bonates-qt-style.pri)`. Testes que montam janelas do app também linkam.
3. **Aplicar no `main()`**, depois do `QApplication` e antes de criar janelas: `BonatesQtStyle::apply(BonatesQtStyle::Variant::Default);`. Para permitir troca por ambiente: `BonatesQtStyle::apply(BonatesQtStyle::variantFromEnvironment(<padrão>))` e `BONATES_STYLE=<chave>`. O estilo aplica a fonte; não force outra.
4. **Painéis.** Em cada `QMainWindow` com `QDockWidget`, chame `installPanelHeaders(this)` depois de criar e posicionar os docks. Agrupe painéis relacionados com `tabifyDockWidget` e escolha a aba inicial com `raise()`.
5. **Inspetores.** Agrupe campos em `PanelSection("Título")` (conteúdo em `section->body()`). Rótulos curtos de campo e de opção da barra de ferramentas com `setForegroundRole(QPalette::PlaceholderText)` viram gravação em caixa alta; textos longos ficam como dica. O botão principal de um grupo leva `setDefault(true)`.
6. **Remover o que conflita.** Apague folhas de estilo e paletas que só redesenham o que o estilo já faz. Troque cores fixas da interface por `PanelTokens` (`panel`, `header`, `field`, `divider`, `edgeLight`, `text`, `textDim`, `textFaint`, `accent`, `pasteboard`...). Mantenha cores de conteúdo (marcações sobre imagem, dados).
7. **Desenho próprio** usa `PanelTokens` e `BonatesQtStyle::drawGroove`, `drawSunkenField`, `drawRaisedBar`, `uiFont`, `monoFont`, `labelFont`, `sectionFont`, `tabFont`.
8. **Verificar** (seção Verificação).

## Regras visuais que não podem ser quebradas

- **Uma única fronteira:** toda separação entre superfícies é um sulco de dois fios, 1 px `PanelTokens::divider` seguido de 1 px `PanelTokens::edgeLight`, de cima para baixo ou da esquerda para a direita. Desenhe com `fillRect` de 1 px lógico, nunca com `drawLine`. Nada de faixas escuras grossas, bordas soltas ou linhas que param antes do cruzamento.
- **Planos com relevo de pixel:** elevado = borda escura e um fio de brilho no topo; rebaixado = borda preta e sombra interna (nas variantes Bonates, Mint e Phosphor, também um chanfro claro embaixo). Faces e superfícies sempre de cor sólida, sem gradiente; sem sombras borradas, sem cantos grandes (3 px em botões e campos, 2 px em caixas).
- **Cor acesa só no que está ligado:** caixas marcadas, sliders, botão padrão, knobs. Não use `accent` em fundo de seção, borda decorativa ou título.
- **Tipografia:** Plex Sans no texto, Plex Mono em valores e leituras, Barlow Condensed em caixa alta nas abas, títulos de seção e rótulos.
- **Áreas roláveis sem moldura.** Um canvas navegado por gesto fica sem barras de rolagem (`ScrollBarAlwaysOff`).

## Verificação

1. Compile o app e rode a suíte existente; relate o resultado real de cada teste.
2. Capture só a janela do app: no macOS, inicie o binário você mesmo, pegue o ID da janela pelo PID (CGWindowListCopyWindowInfo) e use `screencapture -o -l<ID>`; ou renderize com `QWidget::render` num `QPixmap` de device pixel ratio 2.
3. Meça as fronteiras amostrando colunas e linhas de pixels: todas devem mostrar a mesma sequência escuro/claro.
4. Compare com `images/<chave>.png` e `images/<chave>-detalhe.png` do repositório.
5. Encerre apenas o processo que você iniciou, pelo PID. Nunca use `pkill` pelo nome do app: o usuário pode ter uma instância aberta.

## Limites conhecidos

- Só tema escuro. A variante é global ao processo.
- Arraste e encaixe dos painéis são os do Qt.
- Validado no macOS 26 com Qt 6.12. Em Windows e Linux, compile e capture antes de afirmar que funciona.
