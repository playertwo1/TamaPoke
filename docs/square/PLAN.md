# Interface quadrada 480x480 (Waveshare ESP32-S3-Touch-AMOLED-2.16)

Branch `square`, a partir de `battle`. O porte de hardware já está feito (commit c1c548f):
painel 480x480, toque com eixos trocados, `CX`/`CY` vêm de `LCD_WIDTH`/`LCD_HEIGHT`.
Este plano cobre o resto: redesenhar a interface, que foi feita para o círculo 466x466
da AMOLED-1.75, para usar o quadrado inteiro.

## Objetivo

Toda tela do jogo ocupa os 480x480: fundo até os cantos, conteúdo distribuído pelo quadrado
(sem encolher para caber num círculo) e centrado em 240. Só a placa 2.16 é suportada; não há
modo redondo nem `#if` para o 1.75.

## Limites

- Só desenho e áreas de toque. Lógica de jogo, salvamento, rede, rádio (link), batalha e
  textos traduzidos (`i18n.cpp`) não mudam. Exceção: tirar um limite de largura de texto que
  existia só por causa do círculo.
- Área tocável e área desenhada continuam sendo as mesmas constantes: se um botão muda de
  lugar, o teste de toque dele muda junto (mesmo `#define` ou mesma conta).
- Alvos de toque com pelo menos 48x48 px.
- Sem bibliotecas novas, sem alocar memória nova por quadro.
- Comentários em espanhol, como o resto do código.

## Contrato comum (`layout.h`, criado na etapa 1)

`layout.h` é incluído em `TamaPoke.ino` logo depois de `pin_config.h`, antes de qualquer
código; `CX`/`CY` saem de `TamaPoke.ino` e passam para lá. Como `gfx` só existe depois,
`uiBg` é macro.

| Nome | Valor | Uso |
|---|---|---|
| `SCR_W`, `SCR_H` | `LCD_WIDTH`, `LCD_HEIGHT` (480) | tamanho total; substitui todo `466` que era a tela inteira |
| `CX`, `CY` | `SCR_W / 2`, `SCR_H / 2` (240) | centro; substitui todo `233` que era o centro |
| `UI_M` | 16 | margem das bordas para texto e botões |
| `UI_TEXT_W` | `SCR_W - 2 * UI_M` (448) | largura máxima de texto de uma linha que atravessa a tela |
| `uiBg(c)` | `gfx->fillScreen(c)` | fundo de tela de menu; substitui `fillScreen(BLACK)` + `fillCircle(CX, CY, 231, c)` |
| `ASK_*` | retângulos da caixa SIM/NÃO e dos botões dela | desenho (`drawAskBox`, diálogos de `render.ino`) e toque (`askTap`, `touch.ino`) |
| `CHOICE_*` | retângulos dos dois botões do diálogo de decisão (evolução/despedida) | desenho em `render.ino` e toque em `touch.ino` |
| `FEED_CELL` | 66 | largura de cada casa do seletor de comida (desenho e toque) |

Todas em pixels, inteiras. Nenhum outro arquivo define tamanho de tela, e nenhum grupo da
etapa 2 muda `layout.h`: os diálogos compartilhados ficam prontos na etapa 1.

## Etapas

### 1. Base comum (coordenador, não delegada)

- Criar `layout.h` como acima.
- Trocar: `fillCircle(CX, CY, 231, …)` → `uiBg(…)`; `466` de largura/altura de
  tela → `SCR_W`/`SCR_H`; `233` de centro → `CX`.
- Limites de texto: só os que o comentário diz que vêm do círculo ("arriba el circulo es
  estrecho", "mas abajo el circulo se estrecha", `COVER_H` etc.) viram `UI_TEXT_W` ou somem.
  Larguras de coluna e de caixa (por exemplo `gyms.ino` `<= 108`, `<= 114`) ficam como estão.
- Diálogos compartilhados (SIM/NÃO, decisão, comida): passar a usar `ASK_*`, `CHOICE_*`,
  `FEED_CELL` no desenho e no toque, já centrados em `CX`.
- Corrigir o que dependia de 233 fora disso: `beh.x`/`targetX` iniciais, `gPmdTopX`,
  limites de caminhada do bicho (`80..386` → simétricos em `CX`), `garlandY`.
- O gesto de círculo em `touch.ino` é em volta do bicho, não da tela: não muda.

Pronto quando: compila sem aviso novo, testes do host passam, e na placa toda tela tem
fundo até os cantos (captura `SHOT` da tela principal, do hub e de um menu).

### 2. Redesenho por grupo (delegado ao Codex, um worktree por grupo, a partir de `square` já com a etapa 1)

Cada grupo só toca os arquivos dele. Elementos que hoje se encolhem ou se curvam por causa do
círculo passam a usar a faixa `UI_X0..UI_X1` / `UI_Y0..UI_Y1`: linhas de lista com largura
total, grades com mais colunas onde couber, botões numa linha reta, títulos sem reduzir fonte.

- **A — tela principal**: `TamaPoke.ino` (só `buttons[]`, `BTN_*`, `STARS`, `FEED_X`/`FEED_Y`,
  `STATUS_Y`, `gPts*`), `render.ino`, `pet_anim.ino`, `scene.ino`, e em `touch.ino` só os
  testes de toque da tela principal que não usam constantes de `layout.h` (pontos, botões).
  Alvos: os quatro botões de ícone saem do arco para uma linha reta, centros em
  x = 72, 184, 296, 408 e y = 428, botão de 64x64 (`BTN_HALF` 32, `BTN_HIT` 40); a fila de
  status em `STATUS_Y` 22 se espalha de `UI_M` a `SCR_W - UI_M` (racha e temperatura à
  esquerda, bateria e pontos à direita); cenários, clima e estrelas cobrem os 480x480.
- **B — menus**: `farm_ui.ino` (menos `drawAskBox`/`askTap`, já feitos na etapa 1),
  `screens.ino`, `shop.ino`, `pokedex.ino`, `wifi_ui.ino`, `link_ui.ino`, `mail_ui.ino`.
  Listas: linhas de `UI_M` a `SCR_W - UI_M`, e mais linhas por página se a altura deixar
  (sem mudar a ordem nem o que cada linha faz).
- **C — atividades**: `gyms.ino`, `gyms_battle.ino`, `sports.ino`, `fun.ino`, `friend_play.ino`.
  Grades e cartões ocupam a largura útil; cenários dos esportes e do ócio cobrem o quadrado.

Restos do círculo que a etapa 1 deixou para os grupos (são layout, não troca de número):

- A: `TamaPoke.ino` botões no arco (comentário "arco inferior"); `render.ino` `drawStatusRow`
  ("la pantalla redonda es estrecha") e `drawHeader` (`textW(name, 3) <= 290`);
  `scene.ino` `garlandY` (arco de 205 px de meia largura).
- B: `farm_ui.ino` `HUB_ROW_X`/`HUB_ROW_W` ("de x=54 a 412") e `ALBUM_BTN_Y`;
  `pokedex.ino` `COVER_H`; `screens.ino` estatísticas ("para que quepan en el circulo") e
  grade da ficha (`CX - 201`, "el circulo ya deja 402 px"); `shop.ino` `SHOP_H`;
  `mail_ui.ino` caixa do mensageiro (`416`).
- C: `sports.ino` placar de cima ("la pantalla redonda corta los lados").

Proibidos para os três: `layout.h`, `pin_config.h`, todo `*.h`, `i18n.*`, `text.ino`,
`console.ino`, o gesto de círculo de `touch.ino`, `test/`, `tools/`, `.claude/`, e os
arquivos dos outros grupos. Se o grupo achar que precisa mudar algo proibido, para e diz o
quê e por quê no relatório.

Cada grupo começa do commit de `square` que já tem a etapa 1. O coordenador compila o
firmware (arduino-cli, FQBN em `.github/workflows`) e grava na placa; o grupo roda os testes
do host (`cd test && make`) e confere com `grep` restrito aos arquivos dele (nunca em
`.claude/worktrees/`, que tem cópias velhas).

Pronto quando (por grupo): testes do host passam; nenhum `466`, `233` ou `231` de tela nem
limite de largura justificado pelo círculo sobra nos arquivos do grupo (números que não são
tela, como tabelas de dados, ficam); o relatório lista cada tela mudada e o comando de
console (`console.ino`) que a abre.

### 3. Integração e conferência na placa (coordenador)

- Juntar A, B e C em `square`; compilar; gravar na placa (COM7).
- Capturar com `SHOT` cada tela listada pelos grupos e olhar: nada cortado, nada fora da
  borda, toque cai no botão desenhado (`TAP x y` no centro de cada botão novo).
- Atualizar README/docs onde citam a tela redonda.

### 4. Fase 4 da batalha (replay) já no formato quadrado

Segue `docs/battle/ROADMAP.md`, usando `layout.h` desde o início.

## Decisões difíceis de reverter

- Abandonar o suporte ao 1.75 redondo (decisão do usuário). Volta exige reverter a branch.
- O contrato `layout.h` é usado por todos os grupos: mudar um nome depois da etapa 1 obriga
  a mexer nos três.

## Riscos que os testes não pegam

- Os testes do host não desenham: posição, corte e toque só se veem na placa.
- O trilho BLDO1 não é mais forçado no boot; se a tela ficar preta depois de bateria
  zerada, é isso.
