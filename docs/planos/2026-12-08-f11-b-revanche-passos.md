# Plano: F11-B — Revanche por passos / Vs. Seeker (Onda 11A)

**Objetivo:** adicionar a Revanche por passos (Vs. Seeker) para desafiar treinadores de rota e líderes de ginásio já vencidos em até 5 níveis crescentes, recarregando 1 carga a cada 500 passos (acelerômetro da placa ou sync do iPhone), sem gastar energia das Rotas nem o intento diário de ginásio.
**Abordagem:** concentrar toda a regra de carga, progressão em 5 níveis, tetos diários, escalonamento de rivais e serialização/migração em um header puro (`vs_seeker.h`, testado por TDD no PC); persistir em `"tpidle"/"vs"` (já coberto por `backup.cpp`) via `vs_seeker.ino`; ligar as duas entradas de passos em `TamaPoke.ino` (acelerômetro + delta monotônico de `pet.stepsTotal` no sync do iPhone) e integrar os botões/indicadores e batalhas de revanche em `routes.ino`, `gyms.ino` e `gyms_battle.ino` sobre o replay com VFX FireRed.
**Stack:** C++17 (firmware ESP32-S3 Arduino + suíte PC MSYS2 UCRT64 `g++`), NVS `Preferences`, simulador SDL2 (`sim/build/tamapoke_sim.exe`), `arduino-cli.exe` nativo no Windows.
**Fonte:** [F11-B — Revanche por passos](../battle/fase11/F11-B-REVANCHE-PASSOS.md), [ROADMAP-FASE11](../battle/ROADMAP-FASE11.md) e [questionário da Fase 11 (D7, D10, D11)](../questionario/2026-12-08-fase11.md).

## Regras globais
- **Constantes fechadas (D7):** `VS_VER = 1`, `VS_STEPS_NEEDED = 500`, teto rígido de `1` carga pronta (`charge` em `0..1`, excesso acima de 500 passos descartado — nunca empilha cargas num sync grande de 5.000+ passos nem carrega saldo para a próxima), `VS_MAX_LEVEL = 5` níveis crescentes por rival (`wins` em `0..5`; próximo nível = `wins < 5 ? wins + 1 : 5`), `VS_DAILY_PTS_CAP = 10` pts/dia e `VS_DAILY_XP_CAP = 3` lutas com XP/dia (após bater o teto diário, ainda permite lutar e avançar o nível 1..5 com 0 pts/XP no dia).
- **Isolamento de recursos:** revanche **nunca** debita `gEnergy.routes` (`energy.h`), **nunca** debita `pet.energy`, **nunca** avança ou reseta `gIdle.trail`/`gRouteProg`/`gIdle.trainToday`, **nunca** recruta selvagem, **nunca** consome `pet.gymTry` (`pet.startGym`/`pet.sportsDone`), **nunca** entrega insígnia/prêmio de líder/ovo raro duplicados e **nunca** consome `pet.mealKind` nem `pet.battleKit`.
- **Persistência e backup:** blob `VsState` de tamanho fixo `56` bytes (`static_assert(sizeof(VsState) == 56)`) na chave `"vs"` do namespace `"tpidle"` (já coberto por `backup.cpp` em `NS[]`, sem editar `backup.cpp`). Save antigo sem `"vs"` ou blob inválido migra uma única vez para os padrões (`charge=0`, `steps=0`, níveis `0`) preservando `tamapoke`, `tpidle`/`st`/`rp`/`rt`/`en` e `tpteam`.
- **Idioma e codificação:** apenas PT-BR em `i18n.h`/`i18n.cpp` com escapes octais CP437 de 1 byte por caractere (`\240` á, `\202` é, `\241` í, `\242` ó, `\243` ú, `\207` ç, `\210` ê; nunca UTF-8 multibyte nem `\306` — usar `"Nao"` e `"regiao"` sem til, seguindo `i18n.cpp`). Toda nova string com `%` deve ter sua assinatura cadastrada em `EXPECTED[]` em `test/test_i18n.cpp`.
- **Orçamento de flash e arte:** zero bytes de arte nova na flash (reutiliza caixas/pílulas geométricas e o replay FireRed da `F11-A`). Build ESP32-S3 obrigatório `< 80%` de flash e `0` avisos nos arquivos tocados; se encostar em `>= 79%`, registrar alerta para aplicar a remoção dos ~74 KB duplicados de Kanto em `fase10_art.h` (D11).
- **Compatibilidade `.ino` (`sim/gen_sketch.py` e `arduino-cli`):** `vs_seeker.ino` é concatenado em ordem alfabética após `TamaPoke.ino`, `gyms.ino`, `idle.ino` e `routes.ino`. Funções não-`static` em `.ino` **não podem ter valores padrão nos parâmetros** (`sim/gen_sketch.py` omite protótipo quando há `=`), e qualquer tipo usado em assinatura (como `VsState`) deve estar incluído antes em `TamaPoke.ino`.
- **Ambiente Windows, honestidade e segurança da placa:** WSL indisponível (`HCS_E_SERVICE_NOT_AVAILABLE`); rodar suíte C++ PC com `"C:\Program Files\Git\bin\bash.exe" test/win_tests.sh` e inspecionar `test/build/win_run.log` (lembrar que `battle_replay.every_hit_names_a_move_the_actor_knows` é falha pré-existente da base e deve ser reportada sem mascarar); rodar SDL com `C:\msys64\ucrt64\bin` no `PATH` e sem pipe para `Select-Object -First`; compilar firmware com `"C:\Program Files\Arduino CLI\arduino-cli.exe"`. **Nunca** gravar na placa (`COM7`) antes de `F11-ZA` (D10) e nunca rodar comandos de GitHub Actions (`no-github-actions`).

## Mapa de arquivos
- Criar: `vs_seeker.h` — lógica pura do Buscador (carga por 500 passos, 5 níveis por líder e treinador regional, tetos diários, fórmulas de escalonamento e serialização/migração `VsState` de 56 B).
- Criar: `test/test_vs_seeker.cpp` — suíte unitária TDD de `vs_seeker.h` e migração NVS em `shim/Preferences.h`.
- Criar: `vs_seeker.ino` — estado global `gVs`, persistência NVS `"tpidle"/"vs"`, `vsBoot()`, `vsSave()`, `vsOnSteps()`, `vsLoopFlush()`, `vsRegionUnlocked()` e `vsConsole()`.
- Criar: `test/sim_vs_seeker.cpp` — simulador PC das taxas de vitória dos 5 níveis de revanche (treinador de rota e líder de ginásio).
- Criar: `sim/scripts/vs-seeker-11b.txt` — script SDL determinístico de 5 capturas 480×480 em `docs/battle/img/vs-seeker-11b/`.
- Criar: `docs/battle/PLACA-FASE11-B.md` — evidências medidas no PC (economia `econ_week`, taxas de vitória, suíte, capturas SDL e build ESP32-S3).
- Alterar: `test/Makefile` (~L12–L50) — incluir `test_vs_seeker.cpp` em `SOURCES` e alvo `sim_vs` para `test/sim_vs_seeker.cpp`.
- Alterar: `TamaPoke.ino` (~L55, L346, L850–L854, L907–L913) — `#include "vs_seeker.h"`, `VsState gVs = {};`, ligação dos passos do iPhone (`pet.stepsTotal` antes/depois de `pet.phoneSteps(movil)`) e do acelerômetro (`stepper.take()`).
- Alterar: `idle.ino` (~L262–L289, L336–L340) — chamar `vsBoot()` em `idleBoot()` e `vsLoopFlush()` em `idleLoop()`.
- Alterar: `console.ino` (~L390–L395) — encaminhar `VS` / `VS STEPS n` / `VS RESET` para `vsConsole(line)`.
- Alterar: `i18n.h` (~L324–L326), `i18n.cpp` (~L843–L845), `test/test_i18n.cpp` (~L56–L65) — adicionar 14 strings PT-BR CP437 do Buscador e suas assinaturas `EXPECTED[]`.
- Alterar: `routes.ino` (~L199–L278, L332–L436) — barra/botão do Buscador em `renderRouteList()`, selo em `renderRoutes()`, `vsMarkRouteBeat` na vitória de `routeFight()`, `routeRematch(uint8_t region)` sem gastar `gEnergy.routes`.
- Alterar: `gyms.ino` (~L10–L30, L157–L213, L241–L325, L541–L639, L680–L711) — estado `gyRematch` / `gyRematchTier` / `gyRematchPtsCap`, selo e tag `R1..R5` em `renderGymList()`, 2º botão `GY_VS_Y = 384` em `renderGymDetail()` para líderes vencidos (ignora `pet.gymTriedToday`), `gymStartAttempt` / `finishGym` / `renderGymEnd` isolados de `pet.gymTry` e prêmios únicos.
- Alterar: `gyms_battle.ino` (~L12–L32, L94–L154, L237–L266) — escalonamento do líder em `startGymBattle()` sem gastar `mealKind`/`battleKit`, e `gymBattleResultTap()` com `vsApplyResult` e XP proporcional ao nível da revanche.
- Alterar: `test/econ_week.cpp` (~L6–L124) — parâmetro opcional `argv[4]` (`VS_REMATCHES_DAY = 0`) para simular revanches por passos sem quebrar a chamada padrão.
- Alterar: `docs/battle/fase11/F11-B-REVANCHE-PASSOS.md` e `docs/battle/ROADMAP-FASE11.md` — atualizar subfases ao concluir (fechamento de `CP2` aguarda aprovação do dono).

## Foco de revisão (5 riscos de borda)
1. **Salto grande do iPhone (`5.000+` passos) e overflow em `uint32_t`:** um sync único de `5.000` passos deve carregar apenas `1` carga (`charge = 1, steps = 500`), nunca empilhar cargas extras nem carregar saldo ao consumir (`vsConsumeCharge` zera ambos `charge = 0, steps = 0`), e a soma deve comparar `delta >= (uint32_t)(VS_STEPS_NEEDED - st.steps)` para não dar overflow com `delta = UINT32_MAX` → comportamento coberto na Tarefa 1.
2. **Virada de meia-noite no `phoneStepsTake`:** `pet.phoneSteps(movil)` chama `addSteps(0)` antes de comparar `movil > pet.stepsToday`, reiniciando `stepsToday` se mudou o dia. Medir `delta = pet.stepsTotal - prevTotal` em vez de ler `stepsToday` garante contagem monotônica exata dos passos novos sem duplicar nem perder delta na meia-noite → coberto na Tarefa 2.
3. **Isolamento total entre Revanche, Rotas e Ginásios:** com `gEnergy.routes.cur == 0` ou `pet.gymTriedToday(r, k) == true`, a revanche ainda deve estar liberada usando a carga de 500 passos, sem tocar `gEnergy.routes`, `gIdle.trail`, `gRouteProg`, `pet.energy`, `pet.gymTry`, `pet.winGym`, `rewardOnGymWin`, `ITEM_EGG_RARE`, `mealKind` ou `battleKit` → coberto na Tarefa 3 e verificado na Tarefa 4.
4. **Falha ao gravar `vsSave()` e cancelamento na escolha de time (`GY_TEAM`):** ao consumir a carga para revanche, guardar `VsState snap = gVs;` antes de `vsConsumeCharge(gVs)` e restaurar `gVs = snap;` se `vsSave()` retornar `false`; cancelar em `GY_TEAM` (deslizar para voltar) antes de tocar "COME\207AR" limpa `gyRematch = false` sem gastar carga → coberto na Tarefa 3.
5. **Save antigo sem `"vs"` e equilíbrio econômico/dificuldade:** save anterior sem a chave `"tpidle"/"vs"` ou `RESTORE` antigo migra uma única vez preservando `"st"`, `"rp"`, `"rt"`, `"en"` e dados do pet; na economia (`econ_week` Regular com `6+6+2` revanches/dia e 5.000 passos), `VS_DAILY_PTS_CAP = 10` deve manter Kanto/Johto/Sinnoh dentro de **44–99 pts/dia**, e os 5 níveis crescentes devem produzir queda monotônica nas taxas de vitória → cobertos nas Tarefas 1 e 4.

---

### Tarefa 1: Lógica pura e blob NVS versionado (`vs_seeker.h` + TDD)

**Arquivos:**
- Criar: `vs_seeker.h`
- Criar: `test/test_vs_seeker.cpp`
- Alterar: `test/Makefile` (~L12–L14)

**Contratos:**
- Consome: `regions.h` (`REGION_COUNT = 9`), `gym.h` (`GYMS_PER_REGION = 8`), `<stdint.h>`, `<stddef.h>`, `<string.h>`.
- Entrega:
  - Constantes: `VS_VER = 1`, `VS_STEPS_NEEDED = 500`, `VS_MAX_LEVEL = 5`, `VS_DAILY_PTS_CAP = 10`, `VS_DAILY_XP_CAP = 3`, `VS_GYMS_TOTAL = REGION_COUNT * GYMS_PER_REGION` (`72`), `VS_GYM_WIN_BYTES = (VS_GYMS_TOTAL + 1) / 2` (`36`), `VS_ROUTE_WIN_BYTES = (REGION_COUNT + 1) / 2` (`5`), `VS_NVS_NS[] = "tpidle"`, `VS_NVS_KEY[] = "vs"`.
  - Tabelas `VS_ROUTE_LV_DELTA[5] = {0, 2, 4, 6, 8}`, `VS_ROUTE_GENES[5] = {100, 104, 108, 112, 116}`, `VS_GYM_LV_DELTA[5] = {1, 3, 5, 7, 9}`.
  - Struct `VsState` de exatos `56` bytes sem padding oculto (`static_assert(sizeof(VsState) == 56)`):
    - `uint8_t ver, charge, ptsToday, xpFightsToday;`
    - `uint16_t steps, routeBeatMask;`
    - `uint32_t day;`
    - `uint8_t gymWins[VS_GYM_WIN_BYTES];` (36 B: 2 nibbles `0..5` por byte para os 72 líderes `9 × 8`)
    - `uint8_t routeWins[VS_ROUTE_WIN_BYTES];` (5 B: 2 nibbles `0..5` por byte para as 9 regiões; nibble superior do último byte = `0`)
    - `uint8_t pad[3];` (sempre `0`; total `12 + 36 + 5 + 3 = 56` bytes)
  - Funções `static inline`:
    - `vsDefaults(VsState& st)`
    - `vsValid(const VsState& st) -> bool`
    - `vsLoadBlob(VsState& out, const void* buf, size_t len, bool* migrated = nullptr) -> bool`
    - `vsSaveBlob(const VsState& in, void* buf, size_t cap) -> size_t`
    - `vsRollDay(VsState& st, uint32_t nowEpoch)`
    - `vsReady(const VsState& st) -> bool`
    - `vsStepsLeft(const VsState& st) -> uint16_t`
    - `vsAddSteps(VsState& st, uint32_t delta) -> bool` (devolve `true` apenas se transitou de `charge == 0` para `charge == 1`)
    - `vsConsumeCharge(VsState& st) -> bool`
    - `vsMarkRouteBeat(VsState& st, uint8_t region) -> bool` (devolve `true` se o bit mudou `0 -> 1`)
    - `vsRouteUnlocked(const VsState& st, uint8_t region, bool hasTrailOrBadgeProgress) -> bool`
    - `vsGymWins(const VsState& st, uint8_t region, uint8_t gym) -> uint8_t` (`0..5`)
    - `vsRouteWins(const VsState& st, uint8_t region) -> uint8_t` (`0..5`)
    - `vsNextTier(uint8_t wins) -> uint8_t` (`wins < 5 ? wins + 1 : 5`, intervalo `1..5`)
    - `vsRouteFoeLevel(uint8_t teamAvg, uint8_t tier) -> uint8_t` (`clamp(teamAvg + VS_ROUTE_LV_DELTA[tier - 1], 1, 100)`)
    - `vsRouteFoeGenes(uint8_t tier) -> uint8_t` (`VS_ROUTE_GENES[tier - 1]`)
    - `vsRouteFoeTrain(uint8_t teamAvgTr, uint8_t tier) -> uint8_t` (`min(100, teamAvgTr + (tier - 1) * 5)`)
    - `vsGymFoeLevel(uint8_t baseGymFoeLv, uint8_t tier) -> uint8_t` (`clamp(baseGymFoeLv + VS_GYM_LV_DELTA[tier - 1], 1, 100)`)
    - `vsGymFoeTrain(uint8_t baseTr, uint8_t tier) -> uint8_t` (`min(100, baseTr + tier * 4)`)
    - `vsRawPoints(bool isLeader, uint8_t tier) -> uint8_t` (`isLeader ? (4 + tier) : (2 + tier)`)
    - `vsApplyResult(VsState& st, bool isLeader, uint8_t region, uint8_t gym, bool won, uint32_t nowEpoch, uint8_t* ptsOut = nullptr, bool* xpAllowedOut = nullptr, uint8_t* tierFoughtOut = nullptr) -> bool`

**Verificação:** TDD (lógica pura e migração NVS).

- [ ] **Passo 1: Escrever o teste que falha (`test/test_vs_seeker.cpp`)** — adicionar `test_vs_seeker.cpp` em `test/Makefile` (`SOURCES`) com 8 testes declarando exatamente:
  1. `defaults_e_recarga_500_passos`: `vsDefaults` gera `charge == 0, steps == 0, ptsToday == 0, xpFightsToday == 0`; `+499` passos devolve `false` e `vsStepsLeft == 1`; `+1` devolve `true`, `vsReady == true`, `vsStepsLeft == 0`; `+100` enquanto pronta devolve `false`.
  2. `trava_1_carga_em_salto_5000_passos_e_overflow`: `+5000` em estado vazio devolve `true` e fixa `charge == 1, steps == 500` (nunca `charge > 1`, nunca guarda `4500` de troco); `vsConsumeCharge` devolve `true` e zera `charge == 0, steps == 0` (`vsStepsLeft == 500`); nova chamada com `UINT32_MAX` carrega apenas 1 carga (`charge == 1, steps == 500`) sem overflow.
  3. `cinco_niveis_crescentes_lider_e_rota`: antes de vencer, `vsGymWins == 0`, `vsNextTier == 1`; derrota (`won == false`) mantém `wins == 0`; 6 vitórias seguidas sobre líder `(2, 5)` elevam `vsGymWins` de `0 -> 1 -> 2 -> 3 -> 4 -> 5 -> 5` e `tierFoughtOut` de `1 -> 2 -> 3 -> 4 -> 5 -> 5` sem alterar `(2, 4)` nem `(3, 5)`; o mesmo ciclo para rota regional `(region = 4)`.
  4. `tetos_diarios_pontos_xp_e_virada_de_dia`: no mesmo dia `T0`, 3 vitórias de líder (tiers 1..3 -> brutos `5, 6, 7`) pagam `ptsOut = 5, 5, 0` (teto `ptsToday == 10`) e `xpAllowedOut = true, true, true`; a 4ª vitória no mesmo dia devolve `ptsOut = 0, xpAllowedOut = false`, mas ainda sobe `wins` para `4`; ao avançar `T0 + 86400`, `vsRollDay`/`vsApplyResult` zera `ptsToday` e `xpFightsToday` mantendo `wins == 4`, `charge` e `steps`.
  5. `escalonamento_nivel_genes_treino_monotonico`: valida para `tier = 1..5` crescimento monotônico de `vsRouteFoeLevel`, `vsRouteFoeGenes`, `vsRouteFoeTrain`, `vsGymFoeLevel` e `vsGymFoeTrain`, incluindo saturação em `100` quando a base é `96`.
  6. `desbloqueio_rota_e_mascara`: `vsRouteUnlocked(st, 3, false) == false`; `vsRouteUnlocked(st, 3, true) == true`; `vsMarkRouteBeat(st, 3)` devolve `true` na 1ª vez e `false` na repetição, ativando `vsRouteUnlocked(st, 3, false) == true` sem afetar outras regiões.
  7. `serializacao_e_validacao_blob_56b`: `vsSaveBlob` grava `56` bytes; `vsLoadBlob` reconstitui exatamente; rejeita devolvendo `false` + defaults (`*migrated == true`) para tamanho diferente (`55`), `ver != 1`, `charge > 1`, `charge == 1 && steps != 500`, `steps >= 500` quando `charge == 0`, nibble de `gymWins` ou `routeWins > 5`, bit fora de `0..8` em `routeBeatMask`, ou `pad[] != 0`.
  8. `migracao_save_antigo_nvs_sem_chave_vs`: usa `Preferences` (`shim/Preferences.h`) populando `"tpidle"` com blobs sentinelas `"st"` (36 B) e `"en"` (20 B) sem chave `"vs"`; lê `"vs"` ausente -> `vsLoadBlob(..., &migrated)` retorna `false` e `migrated == true` com defaults limpos; grava `"vs"` (56 B) e confirma que `"st"` e `"en"` continuam intactos byte a byte.
- [ ] **Passo 2: Rodar o teste e confirmar a falha** — comando:
  `& "C:\msys64\ucrt64\bin\g++.exe" -std=c++17 -O1 -g -Wall -Wextra -I test/shim test/main.cpp test/shim/shim.cpp test/test_vs_seeker.cpp -o test/build/probe_vs.exe`
  · esperado: falha de compilação porque `vs_seeker.h` ainda não existe (`No such file or directory`).
- [ ] **Passo 3: Implementar `vs_seeker.h`** — criar `vs_seeker.h` com `VsState`, constantes, validações de nibble/bits/padding, helpers de escalonamento e persistência de blob, compilando sem nenhum warning sob `-Wall -Wextra`. Remover `test/build/probe_vs.exe` após teste.
- [ ] **Passo 4: Rodar os testes unitários e a suíte afetada** — comando:
  `& "C:\Program Files\Git\bin\bash.exe" -c "export PATH=/ucrt64/bin:\$PATH; cd test && make FILTER=vs_seeker && ../test/win_tests.sh"` (ou rodar `bash test/win_tests.sh` e inspecionar `test/build/win_run.log`)
  · esperado: `vs_seeker` **8/8 passando** (`0` avisos) e `test/build/win_run.log` com **0 falhas novas** além da pré-existente `battle_replay.every_hit_names_a_move_the_actor_knows`.

---

### Tarefa 2: Persistência NVS (`vs_seeker.ino`) e ligação das fontes de passos (`TamaPoke.ino`, `idle.ino`, `console.ino`)

**Arquivos:**
- Criar: `vs_seeker.ino`
- Alterar: `TamaPoke.ino` (~L55, L346, L850–L854, L907–L913)
- Alterar: `idle.ino` (~L262–L289, L336–L340)
- Alterar: `console.ino` (~L390–L395)

**Contratos:**
- Consome: `vs_seeker.h` (Tarefa 1), `energy.h` (`energyClockNow()`), `pet.h` (`Pet::stepsTotal`, `Pet::badgeCount`), `idle_battle.h` (`trailNode`, `trailLap`, `gIdle`, `gRouteProg`, `routeAt`, `routeIsLegacy`).
- Entrega:
  - Global em `TamaPoke.ino`: `VsState gVs = {};`
  - Funções não-`static` em `vs_seeker.ino` (SEM parâmetros default, para compatibilidade com `sim/gen_sketch.py` e `arduino-cli`):
    - `bool vsSave()`
    - `void vsBoot()`
    - `void vsOnSteps(uint32_t delta, bool saveNow)`
    - `void vsLoopFlush()`
    - `bool vsRegionUnlocked(uint8_t region)`
    - `void vsConsole(const String &line)`

**Verificação:** Checagem prática (integração NVS, sensores e simulador SDL).

- [ ] **Passo 1: Critério observável** — ambos acelerômetro (`stepper.take()`) e sync do iPhone (`phoneStepsTake`) alimentam `vsOnSteps`, usando delta monotônico de `pet.stepsTotal` no sync do iPhone; atingir 500 passos persiste imediatamente em NVS `"tpidle"/"vs"`; `idleBoot()` migra save antigo uma única vez sem tocar `"st"`, `"rp"`, `"rt"`, `"en"`; comando serial `VS`, `VS STEPS n` e `VS RESET` respondem terminando com `DONE`.
- [ ] **Passo 2: Aplicar a mudança** —
  1. Em `TamaPoke.ino`: adicionar `#include "vs_seeker.h"` após `#include "energy.h"`; declarar `VsState gVs = {};` após `gEnergy`; no bloco `phoneStepsTake(movil)` (~L850) ler `const uint32_t prevTotal = pet.stepsTotal;` antes de `pet.phoneSteps(movil);` e chamar `vsOnSteps(pet.stepsTotal - prevTotal, true);`; no bloco do IMU (~L911) trocar `pet.addSteps(stepper.take());` por `const uint32_t acc = stepper.take(); pet.addSteps(acc); vsOnSteps(acc, false);`.
  2. Em `vs_seeker.ino`: implementar `vsSave()` (escreve blob `VsState` em `"tpidle"/"vs"`, zera `vsDirty`, devolve `false` se `putBytes` falhar), `vsBoot()` (lê `"tpidle"/"vs"` via `vsLoadBlob` e se `migrated`, chama `vsSave()`), `vsOnSteps(uint32_t delta, bool saveNow)` (chama `vsRollDay(gVs, energyClockNow())` se relógio disponível + `vsAddSteps(gVs, delta)`, marca `vsDirty = true`, chama `vsSave()` se `becameReady || saveNow`), `vsLoopFlush()` (salva se `vsDirty` durante repouso/atenuado/dormindo em `idleLoop()`), `vsRegionUnlocked(uint8_t r)` (checa `vsRouteUnlocked(gVs, r, trailNode(gIdle, r) > 0 || trailLap(gIdle, r) > 0 || pet.badgeCount(r) > 0 || extraBeat)`, onde `extraBeat` percorre `routeAt(r, b, k)` com `!routeIsLegacy(d->id)` verificando `gRouteProg.trail[d->id - ROUTE_ID_EXTRA] != 0`) e `vsConsole(const String &line)` (`VS`, `VS STEPS <n>`, `VS RESET`).
  3. Em `idle.ino`: chamar `vsBoot();` dentro de `idleBoot()` logo após `energyLoad()` e `vsLoopFlush();` no bloco de escrita preguiçosa de `idleLoop()`.
  4. Em `console.ino`: rotear `line == "VS" || line.startsWith("VS ")` para `vsConsole(line);`.
- [ ] **Passo 3: Verificar na prática** — compilar o simulador SDL (`$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"; cmake --build sim/build`) e rodar `tamapoke_sim.exe --headless --cmd "WAKE;DEMO;VS;VS STEPS 250;VS;VS STEPS 5000;VS;QUIT"`; esperado: compilação com **0 erros e 0 avisos**, saída serial mostrando transição `0/500 -> 250/500 (pronta=0) -> 500/500 (pronta=1)` sem acumular múltiplas cargas.

---

### Tarefa 3: Textos PT-BR CP437 + UI e batalha de revanche (`i18n.*`, `routes.ino`, `gyms.ino`, `gyms_battle.ino`)

**Arquivos:**
- Alterar: `i18n.h` (~L324–L326)
- Alterar: `i18n.cpp` (~L842–L845)
- Alterar: `test/test_i18n.cpp` (~L56–L65)
- Alterar: `routes.ino` (~L147–L278, L332–L436)
- Alterar: `gyms.ino` (~L10–L30, L157–L213, L241–L325, L541–L639, L680–L711)
- Alterar: `gyms_battle.ino` (~L12–L32, L94–L154, L237–L266)

**Contratos:**
- Consome: `vs_seeker.h` (Tarefa 1) e `gVs`, `vsSave()`, `vsRegionUnlocked(uint8_t)` (Tarefa 2), além de `gyms_vfx.ino` / `battle_vfx.h` já existentes para o replay FireRed.
- Entrega: 14 strings PT-BR CP437 validadas por `test_i18n.cpp`, barra/botão e fluxo de revanche de treinador de rota (`routeRematch`) em `routes.ino`, selo + tags `R1..R5` + 2º botão e fluxo de revanche de líder vencido (`gyRematch`) em `gyms.ino` + `gyms_battle.ino`.

**Verificação:** Checagem prática (`test_i18n` + suíte PC + build SDL sem avisos).

- [ ] **Passo 1: Critério observável** —
  1. `i18n` + `test_i18n.cpp` passam 100% em UTF-8 guard, não-vazio e assinatura de formatos `EXPECTED[]` para as 14 chaves:
     - `S_VS_READY_FMT` → `"REVANCHE! Nv.%u/5 (0 en)"` (`%u`)
     - `S_VS_CHARGE_FMT` → `"Buscador %u/500 (Nv.%u/5)"` (`%u,%u`)
     - `S_VS_NEED_STEPS_FMT` → `"Faltam %u passos"` (`%u`)
     - `S_VS_LIST_READY` → `"Buscador pronto! Toque um l\241der vencido"`
     - `S_VS_LIST_CHARGE_FMT` → `"Buscador: %u/500 passos"` (`%u`)
     - `S_VS_RT_LIST_READY` → `"Buscador pronto! Abra uma regiao"`
     - `S_VS_ROUTE_LOCKED` → `"Ven\207a uma luta nesta regiao antes"`
     - `S_VS_GYM_BTN_FMT` → `"REVANCHE PASSOS Nv.%u/5"` (`%u`)
     - `S_VS_GYM_SUB_READY` → `"0 en  Nao gasta intento di\240rio"`
     - `S_VS_END_WON_FMT` → `"Revanche Nv.%u vencida!"` (`%u`)
     - `S_VS_END_LOST_FMT` → `"Revanche Nv.%u perdida"` (`%u`)
     - `S_VS_DAILY_CAP` → `"Limite di\240rio de pontos"`
     - `S_VS_SAVE_ERR` → `"Erro ao salvar buscador"`
     - `S_VS_TAG_FMT` → `"R%u"` (`%u`)
  2. Em **Rotas (`routes.ino`)**:
     - Em `routeFight()`: ao vencer (`f.won`), chamar `vsMarkRouteBeat(gVs, region)` e `vsSave()`.
     - Em `renderRouteList()`: exibir barra/botão do Buscador em `x=UI_M, y=408, w=UI_TEXT_W, h=36` (verde quando `vsReady(gVs)` e `vsRegionUnlocked(r)`, cinza caso contrário) mostrando `S_VS_READY_FMT` ou `S_VS_CHARGE_FMT`; reposicionar `S_EN_ROUTE_COST_FMT` + `S_RT_SUB_HINT` em `y=450` (lado esquerdo/direito ou linhas em `size 1`) para zero sobreposição. Em `routesTap()`: se tocar na barra (`y=408..444`), chamar `routeRematch((uint8_t)routeSub)`.
     - Em `renderRoutes()`: exibir selo compacto em `y=418..440` (`S_VS_LIST_CHARGE_FMT` / `S_VS_RT_LIST_READY`, ajustando largura quando `routesPages() > 1` para conviver com `"1/2"` à direita).
     - `routeRematch(uint8_t region)`: valida `routesBlocked()`, `vsRegionUnlocked(region)` (se falso, toast `S_VS_ROUTE_LOCKED`), `vsReady(gVs)` (se falso, toast `S_VS_NEED_STEPS_FMT` com `vsStepsLeft(gVs)`). Faz snapshot `VsState vsSnap = gVs`, consome carga (`vsConsumeCharge`) e chama `vsSave()` (em falha restaura `vsSnap` e toast `S_VS_SAVE_ERR`). Monta adversário com `idleTrainer(region, ...)` + nível `vsRouteFoeLevel(routeAvgLv, tier)`, genes `vsRouteFoeGenes(tier)`, treino `vsRouteFoeTrain(avgTr, tier)`, roda `battleGymInit`/`battleRun` **sem** gastar `gEnergy.routes`, `mealKind`, `battleKit`, `gIdle.trail` ou `gRouteProg` e **sem** recrutar selvagem. Aplica `vsApplyResult(gVs, false, region, 0, won, now, &pts, &xpOk, &tier)` + `vsSave()`, concede `pts` e XP (somente se `xpOk`, preenchendo `gyXp*` quando houver), zera `gyRouteTrain`, `gyRouteRecruit`, `gyRouteItem*` e abre `gymBattleBegin(nullptr)` (replay padrão com VFX FireRed).
  3. Em **Ginásios (`gyms.ino` + `gyms_battle.ino`)**:
     - Declarar em `gyms.ino` `static bool gyRematch = false; static uint8_t gyRematchTier = 1; static bool gyRematchPtsCap = false; static uint8_t gyRematchFoeLv = 0;`.
     - Em `renderGymList()`: exibir pílula do Buscador em `y=336..376` (`S_VS_LIST_READY` / `S_VS_LIST_CHARGE_FMT`) e nos cards vencidos (`won && vsGymWins(gVs, gyRegion, k) > 0`) mostrar tag `R<n>` (`S_VS_TAG_FMT`) alinhada à direita do card.
     - Em `renderGymDetail()`: quando `won && !gyPractice`, desenhar 2º botão em `GY_VS_Y = 384, GY_VS_H = 46` (`S_VS_GYM_BTN_FMT` com `vsNextTier(vsGymWins(gVs, gyRegion, gySel))`), ativo quando `vsGymBlocked() == nullptr` (mesma checagem de `sportsBlocked()`, região aberta, `hasBadge`, `farmCount() >= 2` e `vsReady(gVs)`, **sem** bloquear por `pet.gymTriedToday`), e subtítulo em `y=438` (`S_VS_GYM_SUB_READY` ou razão de bloqueio / `S_VS_LIST_CHARGE_FMT`).
     - Em `gymDetailTap()`: toque no 1º botão garante `gyRematch = false;` antes de `openTeam()`; toque no 2º botão (`won && !gyPractice`) valida `vsGymBlocked()` e abre `openTeam()` com `gyRematch = true;`. Deslizar/voltar de `GY_TEAM` ou `closeGyms()` limpa `gyRematch = false;`.
     - Em `gymStartAttempt()`: quando `gyRematch`, faz snapshot de `gVs`, chama `vsConsumeCharge(gVs)` + `vsSave()` (com rollback e toast `S_VS_SAVE_ERR` em falha) e **nunca** chama `pet.startGym`.
     - Em `beginGymBattle()`: quando `gyRematch`, deixar `teamA[0].kit = 0;` (não chama `pet.takeBattleKit()`).
     - Em `startGymBattle()`: quando `gyRematch`, calcula `gyRematchTier = vsNextTier(vsGymWins(gVs, gyRegion, gySel));`, ajusta `foeLv = vsGymFoeLevel(baseLv, gyRematchTier)` (com `baseLv = menuGymFoeLevel(avg, gySel, gyRegion)`), guarda `gyRematchFoeLv = foeLv;`, monta os 3 `rivals[i]` com `menuGymRival(..., foeLv)` e eleva `trAtk = trDef = trSpe = vsGymFoeTrain(rivals[i].trAtk, gyRematchTier)`, sem chamar `mealTake()` nem consumir `pet.mealKind`.
     - Em `gymBattleResultTap()` / `gymGiveXp()` / `finishGym()` / `renderGymEnd()`: quando `gyRematch`, `gymBattleResultTap()` chama `vsApplyResult(gVs, true, gyRegion, gySel, won, energyClockNow(), &pts, &xpOk, &tier)` + `vsSave()`, concede `pts` (se `pts > 0`, senão marca `gyRematchPtsCap = won && pts == 0`), dá XP via `xpFightPool(gyRematchFoeLv, won, XPK_GYM)` somente se `xpOk` (sem chamar `battleReward`, `ITEM_EGG_RARE`, `pet.winGym`, `rewardOnGymWin` nem `pet.sportsDone`), e `renderGymEnd()` exibe título `S_VS_END_WON_FMT` / `S_VS_END_LOST_FMT`, `S_VS_DAILY_CAP` quando aplicável, pontos e XP. Limpa `gyRematch = false` ao sair de `GY_END`.
- [ ] **Passo 2: Aplicar a mudança** — implementar as edições nos 6 arquivos conforme contrato acima.
- [ ] **Passo 3: Verificar na prática** —
  - Rodar `test_i18n` e suíte C++ PC via `"C:\Program Files\Git\bin\bash.exe" test/win_tests.sh` + ler `test/build/win_run.log` · esperado: `test_i18n` 100% verde e `0` regressões na suíte PC.
  - Compilar simulador SDL (`$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"; cmake --build sim/build`) · esperado: `0` erros e `0` avisos.

---

### Tarefa 4: Simulações (`econ_week` + `sim_vs_seeker`), capturas SDL, build ESP32-S3 e `PLACA-FASE11-B.md`

**Arquivos:**
- Alterar: `test/econ_week.cpp` (~L6–L124) e `test/Makefile` (alvo `sim_vs`)
- Criar: `test/sim_vs_seeker.cpp`
- Criar: `sim/scripts/vs-seeker-11b.txt` e capturas PNG em `docs/battle/img/vs-seeker-11b/`
- Criar: `docs/battle/PLACA-FASE11-B.md`
- Alterar: `docs/battle/fase11/F11-B-REVANCHE-PASSOS.md` e `docs/battle/ROADMAP-FASE11.md` (marcar subfases `F11-B.1..B.4`, deixando `CP2` para confirmação do dono)

**Contratos:**
- Consome: `vs_seeker.h`, `vs_seeker.ino`, `routes.ino`, `gyms.ino`, `gyms_battle.ino` (Tarefas 1–3) e `tools/sdcard/mons/vfx.bin` (F11-A).
- Entrega: números reais de `econ_week` (44–99 pts/dia no Regular), taxas de vitória nos 5 níveis, 5 capturas 480×480 verificadas visualmente, build ESP32-S3 (`< 80%` flash, `0` avisos nos arquivos tocados) e `docs/battle/PLACA-FASE11-B.md`.

**Verificação:** Checagem prática (simulações, renderização SDL, inspeção de imagens e compilação ESP32-S3).

- [ ] **Passo 1: Critério observável** —
  - `econ_week -1 6 6 2` mantém Kanto Nv25, Johto Nv40 e Sinnoh Nv60 dentro de **44–99 pts/dia** (e `econ_week -1 6 6` sem 4º arg continua idêntico ao padrão).
  - `sim_vs_seeker` mostra queda monotônica da taxa de vitória do Nível 1 ao Nível 5 para treinadores de rota e líderes vencidos; se os deltas precisarem calibração, ajustar apenas `VS_ROUTE_LV_DELTA` / `VS_GYM_LV_DELTA` / `VS_ROUTE_GENES` em `vs_seeker.h` e revalidar a Tarefa 1.
  - 5 PNGs 480×480 gerados sem texto cortado nem sobreposição e inspecionados com `read_file`:
    1. `01-rotas-carregando.png` (240/500 passos na tela de Rotas)
    2. `02-rotas-pronto.png` (500/500 passos após `VS STEPS 5000`, pronto com `0 en`)
    3. `03-revanche-rota-replay.png` (replay com VFX FireRed preservando energia de Rotas)
    4. `04-ginasio-revanche-btn.png` (ficha de líder já vencido + tentado hoje, com 2º botão ativo)
    5. `05-revanche-lider-fim.png` (resultado da revanche de líder sem gastar intento diário)
  - Build ESP32-S3 compila com exit `0`, flash `< 80%` e `0` avisos em `vs_seeker.h`, `vs_seeker.ino`, `TamaPoke.ino`, `idle.ino`, `console.ino`, `routes.ino`, `gyms.ino`, `gyms_battle.ino`, `i18n.h`, `i18n.cpp`.
- [ ] **Passo 2: Aplicar e rodar simulações, script SDL e build ESP32-S3** —
  - Compilar e executar `econ_week` (`0` e `2` revanches/dia em Casual `0 3`, Regular `6 6`, Intenso `12 12`) e `sim_vs_seeker`.
  - Criar `sim/scripts/vs-seeker-11b.txt` em PT-BR puro (sem `LANG`, pois após F10-J existe apenas PT-BR) e executar `.\sim\build\tamapoke_sim.exe --headless --reset --seed 42 --shots docs/battle/img/vs-seeker-11b --script sim/scripts/vs-seeker-11b.txt` com `C:\msys64\ucrt64\bin` no `PATH` (sem pipe para `Select-Object -First`) e ler as 5 imagens geradas.
  - Executar `& "C:\Program Files\Arduino CLI\arduino-cli.exe" compile --warnings=all --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB --build-path build .` e coletar tamanho exato de flash/RAM e lista de avisos.
- [ ] **Passo 3: Documentar e submeter ao dono** — gravar `docs/battle/PLACA-FASE11-B.md` com todos os números medidos, atualizar `F11-B.1..B.4` `[x]` em `F11-B-REVANCHE-PASSOS.md` (mantendo o aceite `CP2` para revisão do dono) e apresentar as capturas ao dono no chat (não commitar nem gravar em `COM7` antes da aprovação do usuário).
