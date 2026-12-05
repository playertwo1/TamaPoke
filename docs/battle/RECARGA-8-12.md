# 8.12 — Golpe forte com recarga (2026-12-04)

Fatia 8.12 do [roadmap da Fase 8](ROADMAP-FASE8.md), decisão D8 do [questionário](../questionario/2026-12-04-fase8.md): golpes de poder ~2× (150–160) após os quais o Pokémon perde a ação do turno seguinte (recarga), com regra explícita na IA, evento próprio no replay (`BE_RECHARGE`) em EN e PT, e metas de equilíbrio D4 conferidas nas 9 regiões.

## 1. Golpes escolhidos (`tools/curate_moves.py`, `tools/gen_moves.py`, `battle_moves.h`)

Os 8 golpes entram **depois** dos 150 golpes anteriores (`BMOVE_COUNT`: 150 → **158**, índices `150..157`). Assim nenhum índice antigo muda: saves existentes e `gyms_plans.h` continuam idênticos. `struct BMove` ganhou o campo `uint8_t fl` (`BMF_RECHARGE = 1`, 7 → 8 B por golpe, +158 B + 8 entradas = +166 B na tabela de golpes).

| Índice | ID | Inglês | Português (`BMOVE_NAME_PT`, ASCII) | Tipo | Cat. | Poder | Prec. | Quem aprende |
|---|---|---|---|---|---|---|---|---|
| 150 | 63 | Hyper Beam | Hiper Raio | Normal | Esp. | 150 | 90 | 40 espécies por nível (CSV: Snorlax, Gyarados, Dragonite…) |
| 151 | 416 | Giga Impact | Giga Impacto | Normal | Fís. | 150 | 90 | 28 espécies por nível (CSV: Aerodactyl, Tyranitar, Donphan…) |
| 152 | 307 | Blast Burn | Queimadura Explosiva | Fogo | Esp. | 150 | 90 | 10 espécies no Nv50 (`TUTOR_RECARGA`: 9 iniciais finais de Fogo + Mew) |
| 153 | 308 | Hidro Cannon* | Hidro Canhao | Água | Esp. | 150 | 90 | 10 espécies no Nv50 (`TUTOR_RECARGA`: 9 iniciais finais de Água + Mew) |
| 154 | 338 | Frenzy Plant | Planta Frenesi | Planta | Esp. | 150 | 90 | 10 espécies no Nv50 (`TUTOR_RECARGA`: 9 iniciais finais de Planta + Mew) |
| 155 | 459 | Roar of Time | Rugido do Tempo | Dragão | Esp. | 150 | 90 | Dialga (#483, Nv88) |
| 156 | 439 | Rock Wrecker | Demolidor de Pedras | Pedra | Fís. | 150 | 90 | Rhyperior (#464, Nv75), Dwebble (#557, Nv48), Crustle (#558, Nv56) |
| 157 | 711 | Prismatic Laser | Laser Prismatico | Psíquico | Esp. | 160 | 100 | Necrozma (#800, Nv88) |

\* Nome oficial em inglês na tabela: `Hydro Cannon`.

**Planos de ginásio, Elite e campeões (`tools/gym_plans.py`):** o leitor de `battle_moves.h` foi atualizado para a 8ª coluna (`fl`) e `is_damage` ignora golpes com `fl != 0`. Com isso `python tools/gen_gyms.py` (validado em `test/test_tools.py`) reproduz **exatamente** `gyms.h`, `gyms_plans.h`, `tools/gyms_plans.json`, `docs/battle/lideres-planos.md` e `docs/battle/elite-campeoes.md`, sem alterar nenhum dos 117 treinadores.

## 2. Motor, conjunto automático, IA e replay

### Estado no motor (`battle.h`)
- `BattleMon` ganhou `uint8_t recharge, rechargeMove;` (`sizeof(BattleMon)`: 44 → **46 B**, sem bytes de alinhamento internos ou finais; `sizeof(BattleState)`: 284 → **296 B** em RAM estática; não afeta o save).
- Em `battleAttackAt`, quando o golpe é `BMF_RECHARGE` e **acerta com dano** (`effectiveness > 0`, não bloqueado por `Protect` nem `miss`), marca `a.recharge = 1; a.rechargeMove = a.move;` (inclusive ao derrubar um alvo em 3v3 enquanto restam rivais). Erros (`BE_MISS`), bloqueios (`BE_BLOCK`) e imunidades (`effectiveness == 0`) **não** exigem recarga.
- No turno seguinte:
  - `battleChoose` devolve ação neutra a prioridade 0 quando `a.recharge != 0`.
  - `battleActionBlocked` consome `m.recharge` antes do `switch (m.status)`, emite `BE_RECHARGE` (`actor = slot`, `target = BATTLE_NO_SLOT`, `value = m.rechargeMove`) e devolve `true` **sem consumir `s.rng`**. Se o Pokémon estiver paralisado, nem sequer rola os 25 % de paralisia nesse turno; se sofrer `flinched` no turno da recarga, `m.recharge` zera para nunca perder dois turnos seguidos.
  - A IA de `EFF_PROTECT` ignora rivais com `e.recharge != 0` (não gasta `Protect` temendo quem vai recarregar neste turno).

### Regra da IA (`battleChooseAttack` / `battleRechargeAffordable` em `battle.h`)
1. Avalia primeiro todos os golpes normais de dano (`!battleIsRechargeMove`). Se algum golpe normal **já derruba** um alvo (`bestKo == true`), usa o golpe normal e preserva o turno seguinte.
2. Só olha golpes de recarga quando `!bestKo`, e só aceita um par `(golpe, alvo)` se:
   - **Derruba o alvo** (`damage >= d.hp`), **ou**
   - Causa mais dano esperado (`damage * acc`) que o melhor golpe normal **e** `battleRechargeAffordable(s, actor)` é verdadeiro: a soma do HP restante dos 3 postos rivais é `<= 35 %` (`BATTLE_RECHARGE_WEAK_PCT`) da soma do HP máximo rival **e** a soma do dano estimado de todos os rivais vivos contra `actor` é `< actor.hp`.
3. Rival inteiro e forte (`!ko` e `!affordable`): nunca escolhe o golpe de recarga.

### Conjunto automático (`battleAutoMoves` em `battle_moveset.h`)
- O golpe principal (`out[0]`) e o de cobertura (`out[1]`) são sempre golpes normais (`!battleIsRechargeMove`), garantindo que nenhum Pokémon fique sem ataque normal.
- Nos slots restantes entra **no máximo 1** golpe de recarga, pontuado com fator `2/3 × (useStat / bestStat)`:
  - Os golpes STAB dos iniciais (`Blast Burn`, `Hydro Cannon`, `Frenzy Plant`), lendários (`Roar of Time`, `Prismatic Laser`), `Rock Wrecker` e normais STAB (`Hyper Beam` em Snorlax, `Giga Impact` em Stoutland/Regigigas) entram naturalmente no 3º slot.
  - Quando a espécie aprende `Hyper Beam` e `Giga Impact` (ex.: Aerodactyl), escolhe a categoria do maior ataque da espécie (`Giga Impact`).
  - Atacantes físicos puros não trocam cobertura útil por `Hyper Beam` especial fraco (ex.: Gyarados mantém `Iron Head` e `Crunch`; Tyranitar mantém `Earthquake`).

### Formato do evento, replay e textos (`battle_replay.h`, `gyms_battle.ino`, `i18n.h`, `i18n.cpp`)
- `BE_RECHARGE` entrou **no fim** de `enum BattleEventType` (`BE_ITEM + 1`), mantendo `sizeof(BattleEvent) == 4` e sem renumerar eventos anteriores.
- Como `BE_STATUS_SKIP`, `BE_RECHARGE` é a cabeça da própria ação do Pokémon no turno perdido (não entra em `replayActionEnd`, portanto não distorce `r.actions` nem cria ação fantasma).
- Textos (`S_REPLAY_RECHARGE`, ASCII puro):
  - EN: `"{1} must recharge"` (ex.: `"Snorlax must recharge"`)
  - PT: `"{1} precisa recarregar"` (ex.: `"Snorlax precisa recarregar"`)
- **Capacidade do `BattleLog`** (`<= 2048 B`, `BATTLE_LOG_MAX = 511`):
  - `battle.diez_mil_batallas` (golpe padrão): **134 / 511** antes → **134 / 511** depois.
  - `recharge.luchas_sin_golpe_de_recarga_no_cambian_y_el_log_cabe_con_holgura` (1000 lutas 3v3 completas com itens, bagas, clima e status): **115 / 511** sem recarga → **127 / 511** com recarga (0 overflows).

## 3. Equilíbrio nas 9 regiões (metas D4)

Metas D4: ginásios **39–50 %** (média dos 8, 10 equipes × 125 sementes, treino 30, Nv30 e Nv60), Copa **12–40 %** (10 equipes × 1000 sementes, Nv30/50/70, treino 40 e 60), Rotas **56–82 %** (`sim_trail`), economia **44–99 pontos/dia** a 12 lutas/dia (`econ_week`).

**Nenhuma constante de `MENU_REGION_TUNE` (`battle_menu.h`) precisou mudar** e nenhum teste de faixa foi afrouxado. Em Nv30 nenhuma espécie das 10 equipes de referência aprendeu golpe de recarga ainda, logo todas as taxas de Nv30 permaneceram idênticas às da [8.4](EQUILIBRIO-8-4.md).

### Ginásios (média dos 8, treino 30, 125 sementes — meta 39–50 %)

| Região | Nv30 antes → depois | Nv60 antes → depois |
|---|---|---|
| 0 Kanto | 42,0 → **42,0 %** | 45,1 → **46,1 %** |
| 1 Johto | 41,0 → **41,1 %** | 45,3 → **46,1 %** |
| 2 Hoenn | 44,5 → **44,5 %** | 44,6 → **44,7 %** |
| 3 Sinnoh | 41,6 → **41,7 %** | 45,1 → **45,3 %** |
| 4 Unova | 45,6 → **45,6 %** | 45,9 → **43,6 %** |
| 5 Kalos | 45,4 → **45,4 %** | 43,7 → **44,7 %** |
| 6 Alola | 45,8 → **45,8 %** | 44,8 → **45,0 %** |
| 7 Galar | 42,4 → **42,4 %** | 42,9 → **40,9 %** |
| 8 Paldea | 43,1 → **43,1 %** | 44,3 → **44,3 %** |

Menor folga nos ginásios: **1,9 ponto** (Galar Nv60: 40,92 %; Johto Nv30: 41,05 %).

### Copa (campeão %, 1000 sementes, treino 40 / treino 60 — meta 12–40 %)

| Região | Nv30 (tr40 / tr60) | Nv50 (tr40 / tr60) | Nv70 (tr40 / tr60) |
|---|---|---|---|
| 0 Kanto | 21,9 / 34,4 → **21,9 / 34,4 %** | 15,3 / 31,0 → **15,4 / 33,8 %** | 16,4 / 35,7 → **16,5 / 37,6 %** |
| 1 Johto | 25,2 / 36,1 → **25,2 / 36,1 %** | 19,2 / 34,9 → **19,2 / 35,0 %** | 17,3 / 30,7 → **17,3 / 30,7 %** |
| 2 Hoenn | 20,5 / 32,4 → **20,5 / 32,4 %** | 17,3 / 35,9 → **16,6 / 35,6 %** | 20,7 / 28,7 → **19,9 / 27,9 %** |
| 3 Sinnoh | 20,5 / 23,7 → **20,5 / 23,7 %** | 22,8 / 27,4 → **26,2 / 34,1 %** | 17,7 / 25,5 → **18,8 / 31,0 %** |
| 4 Unova | 19,9 / 29,1 → **19,9 / 29,2 %** | 21,9 / 30,2 → **31,3 / 39,5 %** | 19,1 / 22,8 → **27,2 / 32,8 %** |
| 5 Kalos | 15,6 / 37,0 → **15,6 / 37,0 %** | 20,5 / 35,5 → **20,4 / 35,4 %** | 15,6 / 34,4 → **15,5 / 36,0 %** |
| 6 Alola | 15,5 / 31,0 → **15,5 / 31,0 %** | 20,1 / 34,3 → **24,4 / 39,4 %** | 18,5 / 28,3 → **22,2 / 32,5 %** |
| 7 Galar | 17,3 / 22,1 → **17,3 / 22,1 %** | 19,0 / 29,5 → **19,2 / 29,9 %** | 17,6 / 28,3 → **17,8 / 29,0 %** |
| 8 Paldea | 27,6 / 36,2 → **27,6 / 36,2 %** | 24,6 / 31,2 → **24,6 / 31,1 %** | 16,3 / 28,5 → **16,3 / 28,6 %** |

### Rotas e economia (`test/sim_trail.cpp`, `test/econ_week.cpp`)
- **Rotas** (9 cenários: regiões 0/3/6 × Nv25/40/60, 3000 trilhas): `vit_geral` **75,4–81,9 %** (antes 75,4–81,8 %; meta **56–82 %**).
- **Economia** (12 lutas automáticas/dia): Kanto Nv25 **50,1**, Johto Nv40 **63,4**, Sinnoh Nv60 **94,3** pontos/dia (iguais à 8.4; meta **44–99**).

### Margens estreitas para vigiar nas fatias 8.13–8.15
- **Copa Unova Nv50 tr60 (39,47 % em 1000 sementes; 39,85 % em 200)** e **Alola Nv50 tr60 (39,42 % em 1000; 38,95 % em 200)**: os três iniciais aprendem `Blast Burn` / `Hydro Cannon` / `Frenzy Plant` exatamente no Nv50, subindo o teto dessas duas regiões até ~0,5 ponto abaixo de 40 %. Se terrenos (8.13) ou herança (8.15) empurrarem acima de 40 %, basta `+1` em `cup[1]` de Unova/Alola.
- **Rota Alola Nv40 (`vit_geral` 81,9 %)**: continua a 0,1 ponto do teto de 82 %, como Kanto Nv25 (81,7 %).

## 4. Provas e firmware

- **Testes C++ (`bash test/win_tests.sh`):** `796 tests, 981395 asserts, 796 passed, 0 failed` (9 testes novos em `test/test_recharge.cpp`, mais ajuste consciente de `sizeof(BattleMon) == 46` em `test/test_held.cpp`).
- **Testes Python (`python test/test_tools.py`):** 45/45 passando (`gen_gyms.py` idempotente e idêntico a `gyms.h` / `gyms_plans.h`).
- **Simulador (`sim/scripts/recarga-8-12.txt`):** 6 capturas EN e PT em `docs/battle/img/recarga-8-12/` (`en-01-hyper-beam.png`, `en-02-recharge.png`, `en-03-hydro-cannon.png`, `pt-01-hiper-raio.png`, `pt-02-recarga.png`, `pt-03-hidro-canhao.png`).
- **Firmware ESP32-S3 (`arduino-cli compile --warnings=all`):** flash **2.066.423 B / 3.145.728 B (65 %)**, RAM **89.612 B / 327.680 B (27 %)**, zero avisos novos nos arquivos tocados.

