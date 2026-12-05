# 8.14 — Chefes com fases: os 9 campeões (2026-12-05)

Fatia 8.14 do [roadmap da Fase 8](ROADMAP-FASE8.md), decisão D10 do [questionário](../questionario/2026-12-04-fase8.md): só os 9 campeões da Copa mudam de fase na metade da vida. Quando o HP do "campeão" cai **abaixo de 50 %** pela primeira vez, ele entra na **fase 2** e ganha um efeito de identidade (golpe único, etapas, cura, clima ou terreno). Só reaproveita efeitos que já existiam (etapas `stage[]`, cura `battleHeal`, clima `BW_*`, terrenos da 8.13, golpes da tabela `BMOVES`); não há mecânica nova de dano. Ginásios, Elite, Rotas e a Copa até a luta do campeão **não mudam** (nem resultado, nem `rng`).

## 1. Quem é o "campeão" de um time: o ás

Cada luta de campeão é 3v3 simultâneo (ninguém troca). O "campeão" vigiado é o **ás do time**: o membro de **maior soma de stats base** (a mesma regra que `gym_plans.monta_liga` já usava para a baga de cura da 7.13; a igual soma, o que sai antes no time). É determinístico, não depende de nível nem de posição, e o gerador grava o **puesto** (0..2) do ás depois do reordenamento do time (o 3º fica atrás).

Entra uma vez por luta: `phaseDone` impede repetir (mesmo que o ás cure por cima dos 50 % e volte a cair). **Não dispara** se o ás cai de uma vez (HP 0 no mesmo golpe), se cruza exatamente 50 % (`hp*2 == maxHp`: tem de ser "abaixo") nem por outros puestos do campeão. Dispara por golpe **ou** por dano de veneno/queimadura. Vale antes da baga de cura (a baga cura 50 % ao chegar a ≤ 50 %; a fase vem primeiro).

## 2. A fase de cada um dos 9 (`tools/gym_plans.py: CAMPEON_FASES`)

| Região | Campeão | Ás (puesto) | Fase 2 | Ideia |
|---|---|---|---|---|
| 0 Kanto | Blue | Arcanine #59 (frente 2) | +1 Atq, +1 Vel | rival que acelera |
| 1 Johto | Lance | Dragonite #149 (frente 2) | Investida do Dragao (Dragon Rush, 100) → **Ascensao do Dragao** (Dragon Ascent, Voador 120, STAB) | golpe único |
| 2 Hoenn | Steven | Metagross #376 (frente 2) | cura 15 %, +1 Atq, +1 Def, +1 DefEsp | "mega" de Aço |
| 3 Sinnoh | Cynthia | Garchomp #445 (frente 2) | Garra de Dragao (80) → **Terremoto** (Earthquake, Terra 100, STAB), +1 Vel | troca de estilo |
| 4 Unova | Alder | Volcarona #637 (frente 2) | +1 AtqEsp, +1 DefEsp, +1 Vel | Danca das Borboletas |
| 5 Kalos | Diantha | Goodra #706 (atrás) | **Terreno Psiquico** (5 turnos) + cura 20 % | campo sereno |
| 6 Alola | Kukui | Empoleon #395 (frente 1) | +1 AtqEsp | poder Z |
| 7 Galar | Leon | Dragapult #887 (atrás) | cura 30 %, +1 Atq | Dynamax |
| 8 Paldea | Geeta | Kingambit #983 (frente 1) | Corte Noturno (70) → **Jogo Sujo** (Foul Play, Sombrio 95, STAB), +1 Atq | troca de estilo |

Detalhes da regra do golpe único (`battlePhaseCheck`): o golpe `from` do plano é trocado por `to`; se o ás ainda não o leva (nível baixo: o plano só entra com o que a espécie já aprende), troca o **golpe de dano mais fraco** que ele tenha, nunca um de estado nem duplica um que já leve. Etapas: `+n` com teto +2 (`battleStage`), um `BE_STAGE` por estatística que muda. Clima/terreno usam o mesmo caminho dos golpes (`wxT`/`terrainT` = 5, `BE_WEATHER`/`BE_TERRAIN`, fim por `BE_TIMER_END`). A tabela aceita clima (`wx`), mas **nenhum campeão o usa**: o sol de Alder (primeira versão) piorava o equilíbrio de Unova Nv50 tr60 para 39,58 % (o teto é 40) e favorecia os times de fogo do jogador, então Alder passou a Danca das Borboletas. Outras versões descartadas: Kukui com +2 AtqEsp derrubava Alola Nv30 tr40 a **5,6 %** (< 12 %), e Steven só com +1 Atq/+1 Def não mudava o resultado (a luta termina com o ás logo depois); a cura de 15 % e +1 DefEsp o fizeram contar.

Dados no gerador e no jogo: `tools/gen_gyms.py` emite `CHAMPION_PHASES[9]` em `gyms_plans.h` (struct `ChampionPhase { slot, from, to, heal, wx, terrain, stage[5] }`, 11 B por campeão, **99 B de flash**) e o mesmo em `tools/gyms_plans.json` (campo `phase` dos 9 campeões). O formato de `RivalMon` **não mudou** (`RIVAL_PLANS` continua com 2457 B e os `static_assert`/testes de tamanho passam); os 117 líderes carregam como antes.

## 3. Motor, evento, replay e texto

- `BattleState` ganhou `uint8_t phase, phaseSlot, phaseDone, phaseTurn` (`sizeof(BattleState)` **300 → 304 B**, sem relleno; `BattleMon` continua **46 B**). `phase = 0` = nenhuma: nada muda, não gasta `rng`.
- `battleGymInit(..., rivalMoves, int champion = -1)`: a luta da Copa contra o campeão (`lgMember == 4`) passa a região (0..8); `battlePhaseArm` aponta o ás (`3 + CHAMPION_PHASES[r].slot`). Qualquer outro valor deixa tudo como antes.
- `battlePhaseCheck(s, log, slot)` roda no fim de `battleAttackAt` (alvo ainda em pé) e depois de `battleStatusTick` no fim do turno. **Não gasta `rng`.** A IA do campeão é a mesma de sempre (7.4): só mudam atributos/golpes/efeito.
- **Evento:** `BE_PHASE` entra no **fim** do enum `BE_*` (depois de `BE_TERRAIN`). Formato de 4 bytes `{turn, actor | NO_SLOT<<4, BE_PHASE, value}` com `actor` = puesto do ás (3..5) e `value` = **índice do campeão/região (0..8)**. Vem logo depois do evento do golpe (ou do dano de status) que o baixou; o que ele ganha sai como `BE_HEAL`, `BE_STAGE`, `BE_WEATHER`/`BE_TERRAIN` em seguida. `sizeof(BattleEvent) == 4`.
- **Replay:** `replayActionEnd` inclui `BE_PHASE` (pendura-se na ação que o causou: **não cria ação nova**, `replayCountActions` não muda). `replayApply` não precisa de caso novo: HP, etapas, clima e terreno vêm dos eventos que já existiam.
- **Texto (`gyms_battle.ino`, `i18n.h/.cpp`, ASCII):** a ação onde a fase entra mostra a linha normal do golpe e **duas pastilhas escuras** embaixo: o aviso e a frase do campeão. Chaves: `S_REPLAY_PHASE` e `S_PHASE_KANTO`…`S_PHASE_PALDEA` (9, na ordem das regiões = `value`).

| Campeão | EN | PT |
|---|---|---|
| aviso | `{1} enters phase 2!` | `{1} entrou na fase 2!` |
| Blue | Time to speed up. Keep up! | Hora de acelerar. Me acompanhe! |
| Lance | Dragon Ascent! The sky is mine! | Ascensao do Dragao! O ceu e meu! |
| Steven | Mega power! Hard as steel! | Mega poder! Duro como o aco! |
| Cynthia | Feel the earth shake! | Sinta a terra tremer! |
| Alder | Quiver Dance! Feel the heat! | Danca das Borboletas! Sinta o calor! |
| Diantha | Calm mind, calm field. | Mente calma, campo calmo. |
| Kukui | Z-Power surges! | O poder Z cresce! |
| Leon | Dynamax! A champion never falls! | Dinamax! Campeao nao cai! |
| Geeta | I changed my style. Take this! | Mudei de estilo. Aguente! |

- **Console:** `GYMBATTLE r k [m]` aceita o membro da liga (`GYMBATTLE 0 8 4` = o campeão de Kanto; antes `k = 8` caía sempre no 1º da Elite); com `BATFORCE` imprime `fase accion=N/M campeon=r puesto=p turno=t`.

### Custo do `BattleLog` (≤ 2048 B, `BATTLE_LOG_MAX = 511`)

| Medida | 8.13 | 8.14 |
|---|---|---|
| `battle.diez_mil_batallas` (golpe padrão) | 134 / 511 | **134 / 511** |
| 1000 lutas 3v3 com itens/bayas/clima/recarga | 127 / 511 | **127 / 511** |
| 1000 lutas com terrenos forçados | 288 / 511 | **288 / 511** |
| Lutas do campeão (10 equipes × 6 níveis × 300 sementes, 9 regiões), com fase | — | **108 / 511** (a fase soma 2 a 9 eventos) |
| `sizeof(BattleState)` | 300 B | **304 B** |
| `sizeof(BattleMon)` / `BattleEvent` / `BattleLog` | 46 / 4 / 2048 | 46 / 4 / 2048 |

Cada fase custa de 2 a 9 eventos (um `BE_PHASE`, um `BE_STAGE` por estatística, um `BE_HEAL`, `BE_WEATHER`/`BE_TERRAIN`).

## 4. Quanto entra a fase (`test/sim_phase.cpp`)

Luta direta contra o campeão (time fresco, 10 equipes de referência, Nv30/50/70, treino 40/60, 300 sementes, nível do rival = `menuCupFoeLevel`), a mesma semente com e sem fase:

| Campeão | Fase entra em | Vitória do jogador sem fase | com fase | Diferença | Turno médio de entrada |
|---|---|---|---|---|---|
| Blue | 74,9 % das lutas | 39,94 % | 39,18 % | −0,76 | 1,2 |
| Lance | 34,5 % | 40,61 % | 39,73 % | −0,87 | 2,4 |
| Steven | 60,3 % | 50,57 % | 49,57 % | −1,00 | 1,5 |
| Cynthia | 59,7 % | 35,48 % | 34,73 % | −0,74 | 1,3 |
| Alder | 54,5 % | 79,07 % | 77,21 % | −1,86 | 1,5 |
| Diantha | 56,8 % | 72,09 % | 70,56 % | −1,53 | 2,5 |
| Kukui | 42,2 % | 57,47 % | 55,33 % | −2,14 | 2,1 |
| Leon | 31,8 % | 63,12 % | 61,70 % | −1,42 | 2,1 |
| Geeta | 42,7 % | 44,16 % | 41,30 % | −2,86 | 1,9 |

A fase é um "momento marcante" mais do que um muro: em muitas lutas o ás cai logo depois de cruzar 50 % (os campeões são 3v3 de poucos turnos). Os efeitos que ganham tempo (cura, defesas) pesam mais que os que só dão ataque.

## 5. Equilíbrio nas 9 regiões (metas D4)

Metas: ginásios **39–50 %**, Copa **12–40 %**, Rotas **56–82 %**, economia **44–99 pontos/dia**. Medido com `test/sim_region_adj.cpp r REGIÃO 125 1000` (ginásios treino 30; Copa treino 40/60, 1000 sementes × 10 equipes) em duas versões do mesmo código: sem fase (`-DNOPHASE`, igual à 8.13) e com fase. **Nenhuma constante de `MENU_REGION_TUNE` mudou e nenhum teste foi afrouxado.**

### Copa (campeão %, treino 40 / treino 60): 8.13 → 8.14

| Região | Nv30 | Nv50 | Nv70 |
|---|---|---|---|
| 0 Kanto | 21.87 / 34.44 → **21.61 / 33.83** | 15.43 / 33.75 → **15.37 / 32.82** | 16.49 / 37.60 → **16.44 / 36.66** |
| 1 Johto | 25.17 / 36.12 → **22.58 / 35.51** | 19.16 / 34.96 → **19.11 / 34.28** | 17.27 / 30.65 → **17.18 / 29.86** |
| 2 Hoenn | 20.49 / 32.38 → **21.31 / 32.27** | 16.61 / 35.58 → **16.14 / 33.57** | 19.87 / 27.94 → **19.78 / 27.25** |
| 3 Sinnoh | 20.53 / 23.73 → **19.29 / 22.22** | 26.19 / 34.06 → **26.15 / 34.37** | 18.77 / 31.03 → **18.45 / 30.98** |
| 4 Unova | 19.92 / 29.15 → **19.91 / 29.11** | 31.29 / 39.47 → **31.26 / 39.46** | 27.16 / 32.78 → **26.86 / 32.77** |
| 5 Kalos | 15.59 / 36.99 → **15.21 / 36.47** | 20.38 / 35.40 → **20.27 / 35.16** | 15.47 / 36.03 → **15.35 / 35.89** |
| 6 Alola | 15.49 / 31.00 → **15.29 / 29.88** | 24.36 / 39.42 → **22.35 / 34.90** | 22.15 / 32.54 → **22.03 / 32.28** |
| 7 Galar | 17.34 / 22.08 → **16.78 / 21.47** | 19.24 / 29.88 → **19.28 / 28.43** | 17.80 / 28.95 → **17.73 / 27.70** |
| 8 Paldea | 27.59 / 36.24 → **25.79 / 33.35** | 24.58 / 31.13 → **22.59 / 26.06** | 16.33 / 28.63 → **15.46 / 25.98** |

Mínimo **15,21 %** (Kalos Nv30 tr40) e máximo **39,46 %** (Unova Nv50 tr60), todos em 12–40 %. As margens de 8.12/8.13 (Unova e Alola Nv50 tr60, 39,5 %) **melhoraram**: Alola caiu a 34,90 % e Unova ficou em 39,46 % (era 39,47 %). Pequenas subidas isoladas (Hoenn Nv30 tr40 20,49 → 21,31) são ruído de semente: a fase reordena os sorteios depois do cruzamento.

### Ginásios (média dos 8, treino 30)

Idênticos à 8.13 **em todas as colunas** (Nv30/45/60/80, 9 regiões, saída byte a byte): ver `docs/battle/TERRENOS-8-13.md` seção 6 (Kanto 42,02/46,12, Johto 41,05/46,08, Hoenn 44,53/44,69, Sinnoh 41,65/45,26, Unova 45,57/43,63, Kalos 45,39/44,72, Alola 45,84/45,02, Galar 42,37/40,92, Paldea 43,11/44,27).

### Rotas e economia
- **Rotas** (`sim_trail 3000`): `vit_geral` **75,4–81,9 %**, igual à 8.12/8.13.
- **Economia** (`econ_week`, 12 lutas/dia): Kanto Nv25 **50,1**, Johto Nv40 **63,4**, Sinnoh Nv60 **94,3** pontos/dia, iguais.

## 6. Provas e firmware

- **Testes C++ (`bash test/win_tests.sh`):** `824 tests, 1004447 asserts, 824 passed, 0 failed` (11 novos em `test/test_phase.cpp`: tabela/tamanhos/ás = maior soma de stats base, sem armar não faz nada, **dispara uma vez ao cruzar 50 % e só então** — acima, exatamente 50 %, cai de uma vez, segundo golpe, outros puestos — nos 9, dispara por veneno, **efeito de cada um dos 9** (etapas, cura, golpe único, terreno, eventos), golpe único em nível baixo, replay (evento pendurado, sem ação nova), terreno de 5 turnos, **determinismo** (9 regiões × 3 níveis × 40 sementes: sem fase o log é idêntico bit a bit, com fase idêntico até o `BE_PHASE`, mesma semente = mesmo resultado), lutas sem campeão sem fase, textos EN/PT em ASCII). Ajuste consciente: `sizeof(BattleState)` 300 → 304 em `test_terrain.cpp`. As huellas FNV de `test_terrain.cpp` (1500 lutas sem terreno) seguem iguais: nada que não seja o campeão mudou.
- **Python:** `python test/test_tools.py` → **46 OK** (1 novo: fase de cada campeão = ás de maior soma, efeitos válidos, tabela e JSON batem); `python tools/gen_gyms.py` só muda `gyms_plans.h` (a tabela nova) e `tools/gyms_plans.json` (campo `phase`); `gyms.h`, `lideres-planos.md` e `elite-campeoes.md` não mudam.
- **Capturas** (`sim/scripts/campeoes-8-14.txt`, rodado de `sim/build`: `./tamapoke_sim.exe --headless --script ../scripts/campeoes-8-14.txt --shots ../../docs/battle/img/campeoes-8-14`): `en-01-blue`, `en-02-lance`, `en-03-cynthia`, `en-04-alder` e as quatro `pt-0N-*` em `docs/battle/img/campeoes-8-14/`. Conferidas uma a uma: linha do golpe, pastilha "<Campeão> enters phase 2!/entrou na fase 2!" e a frase do campeão.
- **Firmware ESP32-S3 (`arduino-cli compile --warnings=all`):** ver a seção 8.

## 7. Ferramentas novas (não entram no `make`)

- `test/sim_phase.cpp`: `sim_phase [sementes=300] [região]` — % de lutas em que a fase entra, vitória com/sem fase, turno médio e log máximo.
- `test/sim_region_adj.cpp` e `test/sim_cup_levels.cpp` ganharam `PHASE_OF(m, region)`: a fase do campeão entra por padrão; compile com `-DNOPHASE` para a medida de "antes".

## 8. Firmware

`arduino-cli compile --warnings=all` (ESP32-S3, 16 MB, PSRAM OPI): flash **2.071.851 B / 3.145.728 B (65 %)** (8.13: 2.069.115 B, **+2.736 B**), RAM **89.636 B / 327.680 B (27 %)** (8.13: 89.620 B, +16 B). **Zero avisos novos** em `battle*.h`, `gyms_battle.ino`, `console.ino`, `i18n.*`, `gyms_plans.h` (os avisos que aparecem são de bibliotecas e arquivos não tocados).

## 9. Pendências

- Nenhum campeão usa clima: a tabela e o motor aceitam (`wx` = `BW_RAIN/SUN/SNOW`), mas ficou de fora por equilíbrio (seção 2). Ativar um exigiria nova rodada de medida.
- A fase vigia só o ás. Se o dono preferir "o primeiro dos 3 a cair abaixo de 50 %", é uma mudança de `battlePhaseArm`/`battlePhaseCheck` (o puesto deixa de ser fixo); o critério atual foi escolhido por ser determinístico e fixo no gerador.
- A frase de cada campeão e o nome dos efeitos ("Dynamax", "poder Z") são de gosto: para o dono vetar na revisão de conteúdo (D7).
