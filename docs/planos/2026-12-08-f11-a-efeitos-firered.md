# Plano: F11-A — Sprites de ataque estilo Pokémon FireRed (Onda 11A)

**Objetivo:** mapear deterministicamente os 920 golpes para 60 efeitos visuais estilo Pokémon FireRed (gerados pelo Codex), empacotá-los num único binário no cartão SD (`/mons/vfx.bin`, 0 B de arte na flash) carregado em PSRAM e animá-los sobre o replay 3v3 de `gyms_battle.ino`, com aprovação visual no simulador SDL.
**Abordagem:** lógica pura de catálogo, validação binária `VFX1`, cálculo de trajetória e piso de duração em `battle_vfx.h` (TDD em PC); geração de 240 PNGs 32×32 (60 efeitos × 4 quadros, 4bpp) pelo Codex com script validador; empacotamento determinístico em `tools/export_vfx_sd.py` para `tools/sdcard/mons/vfx.bin` (124.816 B); loader sob demanda em PSRAM (`ps_malloc`) e renderização 2× por runs horizontais em `gyms_vfx.ino`, ligados ao replay em `gyms_sprites.ino` e `gyms_battle.ino` com fallback limpo sem SD.
**Stack:** C++17 (ESP32-S3 Arduino, `Arduino_GFX`, `SD_MMC`, PSRAM via `ps_malloc`), Python 3 + Pillow (`tools/`), suíte de testes PC (`test/Makefile`, `test/win_tests.sh`), simulador SDL2 (`sim/`, CMake + Ninja + MSYS2 UCRT64), `arduino-cli` (WSL).
**Fonte:** [F11-A-EFEITOS-FIRERED.md](../battle/fase11/F11-A-EFEITOS-FIRERED.md), [ROADMAP-FASE11.md](../battle/ROADMAP-FASE11.md), [2026-12-08-fase11.md](../questionario/2026-12-08-fase11.md) (D1, D3, D5, D6, D10, D11).

## Regras globais
- **0 B de pixel art de VFX na flash (D5, D11):** todos os pixels vivem em `/mons/vfx.bin` no SD e são carregados na PSRAM (`ps_malloc(124816)`, ~122 KB de 6,3 MB livres) apenas durante o replay, liberados em `gymSpritesFree()`.
- **Catálogo fechado de 60 efeitos (`VFX_COUNT = 60`):**
  - `0..17` (`VFX_PHYS_BASE + ty`): 18 tipos Físico (estilo `VFX_STYLE_IMPACT`, sobre o alvo).
  - `18..35` (`VFX_SPEC_BASE + ty`): 18 tipos Especial (estilo `VFX_STYLE_PROJECTILE`, do atacante ao alvo).
  - `36..47`: 12 efeitos de Estado/Suporte/Clima/Terreno (`VFX_HEAL=36`, `VFX_BUFF=37`, `VFX_DEBUFF=38`, `VFX_SHIELD=39`, `VFX_SPEED_FIELD=40`, `VFX_ST_POISON=41`, `VFX_ST_BURN=42`, `VFX_ST_PARALYZE=43`, `VFX_ST_SLEEP=44`, `VFX_ST_FREEZE=45`, `VFX_WEATHER=46`, `VFX_TERRAIN=47`, estilo `VFX_STYLE_AURA`).
  - `48..59`: 12 golpes famosos dedicados (índices exatos `BMoveId` em `battle_moves.h`): `48` `flamethrower(13)/fire-blast(186)` [projétil], `49` `thunderbolt(28)/thunder(180)` [impacto], `50` `hydro-pump(15)/surf(175)` [projétil], `51` `ice-beam(16)/blizzard(176)` [projétil], `52` `solar-beam(335)` [projétil], `53` `razor-leaf(179)` [projétil], `54` `earthquake(31)` [impacto], `55` `psychic(34)` [impacto], `56` `hyper-beam(150)` [projétil], `57` `shadow-ball(63)/dark-pulse(94)` [projétil], `58` `rock-slide(193)` [impacto], `59` `draco-meteor(530)/dragon-claw(80)` [impacto].
- **Formato binário `VFX1` (`/mons/vfx.bin`):** cabeçalho de 16 B (`magic="VFX1"`, `uint16_t count=60` LE, `uint8_t w=32`, `h=32`, `frames=4`, `bpp=4`, `pad[6]=0`) + 60 registros de `2.080 B` (paleta de 16 × `uint16_t` RGB565 LE com índice `0=transparente` [32 B] + 4 quadros 32×32 em 4bpp nibble-alto-primeiro [4 × 512 B]) = **`124.816 B`** exatos.
- **Ritmo e controles do replay (D6):** manter toque alternando `gyReplaySpeed` (`1x`/`3x`) e segurar `>= 700 ms` pulando (`gyms_battle.ino:446-459`); piso mínimo de `500 ms` por ação em `1x` aplicado só quando VFX está carregado (`vfxReplayActionMs`), sem alterar `replayActionMs()` em `battle_replay.h`.
- **Fora de escopo (D5, D10):** sem tremor de câmera, flash de tela cheia ou escurecimento de fundo; sem alterar RNG, fórmulas ou `BattleEvent` em `battle.h`; nenhuma gravação na placa (`COM7`) antes de `CP0` (`F11-0`).
- **Arte só pelo Codex (D11):** criação própria, PNG indexado (modo `P`), 32×32, alfa binário, sem anti-aliasing, ≤ 15 cores + transparente (índice 0).
- **Build, testes e Git:** build ESP32-S3 com `arduino-cli compile --warnings=all` (FQBN `esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB`), flash **< 80%** e **0 avisos** nos arquivos tocados; sem commits automáticos por tarefa e sem worktree obrigatória.

## Mapa de arquivos
- Criar: `battle_vfx.h` — constantes `VFX1`, catálogo dos 60 efeitos, mapeamento determinístico de ação/golpe → `VfxSpec`, validação do buffer `VFX1`, interpolação de trajetória/quadro (`vfxEvalPos`) e piso de duração (`vfxReplayActionMs`).
- Criar: `test/test_battle_vfx.cpp` — suíte TDD em C++17 provando cobertura dos 920 golpes, 12 famosos, `BATTLE_MOVE_STD`, eventos sem VFX, validação `VFX1` e trajetória.
- Alterar: `test/Makefile` (~L12–L14) — adicionar `test_battle_vfx.cpp` em `SOURCES`.
- Criar: `docs/arte/PROMPT-CODEX-FASE11-VFX.md` — briefing visual completo dos 60 efeitos (240 PNGs 32×32) para o Codex.
- Criar (Codex): `docs/arte/fase11/vfx/*.png`, `docs/arte/fase11/vfx/folha.png`, `docs/arte/fase11/vfx/LEIAME.md`, `tools/arte_fase11_vfx.py` — sprites originais e validador `--validar`.
- Criar: `tools/export_vfx_sd.py` — empacotador determinístico de `docs/arte/fase11/vfx/` para `tools/sdcard/mons/vfx.bin` (`VFX1`, 124.816 B).
- Criar: `test/test_export_vfx.py` — testes unitários Python do formato `VFX1` e de rejeição de PNGs inválidos.
- Criar: `gyms_vfx.ino` — loader sob demanda de `/mons/vfx.bin` em PSRAM (`SD_MMC` + `ps_malloc`), liberação segura e desenho 2× por runs horizontais com clipping 480×480.
- Alterar: `gyms_sprites.ino` (~L7–L17) — carregar e liberar o pacote VFX junto com `gymSpritesLoad()` / `gymSpritesFree()`.
- Alterar: `gyms_battle.ino` (~L65–L72 e ~L858–L894) — aplicar `vfxReplayActionMs` em `gymBattleBegin()` e desenhar o efeito ativo em `renderGymReplay()` entre os 6 Pokémon e o texto da ação.
- Criar: `docs/battle/PLACA-FASE11-A.md` — evidências do checkpoint CP1 (testes, capturas SDL, build ESP32-S3 e aprovação visual).

## Foco de revisão (5 riscos de borda)
- Ação sem `BE_MOVE` (`BATTLE_MOVE_STD = 0xFFFF`, `BE_SUPPORT`, `BE_HEAL`, `BE_BLOCK`, `BE_STATUS_DMG`) → comportamento esperado: nunca indexar `BMOVES[0xFFFF]`; ataques padrão usam `actorType1`, suportes/status/clima/terreno mapeiam para `36..47` e eventos de controle (`BE_START`, `BE_END`, `BE_TIMER_END`, `BE_RECHARGE`, `BE_STATUS_SKIP`, `BE_STATUS_END`) retornam `VFX_NONE` (coberto na Tarefa 1).
- Ator == alvo ou slot fora de `0..5` (ex.: `BE_WEATHER` do mundo com `actor=0xFF`, auto-cura ou buff) → comportamento esperado: eventos sem ator válido retornam `VFX_NONE`; em `actor == target`, `vfxEvalPos` centraliza no slot sem divisão por zero nem deslocamento errático (coberto nas Tarefas 1 e 4).
- `/mons/vfx.bin` ausente, truncado, magic inválido ou falha de `ps_malloc` → comportamento esperado: `gymVfxLoad()` libera memória, `gymVfxLoaded()` retorna `false` e o replay roda intacto no fallback atual (sem crash, sem vazamento de PSRAM e sem esticar duração via piso de 500 ms) (coberto nas Tarefas 1, 3 e 4).
- Regressão no teste existente `battle_replay.action_duration_is_bounded` (`test/test_battle_replay.cpp:103-108`) que exige `replayActionMs(1000) == 120` → comportamento esperado: não alterar `replayActionMs()` em `battle_replay.h`; o piso de 500 ms existe somente em `vfxReplayActionMs(actions, loaded)` (coberto nas Tarefas 1 e 4).
- Sobreposição visual e clipping na arena 480×480 (com `Arduino_Canvas` rotacionado) → comportamento esperado: desenhar VFX após os 6 sprites PMD e antes de `gymReplayActionText`/`drawToast`, com clipping rígido em `0..SCR_W-1` / `0..SCR_H-1` e sem protótipos com argumentos default entre `.ino` (`sim/gen_sketch.py`) (coberto nas Tarefas 4 e 5).

---

### Tarefa 1: Catálogo e lógica pura de VFX (`battle_vfx.h`)

**Arquivos:**
- Criar: `battle_vfx.h`
- Criar: `test/test_battle_vfx.cpp`
- Alterar: `test/Makefile` (~L12–L14)

**Contratos:**
- Consome: `battle.h` (`BattleLog`, `BattleEvent`, `BE_*`, `BATTLE_MOVE_STD`), `battle_moves.h` (`BMOVES`, `BMOVE_COUNT`, `BMoveId`), `battle_data.h` (`EFF_*`), `battle_replay.h` (`replayActionEnd`, `replayActionMs`), `sport.h` (`TY_COUNT`).
- Entrega:
  - Constantes: `VFX_COUNT = 60`, `VFX_NONE = 0xFF`, `VFX_W = 32`, `VFX_H = 32`, `VFX_FRAMES = 4`, `VFX_HEAD_SIZE = 16`, `VFX_PAL_BYTES = 32`, `VFX_FRAME_BYTES = 512`, `VFX_REC_SIZE = 2080`, `VFX_FILE_SIZE = 124816`, `VFX_MIN_ACTION_MS = 500`, enum `VfxId` (`0..59`), `enum VfxStyle : uint8_t { VFX_STYLE_IMPACT = 0, VFX_STYLE_PROJECTILE = 1, VFX_STYLE_AURA = 2 }`.
  - `struct VfxSpec { uint8_t id; VfxStyle style; };`
  - `static inline VfxSpec vfxForMove(BMoveId moveId, uint8_t fallbackType);`
  - `static inline VfxSpec vfxForAction(const BattleLog &log, uint16_t head, uint8_t actorType1);`
  - `static inline bool vfxPackValid(const uint8_t *buf, size_t len);`
  - `static inline bool vfxEvalPos(VfxStyle style, int ax, int ay, int tx, int ty, uint32_t progress, uint32_t dur, int &outX, int &outY, uint8_t &outFrame);`
  - `static inline uint16_t vfxReplayActionMs(uint16_t actions, bool vfxLoaded);`

**Verificação:** TDD

- [ ] **Passo 1: Escrever os testes que falham** — criar `test/test_battle_vfx.cpp` e adicionar `test_battle_vfx.cpp` em `SOURCES` de `test/Makefile` (~L12–L14) com 6 testes:
  - `battle_vfx.all_920_moves_map_to_valid_id`: laço `0..BMOVE_COUNT-1` verificando `spec.id < VFX_COUNT`, físicos → `VFX_STYLE_IMPACT` (exceto famosos), especiais → `VFX_STYLE_PROJECTILE` (exceto famosos de impacto) e estado → `36..47` (`VFX_STYLE_AURA`).
  - `battle_vfx.signature_moves_use_dedicated_ids`: verifica os 12 famosos exatos (`13→48`, `186→48`, `28→49`, `180→49`, `15→50`, `175→50`, `16→51`, `176→51`, `335→52`, `179→53`, `31→54`, `34→55`, `150→56`, `63→57`, `94→57`, `193→58`, `530→59`, `80→59`).
  - `battle_vfx.standard_attack_and_non_move_events`: verifica `BATTLE_MOVE_STD` com `actorType1` válido/inválido, `BE_HEAL→36`, `BE_BLOCK→39`, `BE_WEATHER` (com ator vs `0xFF` do mundo→`VFX_NONE`), `BE_TERRAIN→47`, `BE_STATUS` (`BS_POISON..BS_FREEZE→41..45`), `BE_START`/`BE_END`/`BE_TIMER_END`/`BE_RECHARGE`/`BE_STATUS_SKIP`→`VFX_NONE`.
  - `battle_vfx.pack_header_validation`: aceita buffer com magic `"VFX1"`, `count=60`, `32,32,4,4`, `len=124816`; rejeita `nullptr`, `len` menor/maior, magic errado, `count!=60`, `bpp!=4`.
  - `battle_vfx.eval_pos_interpolates_and_guards_bounds`: projétil parte perto de `(ax,ay)` em `progress=0`, chega a `(tx,ty)` no quadro `3` (`progress >= dur*7/10`), retorna `false` se `dur==0` ou `progress>=dur`; `actor==target` mantém `(tx,ty)`; impacto e aura centralizam no alvo/ator em quadros `0..3`.
  - `battle_vfx.action_ms_applies_500ms_floor_only_when_loaded`: `vfxReplayActionMs(1000, false) == 120`, `vfxReplayActionMs(1000, true) == 500`, `vfxReplayActionMs(40, true) == 600`, `vfxReplayActionMs(10, true) == 1200`.
- [ ] **Passo 2: Rodar o teste e confirmar a falha** — comando: `bash test/win_tests.sh` · esperado: `BUILD FAILED` com erro de `#include "../battle_vfx.h": No such file or directory`.
- [ ] **Passo 3: Implementar o código mínimo** — criar `battle_vfx.h` com todas as constantes e funções `static inline` do contrato acima, sem dependências de Arduino/SD/tela.
- [ ] **Passo 4: Rodar o teste e a suíte afetada** — comando: `bash test/win_tests.sh` · esperado: `0 failed` (todos os testes antigos + os 6 novos de `battle_vfx` passando, inclusive `battle_replay.action_duration_is_bounded`).

---

### Tarefa 2: Briefing e geração dos 60 sprites estilo FireRed via Codex

**Arquivos:**
- Criar: `docs/arte/PROMPT-CODEX-FASE11-VFX.md`
- Criar (Codex): `docs/arte/fase11/vfx/vfx_00_f0.png` .. `vfx_59_f3.png` (240 PNGs), `docs/arte/fase11/vfx/folha.png`, `docs/arte/fase11/vfx/LEIAME.md`, `tools/arte_fase11_vfx.py`

**Contratos:**
- Consome: enum `VfxId` (`0..59`) e estilos (`impacto`/`projétil`/`aura`) de `battle_vfx.h`.
- Entrega: 240 PNGs indexados (modo `P`), `32×32`, alfa binário, índice `0 = transparente`, ≤ 15 cores opacas por efeito (mesma paleta nos 4 quadros `_f0.._f3` de cada efeito), nomeados `vfx_<id:02d>_f<0..3>.png`, mais `folha.png` (miniaturas 2×) e `tools/arte_fase11_vfx.py --validar`.

**Verificação:** Checagem prática

- [ ] **Passo 1: Critério observável** — existir briefing inequívoco em `docs/arte/PROMPT-CODEX-FASE11-VFX.md` listando os 60 IDs (`00..59`), nomes em PT-BR, estilo (projétil/impacto/aura), silhuetas distintas por tipo/golpe e regra de paleta compartilhada nos 4 quadros de cada efeito; após execução do Codex, os 240 PNGs existem e passam no validador com 0 erros.
- [ ] **Passo 2: Aplicar a mudança** — escrever `docs/arte/PROMPT-CODEX-FASE11-VFX.md` (seguindo `docs/arte/PROMPT-CODEX-FASE10.md`) e delegar a geração da pasta `docs/arte/fase11/vfx/` + `tools/arte_fase11_vfx.py` ao Codex (consultando OpenUsage/cota antes de `delegate_task`, sem tocar em `.h`/`.ino`/`.cpp`).
- [ ] **Passo 3: Verificar na prática** — comando: `python tools/arte_fase11_vfx.py --validar` · esperado: saída confirmando `240 PNGs válidos`, `60 efeitos`, modo `P`, `32x32`, índice `0` transparente, `<= 16` cores por efeito, `0 erros`; conferir visualmente `docs/arte/fase11/vfx/folha.png`.

---

### Tarefa 3: Empacotador binário SD `VFX1` (`tools/export_vfx_sd.py`)

**Arquivos:**
- Criar: `tools/export_vfx_sd.py`
- Criar: `test/test_export_vfx.py`
- Gerar: `tools/sdcard/mons/vfx.bin` (124.816 B)

**Contratos:**
- Consome: 240 PNGs `docs/arte/fase11/vfx/vfx_<00..59>_f<0..3>.png` (Tarefa 2) e especificação binária `VFX1` de `battle_vfx.h` (Tarefa 1).
- Entrega: funções `pack_vfx_dir(src_dir: Path, out_path: Path) -> bytes` e `validate_vfx_blob(blob: bytes) -> None` em `tools/export_vfx_sd.py`, e o arquivo gerado `tools/sdcard/mons/vfx.bin` de exatos `124.816 B`.

**Verificação:** TDD

- [ ] **Passo 1: Escrever o teste que falha** — criar `test/test_export_vfx.py` (`unittest`) testando:
  - empacotamento sintético de 60 × 4 PNGs 32×32 em diretório temporário gera exatos `124.816 B`, magic `b"VFX1"`, `struct.unpack("<HBBBB", blob[4:10]) == (60, 32, 32, 4, 4)` e `blob[10:16] == b"\x00" * 6`;
  - pixel transparente vai para índice `0` (`pal[0] == 0`), e pixels opacos fazem round-trip RGB565 exato nos nibbles alto/baixo;
  - rejeita PNG com dimensão diferente de `32×32`, mais de 15 cores opacas, ou arquivo faltando.
- [ ] **Passo 2: Rodar o teste e confirmar a falha** — comando: `python -m unittest test/test_export_vfx.py` · esperado: falha com `ModuleNotFoundError: No module named 'export_vfx_sd'`.
- [ ] **Passo 3: Implementar o código mínimo** — criar `tools/export_vfx_sd.py` (seguindo `tools/export_gym_sd.py`: paleta RGB565 little-endian compartilhada entre os 4 quadros de cada efeito com índice `0` transparente, empacotamento 4bpp nibble-alto-primeiro, determinismo bit-a-bit) e executá-lo para gerar `tools/sdcard/mons/vfx.bin`.
- [ ] **Passo 4: Rodar os testes e validar o binário gerado** — comandos: `python -m unittest test/test_export_vfx.py` e `python tools/export_vfx_sd.py` · esperado: `OK` (0 falhas) e `tools/sdcard/mons/vfx.bin: 124816 bytes (60 efeitos, VFX1 OK)`.

---

### Tarefa 4: Loader PSRAM e animação no replay (`gyms_vfx.ino`, `gyms_sprites.ino`, `gyms_battle.ino`)

**Arquivos:**
- Criar: `gyms_vfx.ino`
- Alterar: `gyms_sprites.ino` (~L7–L17)
- Alterar: `gyms_battle.ino` (~L65–L72 e ~L858–L894)

**Contratos:**
- Consome: `battle_vfx.h` (`VFX_FILE_SIZE`, `VFX_HEAD_SIZE`, `VFX_REC_SIZE`, `VFX_W`, `VFX_H`, `VFX_NONE`, `vfxPackValid`, `vfxForAction`, `vfxEvalPos`, `vfxReplayActionMs`), `SD_MMC`, `ps_malloc` / `free`, `gfx->fillRect`, `gyBattleState`, `gyBattleLog`, `gyReplayHead`, `gyReplayActionMs`.
- Entrega:
  - `static bool gymVfxLoaded()`
  - `static void gymVfxFree()`
  - `static bool gymVfxLoad()`
  - `static void gymVfxDrawAction(uint16_t head, int actor, int target, unsigned progress)`

**Verificação:** Checagem prática

- [ ] **Passo 1: Critério observável** — ao iniciar replay, `gymSpritesLoad()` carrega `/mons/vfx.bin` em PSRAM (`ps_malloc(124816)`) e `gymBattleBegin()` define `gyReplayActionMs = vfxReplayActionMs(gyReplay.actions, gymVfxLoaded())`; durante cada ação visual (primeiros 75% de `gyReplayActionMs`), `renderGymReplay()` desenha o sprite 32×32 a 2× (64×64) após os 6 Pokémon e antes de `gymReplayActionText`/`drawToast`; ao sair/terminar (`gymSpritesFree()`), o buffer PSRAM é liberado; sem `/mons/vfx.bin`, nada muda no replay atual.
- [ ] **Passo 2: Aplicar a mudança** — criar `gyms_vfx.ino` (incluindo `#include "battle_vfx.h"`, buffer estático `uint8_t *gyVfxBuf = nullptr`, carregamento `SD_MMC.open("/mons/vfx.bin", FILE_READ)` + validação `vfxPackValid`, desenho por runs horizontais com clipping `0..SCR_W-1` / `0..SCR_H-1` e coordenadas dos 6 slots iguais a `gyms_battle.ino:689-690`: `cx = (2*(slot%3)+1)*SCR_W/6`, `cy = (slot<3 ? 270 : 60) + GY_REPLAY_CELL/2`); chamar `gymVfxLoad()`/`gymVfxFree()` em `gyms_sprites.ino`; ligar `vfxReplayActionMs` e `gymVfxDrawAction` em `gyms_battle.ino`.
- [ ] **Passo 3: Verificar na prática** — rodar:
  1. `bash test/win_tests.sh` → esperado: `0 failed`.
  2. Build do simulador: `$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"; cmake --build sim/build` → esperado: `tamapoke_sim.exe` compilado sem erros.
  3. Build ESP32-S3 no WSL: `wsl -d Ubuntu -- bash -lc "arduino-cli compile --warnings=all --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB --build-path build ."` → esperado: compilação com código `0`, flash **< 80%** (aumento de flash só do código de `battle_vfx.h`/`gyms_vfx.ino`, < 6 KB; 0 B de arte), RAM estável, **0 avisos** em `battle_vfx.h`, `gyms_vfx.ino`, `gyms_sprites.ino` e `gyms_battle.ino`.

---

### Tarefa 5: Capturas no simulador SDL, fallback sem SD e fechamento de CP1

**Arquivos:**
- Criar: `docs/battle/PLACA-FASE11-A.md`
- Gerar (capturas de revisão): `docs/battle/img/vfx-11a/*.png` (projétil especial, impacto físico, aura de estado/cura, golpe famoso e fallback sem `vfx.bin`)
- Alterar: `docs/battle/fase11/F11-A-EFEITOS-FIRERED.md` e `docs/battle/ROADMAP-FASE11.md` (somente após aprovação visual do dono)

**Contratos:**
- Consome: `sim/build/tamapoke_sim.exe` (Tarefa 4) e `tools/sdcard/mons/vfx.bin` (Tarefa 3).
- Entrega: capturas provando os 3 estilos + famoso + fallback sem SD, números exatos de flash/RAM/PSRAM/testes em `docs/battle/PLACA-FASE11-A.md` e parecer do dono para fechar `CP1`.

**Verificação:** Checagem prática

- [ ] **Passo 1: Critério observável** — capturas legíveis em 480×480 mostrando: (a) projétil em voo (ex.: Lança-Chamas / Raio de Gelo), (b) impacto físico sobre alvo, (c) aura de status/cura, (d) golpe famoso em destaque e (e) fallback sem `vfx.bin` renderizando replay limpo sem artefatos.
- [ ] **Passo 2: Executar capturas e medir** — rodar `sim/build/tamapoke_sim.exe` com `GYMBATTLE` / `BATMOVES` salvando capturas em `docs/battle/img/vfx-11a/`, testar também com `vfx.bin` temporariamente ausente/renomeado para provar o fallback, e registrar todas as métricas (testes PC, teste Python, tamanho de `vfx.bin`, flash/RAM ESP32-S3, 0 avisos) em `docs/battle/PLACA-FASE11-A.md`.
- [ ] **Passo 3: Revisão visual pelo dono (`Decidir vendo`)** — apresentar as capturas ao dono no chat; somente após aprovação dele, marcar `F11-A.5` `[x]` e atualizar `CP1` em `docs/battle/fase11/F11-A-EFEITOS-FIRERED.md` e `docs/battle/ROADMAP-FASE11.md`.
