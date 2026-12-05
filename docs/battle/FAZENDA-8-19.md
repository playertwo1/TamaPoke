# Fatia 8.19: fazenda viva

A tela da fazenda deixou de ser uma grade de miniaturas e virou uma cena: cenário de fundo e os Pokémon da fazenda andando pelo gramado. O save, a lógica de fazenda/criação, as lutas e o equilíbrio não mudaram.

## O que o jogador vê

- Cenário (provisório, desenhado no código): céu, sol/lua, colinas, cerca, árvore, arbusto, gramado em faixas, caminho de terra e florezinhas. Muda com a fase do dia (dia, tarde, noite; a consola `PHASE n` força).
- Os Pokémon da página andam pelo gramado, com sombra, de frente, virando para o lado em que vão (a miniatura inverte ao ir para a direita), dando um pequeno pulo a cada passo. Param de 0,7 a 4 s e voltam a andar.
- Tocar num Pokémon abre a ficha dele (a mesma de antes: Cuidar, ITEM, favorito, trocar). Tocar no cabeçalho sai; ÁLBUM e CRIAR continuam embaixo, e o gramado nunca passa de y = 398 (botões em y >= 416).
- Páginas: 10 Pokémon por página; deslizar à esquerda avança, à direita volta ou sai (regra de antes). `n/total` fica à esquerda do botão ÁLBUM.
- Marcas: coração (favorito) e `*` (shiny) em cima do bicho; o ponto rosa da 7.15 (pai de uma criação ativa) à esquerda dos pés.
- O seletor de pais da criação (CRIAR) manteve a grade 3x3 de antes (9 por página).

## Código

| Arquivo | O que é |
|---|---|
| `farm_scene.h` | Lógica pura (sem tela, sem Arduino, sem heap): páginas, movimento, separação, ordem de desenho, bounce e hit-test. |
| `farm_ui.ino` | `farmPhase`, `farmDrawBackground`, `drawThumbFeet`, `farmDrawScene`, `renderFarm`, `farmTap`, `farmTapMover` (consola). |
| `console.ino` | `FARMFILL n` (deixa exatamente n na fazenda) e `FARMTAP i` (toca o bicho i), só para provas. |
| `test/test_farm_scene.cpp` | 11 testes da lógica pura. |
| `sim/scripts/fazenda-8-19*.txt` | Capturas EN/PT em `docs/battle/img/fazenda-8-19/`. |

### Movimento (farm_scene.h)

- Cada bicho (`FsMover`) tem posição dos pés em 1/16 px, destino, tempo parado, `dir` (-1/+1), velocidade e um xorshift32 próprio que só avança quando decide algo. Mesma semente e mesmos dt dão sempre o mesmo passeio (testado).
- Ao entrar na fazenda ou mudar de página, `fsInit` espalha os bichos em até 2 fileiras, com um pouco de azar, e cada um espera 0,2 a 2 s para começar.
- Parado: gasta o tempo; ao zerar, `fsPick` sorteia 3 destinos num raio de 120 px e fica com o mais longe dos outros bichos. Andando: 14 a 26 px/s em linha reta; ao chegar, para 0,7 a 4 s. A direção só muda quando o destino está a mais de 2 px na horizontal.
- Depois de mover, dois bichos muito juntos (menos de 44 px em x e 14 em y) se afastam 1 px por quadro; tudo é preso ao retângulo `FS_X0..FS_X1 x FS_Y0..FS_Y1` (48..432 x 236..398, pés).
- `dt` é limitado a 300 ms: um intervalo longo (outra tela) não vira salto.
- Desenho de trás para frente (y dos pés); o toque acerta o da frente se houver sobreposição (caixa de 60 x 64 px acima dos pés).

### Custo

- Máximo de bichos animados: `FS_PER_PAGE = 10` (um só por página; os das outras páginas nem são movidos).
- Sem SD no laço de desenho: usa as miniaturas 40x40 de `thumbs.bin`, que já estão na PSRAM (a mesma fonte da grade antiga). O sprite PMD animado só carrega ao abrir a ficha (como antes). Sem `malloc`/`String` no laço; só vetores estáticos (`FsMover[10]`, ~40 bytes cada).
- A cena repinta todo quadro, no ritmo da tela (≈10 fps, 85 ms, como as outras telas animadas). Custo por quadro: cerca de 45 retângulos/círculos de fundo e ~10 miniaturas em escala 2 (poucos `fillRect` por linha). Não medi ms/quadro na placa: o simulador roda em PC e não dá número útil. Medir na placa com o teste de Fase 8.

## Como plugar a arte final depois

O Codex vai entregar (ver `docs/arte/PROMPT-CODEX-FAZENDA.md`) `docs/arte/fazenda/fundos/fazenda_dia.png`, `fazenda_tarde.png` e `fazenda_noite.png`: PNG indexado 240x240 opaco, ≤ 16 cores, mesma composição nos três; horizonte em y ≈ 60 (no 240) = 120 (na tela).

1. Converter para o formato de fundo que o jogo já lê. O fundo da tela principal é `/mons/bgN.bin` (TPBG: `"TPBG"`, u16 w, u16 h, RGB565) via `SdBg` (`sdmon.h`); fazer o mesmo conversor para `/mons/farm_{day,twi,night}.bin` (ou ler os PNG na hora de gerar o `bg*.bin`, como `tools/` já faz para os fundos de batalha).
2. Em `farm_ui.ino`, substituir só o corpo de `farmDrawBackground(uint8_t phase)` (é o único ponto de troca: já recebe a fase, desenha a tela inteira e nada fora dela depende do que há dentro): carregar o fundo da fase para a PSRAM **uma vez** (ao abrir a fazenda em `openFarm`, ou quando `phase` mudar; nunca por quadro), e desenhá-lo ampliado 2x (cada pixel vira 2x2, o mesmo `blit` do fundo principal). Se faltar o arquivo na SD, cair no desenho provisório atual.
3. Revisar `FS_X0/X1/Y0/Y1` em `farm_scene.h` para o gramado da arte (hoje 48..432 x 236..398) e os botões (y >= 416). Se a arte trouxer sombra (`prop_sombra`) ou adereços (`prop_flor`, `prop_arvore_f0/f1`), são sprites transparentes que se desenham dentro de `farmDrawScene` (a sombra hoje é uma elipse).
4. `farm_scene.h` e os testes não mudam.

## Provas

- `bash test/win_tests.sh` e `python test/test_tools.py`: ver o relatório da etapa.
- Capturas EN e PT (`docs/battle/img/fazenda-8-19/{en,pt}-*`): 1, 6 e 12 bichos (página 1 e 2), ficha ao tocar, tarde, noite e criação com os pais marcados.
