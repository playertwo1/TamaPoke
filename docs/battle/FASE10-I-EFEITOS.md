# F10-I.2 — Plano técnico em fatias para os ~608 golpes faltantes

**Estado:** Planejamento técnico (design). **Checkpoint alvo:** CP10. **Pré-requisitos:** F10-I.1 (remoção de `BMOVE_NAME_EN`), F10-E (`BMOVES` em 312 golpes), F10-Z.

Este documento detalha o plano executável para incorporar os **608 golpes** padrão do PokeAPI (`moves.csv`, `id < 10000`) que ainda estão fora de `BMOVES[0..311]` (`312 + 608 = 920`), divididos em **4 fatias independentes** (`I.2a` a `I.2d`), preservando saves, equilíbrio automático e orçamento de RAM/flash do ESP32.

---

## 1. Contratos de dados e orçamento de memória

### 1.1 Regras invioláveis
1. **Estabilidade de índices (`0..311`):** nenhum índice existente em `BMOVES[0..311]` pode mudar de posição, poder, categoria ou efeito. Todo golpe novo entra **ao final** de `BMOVES` (`312..919`).
2. **Automático isolado (`BMOVE_AUTO_COUNT = 162`):** rivais de rota, líderes de ginásio, campeões, Copa e o conjunto automático do pet continuam restritos aos **162 golpes legados** (`BMOVE_LEGACY = 162`). Os novos golpes ficam disponíveis exclusivamente ao jogador via *Escolher golpe* (`battleLearned(..., all = true)`).
3. **`BMove` fixo em 8 bytes:** `struct BMove { uint8_t type, cat, power, acc, pp; int8_t prio; uint8_t eff, fl; };` não muda de tamanho nem de layout.
4. **`BattleEvent` fixo em 4 bytes:** `BattleEvent::value` tem 10 bits (`0..1023`), comportando `BMOVE_COUNT = 920` sem alterar `BattleEvent` nem `BattleLog` (`<= 2048 B`).

### 1.2 Extensão de `BMove`, `EFF_*` e tabela auxiliar `BMoveEx` (Flash)
- **`BMove::eff` (`uint8_t`):** atualmente utiliza `0..34` e `255` (`EFF_NONE`). Os IDs **`35..254`** (220 slots livres) serão usados para:
  - Efeitos de dano especial/condicional (`EFF_DMG_*`, Fatia I.2b e I.2c).
  - Novos efeitos de apoio, campo, hazards e controle (Fatia I.2d).
- **Tabela auxiliar `BMoveEx` (Flash, 0 B de RAM):** para golpes parametrizados ou raros que precisam de argumentos extras sem inflar `BMove`:
  ```cpp
  struct BMoveEx {
    BMoveId move;   // índice em BMOVES
    uint8_t kind;   // subtipo do efeito (ex.: BEX_WEIGHT, BEX_HAZARD, BEX_TRAP)
    int8_t  arg1;   // parâmetro 1 (ex.: % cura, estágio, turnos)
    uint8_t arg2;   // parâmetro 2 (ex.: bitmask de alvo/condição)
  }; // 6 B (ou 4 B com uint16_t move + uint8_t kind + uint8_t arg empacotado)
  ```
  Estimativa: ~110 entradas × 6 B = **~660 B de flash** (0 B de RAM). Só é consultada quando `BMOVES[move].eff == EFF_EX` (ou para efeitos parametrizados).
- **Peso das espécies (Flash, 0 B de RAM):** `battle_data.h` ganha `static const uint16_t BATTLE_WEIGHT_HG[BATTLE_COUNT + 1];` (peso em hectogramas do PokeAPI) para `Grass Knot`, `Low Kick`, `Heavy Slam` e `Heat Crash`. Custo: **2.052 B de flash**, 0 B de RAM.

### 1.3 Novos campos em `BattleMon`, `BattleSide` e `BattleState` (RAM)

Estado atual em [`battle.h`](file:///C:/Users/notefael/projetos/TamaPoke/battle.h):
- `sizeof(BattleMon) == 52 B`
- `sizeof(BattleSide) == 3 * 52 + 4 = 160 B`
- `sizeof(BattleState) == 2 * 160 + 20 = 340 B`

Extensão mínima planejada (alinhada sem *padding*):

| Estrutura | Novos campos | Bytes | Finalidade |
|---|---|---|---|
| `BattleMon` | `uint16_t subHp` | 2 B | HP restante do *Substitute* (`0` = sem boneco) |
| `BattleMon` | `uint16_t lastDmg` | 2 B | Último dano sofrido no turno (`Counter`, `Mirror Coat`, `Metal Burst`, `Avalanche`, `Revenge`) |
| `BattleMon` | `BMoveId chargeMove` | 2 B | Golpe em carga de 2 turnos (`BATTLE_MOVE_STD` = nenhum) |
| `BattleMon` | `uint8_t trap` | 1 B | `turnos:4 \| trapBySlot:4` (`Wrap`, `Bind`, `Fire Spin`, `Whirlpool`, etc.) |
| `BattleMon` | `uint8_t leechBy` | 1 B | Slot+1 de quem aplicou `Leech Seed` (`0` = inativo) |
| `BattleMon` | `uint8_t confuseT` | 1 B | Turnos restantes de confusão |
| `BattleMon` | `uint8_t miscFlags` | 1 B | `perishT:3 \| destinyBond:1 \| endure:1 \| nightmare:1 \| curse:1 \| lastWasSpec:1` |
| `BattleMon` | `uint8_t encore` | 1 B | `slotMove:2 \| turns:4 \| active:1 \| rsv:1` |
| `BattleMon` | `uint8_t disable` | 1 B | `slotMove:2 \| turns:4 \| active:1 \| rsv:1` |
| **Subtotal `BattleMon`** | | **+12 B** | `52 B -> 64 B` por Pokémon (`+72 B` nos 6 slots) |
| `BattleSide` | `uint8_t hazards` | 1 B | `spikes:2 \| toxicSpikes:2 \| stealthRock:1 \| stickyWeb:1 \| mist:1 \| safeguard:1` |
| `BattleSide` | `uint8_t wishT` | 1 B | Turnos até `Wish` curar o posto ativo |
| `BattleSide` | `uint8_t wishVal` | 1 B | HP/slot de referência do `Wish` |
| `BattleSide` | `uint8_t lightScreenT` | 1 B | Turnos de `Light Screen` / `Aurora Veil` |
| **Subtotal `BattleSide`** | | **+4 B** | `160 B -> 200 B` por lado (`+8 B` nos 2 lados) |
| `BattleState` | `uint8_t futureT[2]` | 2 B | Turnos até `Future Sight` / `Doom Desire` atingir cada lado |
| `BattleState` | `uint8_t futureSrc[2]` | 2 B | Slot+1 do lançador do ataque futuro |
| **Subtotal `BattleState`** | | **+4 B** | `20 B -> 24 B` globais |

- **Custo total de RAM em `BattleState`:** `340 B -> 424 B` (**+84 B no total**).
- Como `static_assert(sizeof(BattleMon) == 52)` existe em [`battle.h`](file:///C:/Users/notefael/projetos/TamaPoke/battle.h#L124), ele será atualizado apenas nas fatias `I.2b`/`I.2c`/`I.2d` conforme os campos entrarem (a Fatia `I.2a` mantém **+0 B** de RAM).

---

## 2. Divisão em fatias executáveis

| Fatia | Escopo | Golpes | Custo RAM (`BattleState`) | Dependência |
|---|---|---:|---:|---|
| **I.2a** | Catálogo base imediato (motor atual) | 283 | +0 B | F10-I.1 |
| **I.2b** | Dano variável, fixo e condicional | 102 | +4 B (em `BattleMon`: `lastDmg`, flag) | I.2a |
| **I.2c** | Auto-KO, 2 turnos, aprisionamento e multigolpes especiais | 33 | +3 B/mon (`chargeMove`, `trap`) | I.2a |
| **I.2d** | Estado, campo e controle | 190 | Restante (+84 B acumulados) | I.2a |
| **Total** | **Catálogo completo PokeAPI (`id < 10000`)** | **608** | **+84 B (`340 -> 424 B`)** | |

---

### Fatia I.2a — Catálogo base imediato (283 golpes)

Golpes que o motor atual já executa sem novos campos de estado ou fórmulas de dano inéditas:
- **Dano padrão e flags já suportadas (225 golpes):**
  - Dano físico/especial com poder numérico fixo (incluindo golpes com chance secundária ignorada como em `Flamethrower`, e variantes de crítico elevado).
  - Recarga (`BMF_RECHARGE`): `meteor-assault`, `eternabeam`.
  - Recuo (`BMF_RECOIL_25/50`): `head-charge` (-25%), `light-of-ruin` (-50%).
  - Dreno (`BMF_DRAIN`): `bouncy-bubble`, `oblivion-wing`.
  - Multigolpes (`BMF_HITS_2` / `BMF_HITS_2_5`): `double-iron-bash`, `dragon-darts`, `scale-shot`.
- **Autoajuste de estágio pós-dano (`BMF_SELF`, 13 golpes):** `psycho-boost`, `draco-meteor`, `fleur-cannon`, `v-create`, `dragon-ascent`, `clanging-scales`, `armor-cannon`, `headlong-rush`, `make-it-rain`, `spin-out`, `torch-song`, `aqua-step`, `trailblaze` (usando `BSELF[]` existente).
- **Apoio mapeado para `EFF_*` existentes (45 golpes):**
  - Sono (`EFF_SLEEP`): `sing`, `lovely-kiss`, `spore`, `grass-whistle`, `dark-void`.
  - Paralisia (`EFF_PARALYZE`): `glare`.
  - Veneno (`EFF_POISON`): `poison-gas`.
  - Cura 50% (`EFF_RECOVER`): `soft-boiled`, `milk-drink`, `morning-sun`, `synthesis`, `moonlight`, `slack-off`, `shore-up`, etc.
  - Aumento de estágio próprio (`EFF_SHARPEN`): `meditate`, `sharpen`, `howl`, `harden`, `withdraw`, `barrier`, `acid-armor`, `iron-defense`, `cosmic-power`, `defend-order`, `double-team`, `minimize`, etc.
  - Redução de estágio rival (`EFF_CHARM`): `growl`, `tail-whip`, `leer`, `string-shot`, `cotton-spore`, `fake-tears`, `metal-sound`, `sand-attack`, `smokescreen`, `kinesis`, `flash`, etc.

**Arquivos a tocar:**
- `tools/curate_moves.py` (regra da fatia I.2a preservando `0..311`)
- `tools/moves_curated.json` e `tools/moves_pt.json`
- `tools/gen_moves.py` → regenera `battle_moves.h`

**Testes unitários obrigatórios:**
- `test/test_slice_i2a.cpp` (novo):
  - `BMOVES[0..311]` idênticos byte a byte aos anteriores.
  - `BMOVE_COUNT == 595` (`312 + 283`).
  - `battleAutoMoves` e `battleLearned(..., all=false)` retornam apenas `< 162`.
  - Todos os novos `EFF_*` e `BMF_*` executam sem alteração de RNG em lutas legadas.

**Checkpoint de aceite I.2a:** suíte PC verde + firmware compila sem aumento de RAM em `BattleState`.

---

### Fatia I.2b — Dano variável, fixo e condicional (102 golpes)

Implementação de fórmulas alternativas em `battleDamage()` / `battleAttackAt()` via novos `EFF_DMG_*` (`35..60`):

| Grupo | Qtd | Golpes representativos | Regra determinística no motor |
|---|---:|---|---|
| **OHKO** | 4 | `guillotine`, `horn-drill`, `fissure`, `sheer-cold` | Precisão `30 + (a.lv - d.lv)` (falha se `a.lv < d.lv` ou `EFF_STURDY`); causa `d.hp` de dano |
| **Dano fixo / nível** | 5 | `seismic-toss`, `night-shade`, `sonic-boom`, `dragon-rage`, `psywave` | Dano = `a.lv`, `20`, `40`, ou `a.lv * (50 + rng%101) / 100` (respeita imunidade de tipo) |
| **Fração de HP / Endeavor** | 6 | `super-fang`, `natures-madness`, `guardian-of-alola`, `ruination`, `endeavor`, `final-gambit` | `max(1, d.hp / 2)` (ou `3/4` em Alola); `endeavor` iguala HP; `final-gambit` causa `a.hp` e zera `a.hp` |
| **HP restante** | 8 | `flail`, `reversal`, `eruption`, `water-spout`, `dragon-energy`, `wring-out`, `crush-grip`, `hard-press` | `Eruption`/`Water Spout`: `150 * a.hp / a.maxHp`; `Flail`/`Reversal`: tabela de 6 faixas (`20..200`); `Crush Grip`: `120 * d.hp / d.maxHp` |
| **Peso e velocidade** | 6 | `low-kick`, `grass-knot`, `heavy-slam`, `heat-crash`, `gyro-ball`, `electro-ball` | Usa `BATTLE_WEIGHT_HG[]` (tabela de faixas `20..120`) e razão `Vel` (`min(150, 25 * d.spe / a.spe)`) |
| **Contra-ataque** | 5 | `counter`, `mirror-coat`, `metal-burst`, `bide`, `comeuppance` | Usa `lastDmg` + bit `lastWasSpec` de `BattleMon`: devolve `2 * lastDmg` (ou `1.5x` em `Metal Burst`) |
| **Falso golpe (1 PS)** | 2 | `false-swipe`, `hold-back` | Clampa dano em `d.hp - 1` se `d.hp > 0` |
| **Defesa física em especial** | 4 | `psyshock`, `psystrike`, `secret-sword`, `body-press` | `Psyshock` usa `d.st[1]` (Def); `Body Press` usa `a.st[1]` (Def do atacante) |
| **Condicional por status** | 8 | `facade`, `hex`, `smelling-salts`, `wake-up-slap`, `dream-eater`, `snore`, `barb-barrage`, `infernal-parade` | Dobra poder (`2x`) se alvo tem status compatível; `Dream Eater`/`Snore` exigem `BS_SLEEP` |
| **Estágios / ignora estágios** | 6 | `stored-power`, `power-trip`, `punishment`, `chip-away`, `sacred-sword`, `darkest-lariat` | `+20` por estágio positivo; ou ignora `d.stage[]` |
| **Clima / terreno** | 7 | `weather-ball`, `terrain-pulse`, `rising-voltage`, `expanding-force`, `steel-roller`, `psyblade`, `hydro-steam` | Poder `2x` e/ou troca tipo conforme `s.wx` / `s.terrain` |
| **Ordem / item / outros** | 41 | `revenge`, `avalanche`, `fishious-rend`, `bolt-beak`, `acrobatics`, `poltergeist`, `fling`, `natural-gift`, `return`, `frustration`, `present`, `magnitude`, `hidden-power`, `judgment`, `techno-blast`, `multi-attack`, `jump-kick`, `high-jump-kick`, `future-sight`, `doom-desire`, `feint`, `hyperspace-hole`, `hyperspace-fury`, `mind-blown`, `steel-beam`, etc. | `Acrobatics` `2x` se `a.held == HELD_NONE`; `Jump Kick` recuo `50%` ao errar; `Mind Blown`/`Steel Beam` perdem `50% maxHp`; `Future Sight` usa `s.futureT[side]` |

**Arquivos a tocar:**
- `tools/gen_battle.py` → gera `BATTLE_WEIGHT_HG[]` em `battle_data.h`
- `battle_data.h` → novos `EFF_DMG_*`
- `battle.h` → `lastDmg` em `BattleMon`, `futureT/futureSrc` em `BattleState`, lógica em `battleDamage()` e `battleAttackAt()`
- `tools/curate_moves.py`, `tools/moves_curated.json`, `tools/moves_pt.json`, `tools/gen_moves.py` → `battle_moves.h`

**Testes unitários obrigatórios:**
- `test/test_slice_i2b.cpp` (novo):
  - Dano exato de `Seismic Toss`, `Super Fang`, `False Swipe` (deixa com 1 PS).
  - `Eruption` (100% HP vs 50% HP) e `Flail` (HP baixo).
  - `Grass Knot` / `Heavy Slam` usando `BATTLE_WEIGHT_HG[]`.
  - `Counter` / `Mirror Coat` devolvendo `2x` apenas da categoria correta.
  - `Psyshock` usando Defesa física e `Facade`/`Hex` dobrando com status.

**Checkpoint de aceite I.2b:** `BMOVE_COUNT == 697`, todos os testes de dano variável passando, zero regressão nas lutas automáticas.

---

### Fatia I.2c — Auto-KO, 2 turnos, aprisionamento e multigolpes especiais (33 golpes)

| Grupo | Qtd | Golpes | Mecânica no motor |
|---|---:|---|---|
| **Auto-KO** | 3 | `self-destruct`, `explosion`, `misty-explosion` | Causa dano normalmente e zera `a.hp = 0` após o golpe (`BE_FAINT` / `BE_RECOIL`), mesmo se errar (exceto `Protect`) |
| **2 turnos** | 17 | `fly`, `dig`, `dive`, `bounce`, `phantom-force`, `shadow-force`, `sky-drop`, `solar-beam`, `solar-blade`, `skull-bash`, `razor-wind`, `sky-attack`, `freeze-shock`, `ice-burn`, `geomancy`, `meteor-beam`, `electro-shot` | Turno 1: grava `a.chargeMove = a.move`, aplica bônus de carga (`Skull Bash` +1 Def, `Meteor Beam` +1 AtqEsp, `Geomancy` +2 AtqEsp/DefEsp/Vel); `Solar Beam`/`Solar Blade` disparam no turno 1 se `s.wx == BW_SUN`; `Electro Shot` dispara no turno 1 se `s.wx == BW_RAIN`. Turno 2: executa o golpe e limpa `chargeMove`. Invulnerabilidade semi-turno (`Fly`/`Dig`/`Dive`/`Bounce`/`Shadow Force`) desvia ataques normais |
| **Aprisionamento** | 10 | `bind`, `wrap`, `fire-spin`, `clamp`, `whirlpool`, `sand-tomb`, `magma-storm`, `infestation`, `snap-trap`, `thunder-cage` | Ao acertar, define `d.trap = (4 << 0) \| ((actor + 1) << 4)` (4 turnos); no fim de cada turno (`battleStep`), alvo preso perde `max(1, d.maxHp / 8)` |
| **Multigolpes especiais** | 3 | `triple-kick`, `triple-axel`, `surging-strikes` | `Triple Kick`/`Triple Axel`: 3 acertos com checagem independente e poder `1x`, `2x`, `3x`; `Surging Strikes`: 3 acertos com crítico garantido (`100%`) |

**Arquivos a tocar:**
- `battle_data.h` → `EFF_AUTOKO`, `EFF_CHARGE`, `EFF_TRAP`, `EFF_TRIPLE_SCALE`, `EFF_TRIPLE_CRIT`
- `battle.h` → `chargeMove` e `trap` em `BattleMon`; tratamento em `battleChoose`, `battleAttackAt` e tick de fim de turno em `battleStep`
- `tools/curate_moves.py`, `tools/gen_moves.py` → `battle_moves.h`

**Testes unitários obrigatórios:**
- `test/test_slice_i2c.cpp` (novo):
  - `Explosion` zera `a.hp` e respeita empate (lado 0 perde se ambos caem).
  - `Solar Beam` carrega em clima normal e dispara imediato no Sol (`BW_SUN`).
  - `Fly`/`Dig` desviam golpe no turno de carga e acertam no turno 2.
  - `Fire Spin`/`Whirlpool` aplicam dano residual de `1/8` por turno e encerram ao fim do timer.
  - `Triple Axel` escala poder `20 -> 40 -> 60` e `Surging Strikes` sempre acerta 3 críticos.

**Checkpoint de aceite I.2c:** `BMOVE_COUNT == 730`, replay exibe carga, aprisionamento e auto-KO corretamente.

---

### Fatia I.2d — Estado, campo e controle (190 golpes)

Agrupamento por mecânica compartilhada usando novos `EFF_*` e `BMoveEx`:

1. **Hazards de campo (`BattleSide::hazards`):** `stealth-rock`, `spikes`, `toxic-spikes`, `sticky-web` (4 golpes). Como o motor 3v3 não tem troca manual, o hazard é aplicado ao lado rival e ativa na **entrada de reforço** (quando um posto cai ou no início de fase 2) e/ou sofre efeito imediato reduzido em `Rapid Spin`/`Defog`/`Mortal Spin`/`Tidy Up` (que limpam `hazards`).
2. **Proteção com efeito e `Endure`:** `spiky-shield`, `kings-shield`, `baneful-bunker`, `obstruct`, `silk-trap`, `burning-bulwark`, `endure`, `wide-guard`, `quick-guard`, `mat-block`, `crafty-shield` (11 golpes). Variantes de `Protect` aplicam efeito ao atacante de contato (`-1/8 HP`, `-1 Atq`, veneno, `-2 Def`, `-1 Vel`, queimadura); `Endure` garante `hp >= 1` no turno.
3. **`Substitute` e `Leech Seed`:** `substitute` (gasta `25% maxHp`, cria `subHp` que absorve dano até quebrar) e `leech-seed` (drena `1/8 maxHp` por turno para o lançador enquanto ambos vivos).
4. **Cura atrasada e compartilhada (`Wish`, `Healing Wish`, `Rest`):** `wish` (`wishT = 2`, cura `50% maxHp` no fim do turno seguinte), `rest` (cura 100% e aplica `BS_SLEEP` por 2 turnos), `pain-split` (iguala HP à média), `lunar-dance`/`healing-wish`/`revival-blessing`.
5. **Controle de ações (`Encore`, `Disable`, `Torment`, `Imprison`):** `encore` força repetição do último golpe por 3 turnos; `disable` bloqueia o último golpe por 4 turnos; `taunt`-likes (`heal-block`, `embargo`, `throat-chop`).
6. **Reset e manipulação de estágios (`Haze`, `Clear Smog`, `Topsy-Turvy`, `Heart Swap`, `Psych Up`, `Belly Drum`, `Shell Smash`):** `haze`/`clear-smog` zeram `stage[0..4]`; `belly-drum` gasta `50% maxHp` e maximiza Atq (`+2` no teto do motor).
7. **KO atrasado / vínculo (`Perish Song`, `Destiny Bond`, `Nightmare`, `Curse`):** `perish-song` inicia `perishT = 3` em todos os vivos; `destiny-bond` derruba o atacante se o usuário cair no turno; `curse` (Fantasma: `-50% maxHp` próprio, `-25% maxHp`/turno no alvo; outros: `+1 Atq/Def, -1 Vel`).
8. **Confusão (`Confuse Ray`, `Supersonic`, `Sweet Kiss`, `Teeter Dance`, `Swagger`, `Flatter`):** `confuseT` (2–5 turnos), `33%` de auto-dano (poder 40 físico sem tipo) antes de agir.
9. **Itens e telas (`Knock Off`, `Trick`, `Switcheroo`, `Thief`, `Covet`, `Light Screen`, `Aurora Veil`, `Safeguard`, `Mist`):** `trick`/`switcheroo` trocam `held`; `light-screen`/`aurora-veil` ativam `lightScreenT`; `safeguard` bloqueia `BS_*`; `mist` bloqueia redução de `stage[]`.
10. **Outros de apoio/campo (~135 golpes menores):** `sandstorm` (clima areia ou mapeamento `BW_NONE` + dano residual), `gravity`, `magic-room`, `wonder-room`, `tailwind`-likes, `focus-energy` (dobra chance de crítico), `splash` (sem efeito), etc., agrupados via `BMoveEx` ou mapeamento para `EFF_*` equivalentes.

#### Adaptação determinística de golpes exclusivos de 2v2 / troca em 3v3 sem troca
O motor do TamaPoke é **3v3 fixo sem troca voluntária**. Os golpes abaixo recebem adaptação determinística explícita:

| Golpe(s) | Comportamento original (2v2 / troca) | Adaptação determinística no TamaPoke (3v3 fixo) |
|---|---|---|
| `roar`, `whirlwind`, `dragon-tail`, `circle-throw` | Força troca do alvo | **Zera estágios positivos** do alvo (`stage[i] > 0 -> 0`) e cancela `chargeMove`/`focus` |
| `baton-pass`, `parting-shot`, `u-turn`, `volt-switch`, `flip-turn`, `chilly-reception` | Troca usuário após efeito | Executa o dano/debuff/clima e **transfere `stage[]` positivos** para o aliado vivo de menor slot (no caso de `Baton Pass`) ou aplica apenas o efeito sem troca |
| `ally-switch` | Troca posição com aliado | **Redireciona** ataques simples para o usuário neste turno (equivalente a `followT = 1`) |
| `teleport` | Foge / troca | **Cura `25% maxHp`** ou limpa `trap`/`confuseT` do usuário (recuo tático) |
| `follow-me`-likes (`spotlight`), `after-you`, `quash`, `instruct` | Controle de alvo/ordem em duplas | `Spotlight` aplica `EFF_REDIRECT` no alvo; `Quash` zera prioridade do alvo no turno; `After You` aplica `EFF_HELPING_HAND` no aliado de maior ataque |
| `aromatic-mist`, `decorate`, `floral-healing`, `pollen-puff` | Buff/cura em aliado | Aplica `EFF_COACHING` / `EFF_HEAL_PULSE` no aliado vivo com menor % de HP |
| `court-change` | Troca efeitos de lado | Troca `reflectT`, `lightScreenT`, `tailwindT` e `hazards` entre `side[0]` e `side[1]` |

**Arquivos a tocar:**
- `battle_data.h` → novos `EFF_*` (`61..120`) e `BMoveEx`
- `battle.h` → demais campos de `BattleMon`, `BattleSide` (`hazards`, `wishT`, `wishVal`, `lightScreenT`), novos `BE_*` no log e ticks em `battleStep`
- `tools/curate_moves.py`, `tools/moves_curated.json`, `tools/moves_pt.json`, `tools/gen_moves.py` → `battle_moves.h`

**Testes unitários obrigatórios:**
- `test/test_slice_i2d.cpp` (novo):
  - `Substitute` absorve dano até `subHp == 0` e protege contra `BS_*`.
  - `Leech Seed` drena `1/8` e cura o lançador; `Wish` cura no turno seguinte.
  - `Perish Song` derruba após 3 turnos; `Destiny Bond` derruba o atacante ao cair.
  - `Confuse Ray` aplica `confuseT` e auto-dano determinístico com `rng`.
  - `Trick`/`Knock Off` manipulam `held`; `Haze` zera `stage[]`.
  - `Baton Pass`, `Roar` e `Court Change` executam as adaptações determinísticas 3v3.
  - `static_assert(sizeof(BattleMon) == 64)` e `sizeof(BattleState) == 424`.

**Checkpoint de aceite I.2d (CP10):** `BMOVE_COUNT == 920`, suíte completa verde, flash `< 80%`, RAM em `BattleState == 424 B`, zero regressão nas faixas de equilíbrio (ginásios 39–50%, Copa 12–40%, Rotas 56–82%).
