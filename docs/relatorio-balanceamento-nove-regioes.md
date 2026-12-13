# Relatório de Balanceamento: 9 Regiões, 72 Ginásios, Liga e Finais Nível 100

> **Escopo:** estudo e simulação reproduzível (sem alterações no firmware, saves, energia ou sprites).
> **Base analisada:** `origin/mods` SHA `6a506061dae4afe5deeeb74ab316ab6784ce0339` (base original da PR: `2d648bca3ae9fd9e350da623f274120ce9adffd6`).
> **Reprodução com um comando:** `python tools/balance/simulate.py` (semente fixa `20261213`).
> **Matriz completa (72 ginásios + 45 lutas da Liga + Finais Lv 100):** [`docs/matriz-72-ginasios-finais.md`](matriz-72-ginasios-finais.md).

---

## 1. Mapeamento do Motor Atual e Estado dos PRs Anteriores

1. **Comportamento real vs `README.md`:**
   - O combate 3×3 é automático e simultâneo (`battle.h`), com limite de **30 turnos** (desempate por soma de `1000 * hp / maxHp`).
   - **Divergência com o `README.md`:** o `README.md` (linhas 72 e 458) afirma que o HP é carregado entre as 5 lutas da Copa. No código atual (`gyms_battle.ino:124`), o comentário registra a decisão Q-D21 (*"la Copa cura al equipo entero antes de cada lucha: sin startHp"*) e passa `startHp = nullptr` para `battleGymInit`.
   - **Curva de níveis fixa (`5654f4b`, `progress.h`):** para a primeira vitória em cada ginásio e Liga, os níveis dos chefes não escalam mais pelo time do jogador — seguem `PROG_LEVEL[9][13]`. A fórmula dinâmica `menuGymFoeLevel` (`battle_menu.h`) ficou restrita às **revanches por passos** (`vs_seeker.h`, `gyms_battle.ino:102-108`), com piso no nível fixo.
2. **Separação do que já entrou dos PRs #6, #9, #11 e #12:**
   - **PR #6 (`F10-D`, `F10-E`, `F10-I`):** já implementado em `battle_moves.h`, `battle_moveset.h` e `battle_moves_*.h` (920 golpes no catálogo; `BMOVE_LEGACY = 162` para conjuntos automáticos/rivais e índices `162..919` exclusivos para escolha manual do jogador via `all = true`).
   - **PR #9 (`F10-A`):** seletor de time salvo das Rotas (`routeteam.h`) já integrado.
   - **PR #11 (`F10-B`):** 45 rotas extras em 2 faixas por região (`routes_cat.h`) já integradas.
   - **PR #12 (`F10-C`):** reservas independentes de energia (`energy.h`): Rotas com teto **20**, inicial **10**, recarga **+2/h** e custo **2 por luta** (rota automática limitada a **12 lutas/dia** em `idle_battle.h:17`; lutas manuais podem gastar toda a regeneração diária de até 24 lutas/dia).
3. **Veredito inicial sobre os critérios da Spec (`estudo-balanceamento-nove-regioes.md`):**
   - **Lacunas encontradas no repo:** todas as 9 regiões têm dados completos (1.025 espécies em `dex.h`/`battle_data.h`, 920 golpes em `battle_moves.h`, 72 ginásios e 45 membros da Liga em `gyms.h`, 117 planos em `gyms_plans.h`, 9 fases de Campeão em `CHAMPION_PHASES`). **Porém**, o nível final atual em `progress.h` é **89** em Paldea G8 e **90–95** na Liga de Paldea (**FAIL** para o requisito de time adversário inteiro no **100** nas finais), e o ganho de XP atual (`9 * foeLv` por cabeça em rota) exige **1.324 lutas** até o Nv 95 (**1.487** até o Nv 100) na curva Média, gerando necessidade de grind prolongado (**FAIL** para o requisito de chegar às finais sem repetição obrigatória).

---

## 2. Comparação com as Referências Públicas

| Referência | Arquivo / Escopo / Licença | O que o projeto faz | Divergências intencionais e de implementação no TamaPoke |
|---|---|---|---|
| **Pokémon Crystal Clear** | [`ShockSlayer/ccdocs` — `Documentation.md#scaling-gyms`](https://github.com/ShockSlayer/ccdocs/blob/master/docs/Documentation.md#scaling-gyms) (documentação pública; sem código-fonte do motor) | Os 16 ginásios podem ser desafiados em qualquer ordem; times, níveis (aprox. Nv 7 a 75) e movesets customizados escalam pelo número de insígnias, e revanches usam as estátuas na entrada. | O TamaPoke mantém **ordem sequencial fixa** por região (`Pet::gymOpen`), **níveis fixos** na 1ª visita (`PROG_LEVEL` em `progress.h`) e **revanches separadas por passos** (`vs_seeker.h`) que acompanham o time + tier. A ideia útil aproveitável são variantes de time/golpes em revanches avançadas sem quebrar a curva fixa da campanha. |
| **Pokémon Showdown** | [`smogon/pokemon-showdown`](https://github.com/smogon/pokemon-showdown) — `sim/battle.ts`, `sim/battle-actions.ts` (**MIT License**) | Simulador por turnos (1v1/Doubles) com trocas voluntárias, 6 IVs/EVs, 6 estágios (-6..+6), dano base Gen IX e PRNG seedável. | O TamaPoke usa **3×3 simultâneo automático sem trocas** (`battle.h`), limite de **30 turnos**, posição **backline** no posto 3 (recebe metade do dano físico `(dmg+1)//2` e `-40%` na precisão enquanto houver frente viva), RNG próprio `xorshift32` e estágios travados em **-2..+2** (`4/9, 2/3, 1, 3/2, 9/4`). |
| **Smogon Damage Calculator** | [`smogon/damage-calc`](https://github.com/smogon/damage-calc) — `@smogon/calc`, `calc/src/mechanics/gen3.ts` + modificadores modernos (**MIT License**) | Referência exata de atributos e dano por geração (Gen III/Emerald como base + crítico 1,5× e terrenos 1,3× de Gen VI–IX). | Ver fórmulas e comparação numérica exata abaixo. |

### 2.1 Fórmulas do TamaPoke vs Gen III / Smogon Damage Calc

1. **Atributos (`battleStatsOf` em `battle.h:239-253`):**
   - **TamaPoke:** usa **genes de 90 a 110%** do status base (em vez de IVs `0..31`) e **treino de 0 a 100** (em vez de EVs `0..252`):
     - `base_stat = floor(2 * Base * clamp(gene, 90, 110) / 100)`
     - `stat = floor((floor(base_stat * Lv / 100) + 5) * (200 + clamp(tr, 0, 100)) / 200)`
     - Aplica `natureMulPct` (`90/100/110`), `HELD_POWER` (`*110/100` em Atq/AtqEsp), `mega` (`*115/100`) e `colApply` (bônus de coleção `1%..5%`).
     - `HP = floor(floor(2 * BaseHP * geneHP / 100) * Lv / 100 * (200 + trHP) / 200) + Lv + 10` (+ `colApply`).
   - **Divergência vs Gen III:** no Nv 100 com base 100, genes `90..110%` geram amplitude de **40 pontos** (vs 31 de IVs) e treino máximo `100` dá **+50% multiplicativo** sobre o atributo inteiro (vs `+63` aditivo de 252 EVs). No Nv 100, `tr=100` escala muito mais forte em espécies de base alta.

2. **Fórmula de Dano (`battleDamageWithAtk` em `battle.h:444-463`):**
   - **Base:**
     `base = floor(floor((2 * Lv / 5 + 2) * Power * Atk * stageNum[as] * stageDen[ds]) / (50 * Def * stageDen[as] * stageNum[ds])) + 2`
   - **Dano final:**
     `damage = floor((base * 3 * eff * help * roll * fxNum * stab) / (80000 * barrier_div * fxDen * stabDen))`
     onde `eff ∈ {0, 1, 2, 4, 8, 16}` (`4 = 1x`), `roll ∈ [85..100]`, `help = 100` (ou `150 * helpPct / 100` com Mão Amiga), `stab = 3` (STAB) ou `2` (sem STAB), `stabDen = 2`.
   - **Descoberta importante (fator implícito 1,5×):** para um golpe neutro (`eff=4`), sem Mão Amiga (`help=100`), sem STAB (`stab=2/2`), `fx=1/1`:
     `(3 * 4 * 100 * roll * 2) / (80000 * 2) = 1200 * roll / 80000 = 1,5 * (roll / 100)`.
     Ou seja, **o motor do TamaPoke aplica um multiplicador estrutural de 1,5× sobre a fórmula padrão da Gen III**, calibrado para que lutas 3×3 automáticas terminem em ~2,5–4,5 turnos em vez de se arrastarem.
   - **Outras divergências:**
     - **Crítico e Erro na mesma rolagem (`battleAttackAt:1226-1249`):** `8%` de crítico (`×1,5`, como Gen VI+) e `4%` de erro no golpe padrão (golpes com `acc > 0` usam `acc`, reduzido a `60%` contra o backline).
     - **Barreira (`EFF_BARRIER`):** ativa `reflectT = 3`, que na linha `battle.h:604` reduz pela metade **tanto golpes físicos quanto especiais** (não só físicos como `Reflect` na Gen III).
     - **Queimadura (`BS_BURN`):** multiplica `fxDen` por 2 em golpes físicos (equivalente a `×0,5` após o `+2`, igual à Gen III–IX, mas sem reduzir dano de golpe especial e sem ignorar físico em `Body Press` se não for físico).

3. **Verificação Numérica (TamaPoke vs Gen III / Smogon Damage Calc, `gene=100`, `tr=0`):**

| Caso de Referência | Golpe (Poder) | Eficácia | TamaPoke (`roll 85..100`) | Gen III / Smogon (`roll 85..100`) | Razão |
|---|---|---:|---:|---:|---:|
| Neutro STAB físico (Golem Nv50 vs Snorlax Nv50) | Earthquake (100) | 1x | **153..180** | 102..120 | 1,50× |
| Super efetivo 2× + STAB (Charizard Nv50 vs Venusaur Nv50) | Flamethrower (90) | 2x | **168..198** | 110..132 | 1,50× |
| Super efetivo 4× + Chuva (Blastoise Nv50 vs Golem Nv50) | Hydro Pump (110) | 4x | **734..864** | 484..576 | 1,50× |
| Resistido 0,25× (Venusaur Nv50 vs Charizard Nv50) | Giga Drain (75) | 0,25x | **19..22** | 12..15 | 1,47× |
| Imunidade 0× (Raichu Nv50 vs Garchomp Nv50) | Thunderbolt (90) | 0x | **0..0** | 0..0 | — |
| Queimadura físico (Machamp Nv50 vs Tyranitar Nv50) | Brick Break (75) | 4x | **153..180** | 100..120 | 1,50× |
| Backline físico 50% (Dragonite Nv100 vs Kingambit atrás) | Dragon Rush (100) | 0,5x | **45..53** | 60..71 *(sem backline)* | 0,75× |

---

## 3. Resumo da Matriz (72 Ginásios + 45 Liga) e Lacunas Encontradas

A matriz completa de todos os **72 ginásios** e **45 lutas da Liga** (incluindo os golpes reais em batalha e as Finais no Nv 100) está em [`docs/matriz-72-ginasios-finais.md`](matriz-72-ginasios-finais.md). Na auditoria dos dados do repositório:

1. **Lacuna de nível nas Finais (`progress.h` vs Spec):**
   - A spec define uma curva até **G8 = 100** em Paldea e **Finais com time inteiro no 100**.
   - No `progress.h` atual (`5654f4b`), Paldea vai de **G1 = 85** a **G8 = 89**, e a Liga de Paldea fica em **90, 91, 92, 93, 95** (Rika, Poppy, Larry, Hassel, Geeta). **Nenhum chefe do jogo atual atinge Nv 100.**
2. **64 Pokémon com golpes podados por `rivalApplyPlan`:**
   - `tools/gym_plans.py` monta `RIVAL_PLANS` olhando `BLEARN` até `nivel_ref = min(100, 30 + dificuldade)`, mas `PROG_LEVEL` é menor que `30 + dificuldade` em Kanto (22 casos), Johto (17), Sinnoh (11), Hoenn (9) e Unova (5).
   - Em runtime, `rivalApplyPlan` descarta golpes ainda não aprendidos e preenche com `battleAutoMoves` ou `Padrao` (60 poder): ex. **Misty G2 (Nv 10)** tem Starmie perdendo *Raio de Bolhas*, *Raio Psiquico* e *Jato d'Agua*; **Sabrina G6 (Nv 23)** tem Kadabra perdendo *Psiquico*; **Brock G1 (Nv 6–8)** tem Sudowoodo perdendo *Soco Surpresa* e *Tumba de Rochas*.
3. **Inversão de dificuldade entre Ginásio 8 e Liga (`menuCupRival`):**
   - Ginásios usam `progGymRival` (`gene = 100..110`, `tr = 5..22`), enquanto a Liga inteira usa `menuCupRival` (`gene = 90`, `tr = 0`). Por isso, em regiões de nível alto (Kalos, Alola, Galar, Paldea), a Liga fica **mais fácil** que os ginásios da mesma região para times comuns!
4. **Inconsistência de evolução em chefes:**
   - Em **Kanto**, líderes iniciais já usam formas finais de BST alto (Misty Nv 10 com Gyarados BST 540 + Starmie BST 520; Lance Nv 32 com Dragonite BST 600), esmagando times aleatórios de Kanto no nível equivalente.
   - Na **Liga de Paldea**, há espécies **não evoluídas** no Alto Comando e Campeã: **Hassel (E4)** usa `#840 Applin` e `#443 Gible`, e **Geeta (C)** usa `#969 Glimmet` no posto 3.

---

## 4. Simulação Reproduzível das Batalhas (117 Chefes + Finais Lv 100)

Todas as batalhas foram simuladas com o port exato do motor (`tools/balance/engine.py`) usando **semente fixa `20261213`** e quatro arquétipos de jogador no mesmo nível do chefe (`player_lv == boss_lv`):
- **Comum:** 12 trios sorteados elegíveis da região evoluídos para o nível, `gene=100`, `tr=lv/2` (líder) e `lv/4` (aliados), `bond=40`, golpes automáticos (4 sementes cada = 48 lutas/chefe).
- **IV Baixo:** mesmos trios, `gene=90`, `tr=0`, `bond=0` (48 lutas/chefe).
- **Mal Preparado:** 8 trios de formas básicas ou com desvantagem de tipo ao tema do líder, `gene=95`, `tr=0`, `bond=20` (32 lutas/chefe).
- **Otimizado:** 8 trios acessíveis na região com vantagem ofensiva contra o líder, `gene=110`, `tr=min(100, lv)`, `bond=85`, natureza favorável (`Adamant`/`Modest`), `HELD_POWER` e `Baga de Cura` (32 lutas/chefe).

### 4.1 Taxa de Vitória Média por Região (`player_lv == boss_lv`)

| Região | Níveis (`PROG`) | Ginásios — Comum | Ginásios — IV Baixo | Ginásios — Mal Prep. | Ginásios — Otimizado | Liga — Comum | Liga — IV Baixo | Liga — Mal Prep. | Liga — Otimizado |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **1. Kanto** | 8–32 | **25,5%** | 19,0% | 3,1% | 73,4% | **27,1%** | 11,2% | 3,1% | 93,8% |
| **2. Johto** | 33–41 | **57,8%** | 33,9% | 6,2% | 98,0% | **54,6%** | 30,8% | 3,1% | 100,0% |
| **3. Hoenn** | 41–47 | **47,7%** | 25,8% | 0,0% | 96,9% | **65,0%** | 36,7% | 1,2% | 93,8% |
| **4. Sinnoh** | 47–54 | **50,8%** | 38,8% | 1,2% | 98,8% | **51,7%** | 24,2% | 3,8% | 99,4% |
| **5. Unova** | 54–61 | **36,7%** | 15,6% | 0,4% | 96,5% | **54,6%** | 29,2% | 1,9% | 100,0% |
| **6. Kalos** | 61–70 | **41,1%** | 22,4% | 0,0% | 99,6% | **77,5%** | 40,4% | 2,5% | 100,0% |
| **7. Alola** | 70–77 | **46,6%** | 23,7% | 2,3% | 99,6% | **51,2%** | 24,6% | 4,4% | 97,5% |
| **8. Galar** | 77–85 | **42,7%** | 23,2% | 0,8% | 98,0% | **50,8%** | 15,8% | 5,0% | 100,0% |
| **9. Paldea** | 85–95 | **33,1%** | 14,1% | 1,2% | 96,9% | **59,6%** | 32,1% | 0,6% | 100,0% |

**Principais gargalos individuais (`WR Comum < 20%` no mesmo nível):**
- **Kanto G2 Misty (Nv 10):** Comum **0,0%** / Otimizado **9,4%** (Gyarados + Starmie no Nv 9–10 contra time de Kanto Nv 10).
- **Kanto G6 Sabrina (Nv 23):** Comum **12,5%** / Otimizado **25,0%** (Mr. Mime com Potência + Faixa de Poder e escassez de golpes Sombrio/Fantasma fortes em Kanto no Nv 23).
- **Kanto E4 Lance (Nv 32):** Comum **2,1%** / Otimizado **93,8%** (Dragonite BST 600 no Nv 32).
- **Kanto C Blue (Nv 32):** Comum **8,3%** / Otimizado **90,6%**.
- **Kalos G6 Valerie (Nv 65):** Comum **4,2%** / Otimizado **96,9%**.
- **Galar G8 Raihan (Nv 82):** Comum **10,4%** / Otimizado **87,5%**.
- **Paldea G5 Larry (Nv 87):** Comum **14,6%** / Otimizado **100,0%**.
- **Paldea G7 Tulip (Nv 88):** Comum **16,7%** / Otimizado **96,9%**.
- **Paldea G4 Kofu (Nv 86) e G6 Ryme (Nv 87):** Comum **18,8%**.

### 4.2 Finais de Paldea (Atual Nv 95 vs Spec Nv 100) e Série da Copa (5 Lutas)

Simulação dedicada contra **Geeta (Campeã de Paldea)** no `PROG_LEVEL` atual (**Nv 95**) e no cenário da Spec (**Nv 100**), com 20 equipes × 5 sementes = 100 lutas por célula:

| Nível do Jogador | Arquétipo | Geeta Nv 95 (Atual) | Geeta Nv 100 (Spec) | Turnos Médios (Nv 100) | HP Restante Médio (Nv 100) |
|---:|---|---:|---:|---:|---:|
| **90** | Comum | 29,0% | **27,0%** | 3,00 | 13,1% |
| **90** | IV Baixo | 14,0% | **12,0%** | 2,67 | 6,6% |
| **90** | Mal Preparado | 1,0% | **1,0%** | 2,52 | 0,3% |
| **90** | Otimizado | 100,0% | **100,0%** | 2,57 | 86,0% |
| **95** | Comum | 35,0% | **26,0%** | 3,13 | 14,1% |
| **95** | IV Baixo | 21,0% | **14,0%** | 2,90 | 8,1% |
| **95** | Mal Preparado | 5,0% | **1,0%** | 2,63 | 0,3% |
| **95** | Otimizado | 100,0% | **100,0%** | 2,57 | 87,8% |
| **100** | Comum | 45,0% | **35,0%** | 3,33 | 17,6% |
| **100** | IV Baixo | 23,0% | **21,0%** | 2,89 | 10,6% |
| **100** | Mal Preparado | 7,0% | **5,0%** | 2,85 | 1,7% |
| **100** | Otimizado | 100,0% | **100,0%** | 2,56 | 87,7% |

**Série completa da Copa de Paldea (5 lutas seguidas E1→E4→Campeã, 100 tentativas):**

| Cenário da Liga | Regra de HP entre Lutas | Arquétipo | Vitória na Série (5/5) | Vitórias Médias / 5 |
|---|---|---|---:|---:|
| Atual (Nv 90–95, Jogador 95) | Cura total (`startHp = nullptr`, atual) | IV Baixo | **0,0%** | 0,60 / 5 |
| Atual (Nv 90–95, Jogador 95) | Cura total (`startHp = nullptr`, atual) | Comum | **12,0%** | 1,79 / 5 |
| Atual (Nv 90–95, Jogador 95) | Cura total (`startHp = nullptr`, atual) | Otimizado | **100,0%** | 5,00 / 5 |
| Atual (Nv 90–95, Jogador 95) | *HP carregado (texto antigo do README)* | Comum | **0,0%** | 0,79 / 5 |
| Atual (Nv 90–95, Jogador 95) | *HP carregado (texto antigo do README)* | Otimizado | **49,0%** | 3,98 / 5 |
| **Finais Nv 100** (Jogador 100) | Cura total (`startHp = nullptr`, atual) | IV Baixo | **0,0%** | 0,36 / 5 |
| **Finais Nv 100** (Jogador 100) | Cura total (`startHp = nullptr`, atual) | Comum | **9,0%** | 1,23 / 5 |
| **Finais Nv 100** (Jogador 100) | Cura total (`startHp = nullptr`, atual) | Otimizado | **100,0%** | 5,00 / 5 |
| **Finais Nv 100** (Jogador 100) | *HP carregado (texto antigo do README)* | Comum | **0,0%** | 0,57 / 5 |
| **Finais Nv 100** (Jogador 100) | *HP carregado (texto antigo do README)* | Otimizado | **50,0%** | 3,88 / 5 |

Conclusão clara: o HP carregado do README tornaria a Copa proibitiva até para times otimizados (`49–50%`); a regra atual de cura entre rodadas (`startHp = nullptr`) é indispensável e precisa apenas ser documentada corretamente no `README.md`.

---

## 5. Estimativa de Grind e Orçamento de XP / Energia

Pelas regras de `xp.h`:
- Curvas: **Rápida** (`4n³/5`, comuns), **Média** (`n³`, raros) e **Lenta** (`5n³/4`, lendários).
- XP por cabeça na vitória: `9 × nivelRival` em rota comum (`18 × nivelRival` em líder de rota, ginásio inédito e Liga inédita). Derrota paga `20%`. Repetir ginásio/Liga paga como rota e sofre redução de `-10%` por nível acima de `foeLv + 5` (mínimo `10%`, `progGymXp`).
- Orçamento de Rotas (`energy.h` / `idle_battle.h`): teto **20**, `+2/h` (**48 pts/dia = máx. 24 lutas/dia** manuais+auto), e rota automática limitada a **12 lutas/dia**.

| Região | Faixa de Nível (`PROG`) | XP Curva Rápida | XP Curva Média | XP Curva Lenta | XP Chefes (1ª vez) | XP Restante (Média) | Lutas de Rota (Média) | Dias Auto (12/dia) | Dias Máx. Regen (24/dia) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **1. Kanto** | 1 → 32 | 26.214 | 32.768 | 40.960 | 5.490 | 27.278 | **190** | 15,8 d | 7,9 d |
| **2. Johto** | 32 → 41 | 28.922 | 36.153 | 45.191 | 8.910 | 27.243 | **85** | 7,1 d | 3,5 d |
| **3. Hoenn** | 41 → 47 | 27.921 | 34.902 | 43.627 | 10.350 | 24.552 | **62** | 5,2 d | 2,6 d |
| **4. Sinnoh** | 47 → 54 | 42.913 | 53.641 | 67.051 | 11.934 | 41.707 | **93** | 7,8 d | 3,9 d |
| **5. Unova** | 54 → 61 | 55.614 | 69.517 | 86.896 | 13.500 | 56.017 | **110** | 9,2 d | 4,6 d |
| **6. Kalos** | 61 → 70 | 92.815 | 116.019 | 145.024 | 15.480 | 100.539 | **172** | 14,3 d | 7,2 d |
| **7. Alola** | 70 → 77 | 90.827 | 113.533 | 141.916 | 17.172 | 96.361 | **147** | 12,2 d | 6,1 d |
| **8. Galar** | 77 → 85 | 126.073 | 157.592 | 196.990 | 19.116 | 138.476 | **190** | 15,8 d | 7,9 d |
| **9. Paldea** | 85 → 95 | 194.600 | 243.250 | 304.063 | 20.790 | 222.460 | **275** | 22,9 d | 11,5 d |
| **Total 1→95** | — | **685.899** | **857.375** | **1.071.718** | **112.742** | **744.633** | **1.324** *(1.224 s/ Kanto-Lenta)* | **110,3 d** | **55,2 d** |
| **Salto 95→100** | 95 → 100 | 114.100 | 142.625 | 178.282 | 0 | 142.625 | **163** *(204 Lenta)* | **13,6 d** | **6,8 d** |

**Diagnóstico de Grind:**
1. **Os chefes pagam apenas ~13,1% do XP da campanha** (112.742 de 857.375 XP na curva Média). Todo o restante depende de Rotas.
2. **Efeito do corte de `5654f4b`:** ao reduzir XP de `3n²/2` para `9n` (~`n/3` vitórias por nível), Kanto (Nv 1→32), Kalos (61→70), Galar (77→85) e sobretudo **Paldea (85→95)** passaram a exigir centenas de lutas de rota (~23 dias só em Paldea no modo automático, ou ~11,5 dias gastando 100% da regeneração diária de energia).
3. **Subir as Finais para o Nv 100 sem aumentar XP de Paldea** adiciona **+163 lutas** (curva Média) ou **+204 lutas** (curva Lenta) — mais ~2 semanas de rota automática. Além disso, como cada Pokémon ganha XP ao estar no time ativo, **trocar um integrante por um recruta recém-nascido em região avançada exige re-farmar desde baixo**, a menos que os recrutas venham no nível da rota (`foeLv`) — o que no jogo atual já ajuda (`idle_battle.h:370`), mas na Fazenda antigos saves ou ovos ainda sofrem.

---

## 6. Efeito de Trocar Golpes e Integrantes (Testes Pareados, 200 Sementes)

Todos os pares abaixo usam **exatamente as mesmas 200 sementes** e **golpes 100% legais aprendidos por `BLEARN` naquele nível**, alterando **apenas 1 golpe ou 1 integrante**:

| Experimento Pareado | Antes | Depois | Delta (p.p.) | Turnos | Seed de Virada |
|---|---:|---:|---:|---:|---|
| **R1/G1 Brock (Nv 8):** Bulbasaur `[1,16,25]` — *Tackle → Vine Whip* (`F10-I`) | 0,0% | **28,0%** | **+28,0** | 2,49 → 2,67 | `0x77ed1864` |
| **R1/G1 Brock (Nv 10):** Mankey `[4,16,56]` — *Tackle → Rock Smash* | 1,0% | **100,0%** | **+99,0** | 4,23 → 3,14 | `0x77ed1864` |
| **R1/G1 Brock (Nv 10):** Troca 1 integrante `[4,16,19] → [4,16,7]` (*Rattata → Squirtle*) | 1,0% | **54,0%** | **+53,0** | 3,33 → 3,21 | `0x77ed1864` |
| **R8/G8 Raihan (Nv 82):** Gyarados `[130,59,135]` — *Hydro Pump → Waterfall* (`F10-I`) | 25,0% | **49,5%** | **+24,5** | 4,09 → 4,53 | `0x812475d5` |
| **R8/G8 Raihan (Nv 82):** Gyarados `[130,59,135]` — *Crunch → Dragon Rush* | 49,5% | **83,5%** | **+34,0** | 4,53 → 3,06 | `0xa15917cf` |
| **R9/G4 Kofu (Nv 86):** Luxray `[59,131,405]` — *Tackle → Discharge* | 34,0% | **96,5%** | **+62,5** | 2,77 → 2,77 | `0x5931f2d8` |
| **R9/G4 Kofu (Nv 86):** Luxray `[59,131,405]` — *Bite → Wild Charge* (`F10-I`) | 34,0% | **50,5%** | **+16,5** | 2,77 → 2,27 | `0xdd9d3849` |
| **Final Paldea Geeta (Nv 100):** Golduck `[18,26,55]` — *Confusion → Hydro Pump* | 0,0% | **62,5%** | **+62,5** | 3,60 → 2,85 | `0x2958ac2d` |
| **Final Paldea Geeta (Nv 100):** Garchomp `[18,26,445]` — *Take Down → Bulldoze* | 0,0% | **91,5%** | **+91,5** | 3,55 → 3,26 | `0x2958ac2d` |
| **Final Paldea Geeta (Nv 100):** Troca 1 integrante `[130,445,9] → [130,445,530]` (*Blastoise → Excadrill*) | 97,0% | **95,0%** | **-2,0** | 2,72 → 2,83 | `0xeea7a4bd` |

**Rastro exato de decisão da IA (Turno 1, semente `20261213`) mostrando a troca de golpe mudando alvo e ação:**
- **Garchomp vs Geeta (Nv 100):**
  - *Antes (`Take Down`):* IA escolhe `Garra de Dragao → Rival #3 (GLIMMET)` (dano estimado **268**), ignorando Glimmora/Kingambit e perdendo **100% das lutas** (`0,0%`).
  - *Depois (`Bulldoze`):* IA escolhe `Terraplanagem → Rival #2 (GLIMMORA)` (dano estimado **772**, 4× super efetivo), sobe para **91,5% de vitórias**.
- **Mankey vs Brock (Nv 10):**
  - *Antes (`Tackle`):* IA escolhe `Investida → Rival #1 (GEODUDE)` (dano estimado **4**), resultando em **1,0%** de vitória.
  - *Depois (`Rock Smash`):* IA escolhe `Esmagar Rocha → Rival #1 (GEODUDE)` (dano estimado **26**), subindo para **100,0%** de vitória.
- **Impacto da fatia `F10-I` (`BMOVE_COUNT` vs `BMOVE_LEGACY`):** golpes como *Vine Whip* (Bulbasaur Nv 8), *Waterfall* (Gyarados físico) e *Wild Charge* (Luxray físico) estão fora de `BMOVE_LEGACY = 162`, portanto **o conjunto automático nunca os seleciona**. O jogador que abre *Escolher golpe* ganha de `+16,5` a `+28,0` p.p. imediatos apenas corrigindo categoria física/especial ou STAB inicial.

---

## 7. Conclusões e Recomendações Priorizadas (Proposta Separada)

1. **[P0] Ajustar `PROG_LEVEL` das Finais de Paldea para Nível 100 (e suavizar a escada R9):**
   - Hoje `progress.h` termina em **89** (Grusha) e **90–95** (Liga). Para atender à spec, recomenda-se manter G1–G7 em progressão suave até G8 = 95–100 e **E1–E4 + Campeã Geeta em 100** (sem alterar as Ligas das regiões anteriores 1–8).
   - Simultaneamente, ajustar `menuCupRival` (ou dar `gene=100`, `tr=15..20` em Paldea Liga) para evitar que o Alto Comando de Paldea seja mais frágil que os líderes G4–G8.
2. **[P0] Revisar `xpFightPool` e/ou bônus regional de XP para eliminar o grind excessivo em Kanto e Paldea:**
   - Com `27 * foeLv`, a campanha exige ~1.324 lutas de rota até o Nv 95 (~1.487 até o Nv 100). Para respeitar a restrição de **não mexer no teto de 20 da energia de Rotas**, recomenda-se elevar o multiplicador de chefes inéditos (`XPK_GYM`/`XPK_CUP` de ×2 para ×3–×4) e/ou aplicar um fator progressivo de XP em Rotas altas (`+50%` a `+100%` acima do Nv 60) para que o jogador atinja o Nv 100 naturalmente ao percorrer as 9 regiões sem semanas de repetição.
3. **[P1] Suavizar gargalos extremos em Kanto (Misty G2, Sabrina G6, Lance E4):**
   - **Misty (G2, Nv 10):** `Gyarados` + `Starmie` dão `0,0%` para times comuns e `9,4%` até para otimizados no Nv 10. Trocar `Gyarados` por `Staryu`/`Goldeen` (ou reduzir `foeLv` de Misty / mover evolução) evita travamento logo no 2º ginásio.
   - **Sabrina (G6, Nv 23):** adicionar ou facilitar acesso a golpes Sombrio/Fantasma em Kanto até o Nv 23 (ou remover `Faixa de Poder` + `Potência` de Mr. Mime).
   - **Lance (E4, Nv 32):** `Dragonite` no Nv 32 cria um muro (`2,1%` Comum); trocar por `Seadra` ou segundo `Dragonair` mantém a identidade sem desequilibrar.
4. **[P1] Corrigir evolução de espécies na Liga de Paldea e os 64 casos de `nivel_ref` em `RIVAL_PLANS`:**
   - Evoluir `#840 Applin → #841 Flapple` (ou `#842 Appletun`), `#443 Gible → #445 Garchomp` (Hassel E4) e `#969 Glimmet → #970 Glimmora` ou outro parceiro evoluído (Geeta C).
   - Regenerar `RIVAL_PLANS` em `tools/gym_plans.py` usando `PROG_LEVEL[r][f]` em vez de `30 + dificuldade`, eliminando os 64 casos em que `rivalApplyPlan` descarta os golpes planejados.
5. **[P2] Atualizar `README.md` e incluir `BMOVE_COUNT` seletivo para golpes físicos de assinatura:**
   - Atualizar o `README.md` (linhas 72 e 458) para refletir a cura entre lutas da Copa (`gyms_battle.ino:124`).
   - Avaliar incluir golpes físicos básicos como *Waterfall* e *Vine Whip* no conjunto automático (`BMOVE_LEGACY` ou lista branca de `battleAutoMoves`) para que atacantes físicos como Gyarados e iniciais de Planta não fiquem dependentes de escolha manual para usar STAB físico.
6. **[Observação — Arte]:** Nenhuma arte/sprite foi criada ou modificada neste estudo (reservado ao Codex).
