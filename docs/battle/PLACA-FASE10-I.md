# Placa — Fase 10.I (920 golpes, tradução PT-BR e efeitos)

**Estado:** Verificação no PC 100% verde (`F10-I.5`). **Nada foi gravado na placa** (gravação em `ota_2` e aceite em bancada pendentes).  
**Resumo:** Compilação ESP32-S3 dentro da meta de flash (< 80%), **0 avisos** nos arquivos da F10-I e **0 falhas inesperadas** na suíte C++ completa (`986` testes).

## Resumo das fatias (I.1 a I.5)

- **F10-I.1 (commit `c9b4f73`):** Remoção de `BMOVE_NAME_EN` do firmware (`battle_moves.h`, `battle_moveset.h`, `*.ino`), mantendo apenas `BMOVE_NAME_PT[920]` em flash e isolando `BMOVE_NAME_EN` em `test/battle_moves_en.h` para a suíte de testes.
- **F10-I.2 (design + módulos puros de efeitos):**
  - Contratos em [FASE10-I-EFEITOS.md](FASE10-I-EFEITOS.md): `BMove = 8 B`, `BattleState` estendido, 608 golpes faltantes divididos em 4 fatias (`283 / 102 / 33 / 190`).
  - **I.2b:** `battle_weight.h` (`BATTLE_WEIGHT_HG`) + `battle_moves_var.h` (dano variável/fixo/condicional, `EFF_BMV_BASE`, `test/test_f10i_var.cpp`).
  - **I.2c:** `battle_moves_turn.h` (auto-KO, 2 turnos/carga, ataques futuros, aprisionamento e multigolpes especiais, `EFF_BMT_BASE`, `test/test_f10i_turn.cpp`).
  - **I.2d:** `battle_moves_ctrl.h` (hazards, Substitute, Leech Seed, Wish, Protect/Endure, Encore/Disable/Taunt, Perish/Destiny, confusão, Knock Off/Trick, `EFF_BMC_BASE`, `test/test_f10i_ctrl.cpp`).
- **F10-I.3 (catálogo e tradução PT-BR):** `tools/moves_pt.json` unificado com 920/920 slugs (máx. 21 chars, CP437); `tools/moves_effects_map.json` gerado por `tools/analyze_moves_f10i.py`; `tools/curate_moves.py` e `tools/moves_curated.json` expandidos para 920 golpes preservando `0..311` intactos.
- **F10-I.4 (integração):** `tools/gen_moves.py` atualizado para `BMOVE_COUNT = 920` em `battle_moves.h`; `battle_moves_var.h`, `battle_moves_turn.h` e `battle_moves_ctrl.h` ligados em `battle.h`; `test/test_f10i_int.cpp` adicionado ao `test/Makefile`.
- **F10-I.5 (verificação no PC):** Auditoria de código, i18n, suíte C++ completa (`test/win_tests.sh`) e build ESP32-S3 (`arduino-cli compile --warnings=all`).

## PC

- **Conferência de código:**
  - `BMOVE_COUNT == 920` confirmado em [battle_moves.h](../../battle_moves.h#L7).
  - Zero ocorrências de `BMOVE_NAME_EN` em `battle_moves.h`, `battle_moveset.h` e `*.ino`.
  - `screens.ino` preservado intacto pela verificação (mantidas apenas as alterações prévias do workspace).
  - Correção trivial aplicada na verificação: `test/test_f10i_var.cpp:2` ajustado de `#include "battle_moves_var.h"` para `#include "../battle_moves_var.h"` para compilar em `test/win_tests.sh`.
- **Validação i18n (`python tools/test_i18n_formats.py`):** OK (`833` IDs em `STRINGS`, `15` medalhas em 2 idiomas).
- **Build ESP32-S3 (`arduino-cli compile --warnings=all --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB --build-path build .`):**
  - **Flash:** **2.407.415 B (76% / critério CP10 < 80%, máx. 3.145.728 B)**.
  - **RAM estática:** **92.164 B (28%, sobram 235.516 B / máx. 327.680 B)**.
  - **Avisos nos arquivos da F10-I:** `0` avisos em `battle.h`, `battle_moves.h`, `battle_moves_var.h`, `battle_moves_turn.h`, `battle_moves_ctrl.h` e `battle_weight.h`.
- **Suíte C++ completa no PC (`test/win_tests.sh`, `test/build/win_run.log`):**
  - **986 testes, 1.527.928 asserções, 983 aprovados, 0 falhas inesperadas** (apenas os 3 demos do framework: 1 pulado, 1 falha conhecida e 1 XPASS).

## Bancada (para gravação posterior)

- [x] Resolver as 6 falhas da suíte C++ e os 6 avisos de `battle.h`, re-rodar `test/win_tests.sh` (0 falhas) e recompilar o firmware.
- [ ] Executar `BACKUP` antes de qualquer gravação na placa e confirmar o arquivo salvo.
- [ ] Gravar `build/TamaPoke.ino.bin` **apenas em `ota_2` (`0x610000`)** — **nunca usar `arduino-cli upload`**.
- [ ] Conferir a placa após o boot com o comando `HEALTH` (`up`, `heap`, `min`, `sd=1`, `mon=1`, `psram`, `nvs`).
- [ ] Validar em tela: *Escolher golpe* exibindo nomes PT-BR do catálogo de 920 golpes, combate com efeito novo (ex.: hazard, Substitute, peso ou 2 turnos) e ausência de regressão de save/NVS.
