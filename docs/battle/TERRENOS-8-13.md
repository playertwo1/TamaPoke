# 8.13 — Terrenos (2026-12-05)

Fatia 8.13 do [roadmap da Fase 8](ROADMAP-FASE8.md), decisão D9 do [questionário](../questionario/2026-12-04-fase8.md): quatro terrenos de campo (elétrico, relvado, névoa, psíquico) que reforçam um tipo ou protegem de status por 5 turnos. Entram como golpes de apoio no **fim** de `BMOVES`, têm evento próprio no replay (`BE_TERRAIN`), aparecem na tela da luta como o clima, a IA os usa com uma regra simples e medida, e as metas de equilíbrio D4 seguem nas 9 regiões.

## 1. Golpes (`tools/curate_moves.py`, `tools/gen_moves.py`, `battle_moves.h`)

`BMOVE_COUNT`: 158 → **162**. Os quatro entram **depois** dos 158 anteriores (índices `158..161`), então nenhum índice antigo muda: saves e `gyms_plans.h` continuam idênticos (`python tools/gen_gyms.py` reproduz tudo sem diferença).

| Índice | ID | Inglês | Português (`BMOVE_NAME_PT`, ASCII) | Tipo | `eff` | Aprendem (por nível, CSV da última geração em que o tinham) |
|---|---|---|---|---|---|---|
| 158 | 604 | Electric Terrain | Terreno Eletrico | Elétrico | `EFF_ELECTRIC_TERRAIN` = 31 | 21 espécies (Magneton #82, Manectric, Luxray, Magnezone, Electivire, Klinklang, Stunfisk, Togedemaru, Tapu Koko, Boltund, Pincurchin…) |
| 159 | 580 | Grassy Terrain | Terreno Relvado | Planta | `EFF_GRASSY_TERRAIN` = 32 | 20 espécies (linha de Oddish/Vileplume #43–45, Tangela, Bellossom, Roserade, Tangrowth, Shaymin, linha de Flabébé, Comfey…) |
| 160 | 581 | Misty Terrain | Terreno de Nevoa | Fada | `EFF_MISTY_TERRAIN` = 33 | 18 espécies (Mr. Mime, Gardevoir, Audino, linha de Flabébé, Meowstic, Spritzee/Aromatisse, Sylveon, Xerneas, Popplio…) |
| 161 | 678 | Psychic Terrain | Terreno Psiquico | Psíquico | `EFF_PSYCHIC_TERRAIN` = 34 | 6 espécies (Musharna, Beheeyem, Tapu Lele, Orbeetle, Indeedee, Calyrex) |

No total **61 espécies distintas** (65 aprendizados) aprendem algum terreno por nível (as demais tabelas de aprendizado ficam bit a bit iguais; `eff` 30 continua livre porque `test_battle_status` exige `!battleIsSupportId(30)`). Cada um é um golpe de apoio (`battleIsSupportId`), sem poder nem precisão (`{tipo, 2, 0, 0, 10, 0, eff, 0}`), PP 10. Gastar um terreno **gasta a ação** do usuário, como qualquer apoio.

Nomes e níveis estão em `tools/moves_curated.json` / `tools/moves_pt.json`; `docs/battle/golpes-lista.md` ganhou a seção de terrenos (162 golpes).

## 2. Regras de cada terreno (`battle.h`, `battle_wx.h`)

Estado novo em `BattleState`: `uint8_t terrain, terrainT, terrainSrc, terrainBy;` (`sizeof(BattleState)` 296 → **300 B**; `BattleMon` continua **46 B**). `BT_NONE, BT_ELECTRIC, BT_GRASSY, BT_MISTY, BT_PSYCHIC`, duração `BATTLE_TERRAIN_TURNS = 5` (o turno em que é usado conta; o fim emite `BE_TIMER_END`, como o clima).

| Terreno | Efeito (vale para os dois lados) |
|---|---|
| **Elétrico** | golpes Elétricos × 13/10 (+30 %); **ninguém adormece** (o sono é bloqueado; os demais status passam). |
| **Relvado** | golpes de Planta × 13/10; no fim de cada turno cura **1/16 do HP máximo** (mínimo 1) de todo Pokémon em pé, depois do Leftovers e **antes** do veneno/queimadura (sem gastar rng). |
| **Névoa** | golpes de Dragão × 1/2 (−50 %); **nenhum status novo** entra (todos bloqueados, `battleCanInflict(m, status, terrain)`). |
| **Psíquico** | golpes de Psíquico × 13/10; **golpes com prioridade > 0** (e o Susto/Fake Out de suporte) **não funcionam**: a IA não os escolhe e, se forçados, emitem `BE_BLOCK` (`value = EFF_PSYCHIC_TERRAIN`) **antes** de gastar rng. |

Regras de conjunto:
- **Um terreno por vez**: um terreno novo **substitui** o anterior e reinicia os 5 turnos. Repetir o **mesmo** terreno enquanto está ativo não faz nada (o golpe é recusado como falha de suporte, sem gastar rng; a IA nem o escolhe).
- **Clima**: independente. O multiplicador do terreno (`battleTerrainMul`) aplica-se **depois** do multiplicador do clima na mesma conta de dano (`battleFx`), e os dois prazos correm separados (`BATTLE_WX_TURNS` e `BATTLE_TERRAIN_TURNS`). Sem terreno (`BT_NONE`) a conta é exatamente a de antes.

## 3. Regra da IA (`battleTerrainValue` / `battleTerrainWanted` / `battleIsLowImpact`)

A IA usa um terreno quando **as três** condições valem:
1. **Vale a pena** (`battleTerrainValue`, simples e medida):
   - Elétrico/Relvado/Psíquico: o time próprio tem ≥ 2 golpes de dano do tipo reforçado e **mais** que o rival;
   - Elétrico (proteção): algum rival pode dar sono e o time próprio tem menos Pokémon que podem dar sono;
   - Névoa: mais Pokémon do rival que podem dar status do que do próprio time, e o próprio time não leva mais golpes de Dragão que o rival;
   - Psíquico (proteção): o rival tem mais Pokémon com prioridade (ou Susto) do que o próprio time.
2. **Não repete** enquanto dura (`s.terrain != terrain`) e não pisa num terreno que também lhe convém.
3. **Custa pouco**: só nos **primeiros turnos** (`s.turn <= BATTLE_TERRAIN_MAX_TURN = 2`) e só se o melhor golpe do usuário tira **menos de 25 %** (`BATTLE_TERRAIN_LOWIMPACT_PCT`) da vida média dos rivais em pé (`battleIsLowImpact`) — um terreno gasta a ação, então só compensa a quem de qualquer forma bateria pouco.

Em `battleChooseAttack` o terreno Psíquico remove da escolha os golpes com prioridade. Em `battleSupportTarget` o Fake Out é bloqueado sob Psíquico.

### Conjunto automático (`battleAutoMoves`, `battle_moveset.h`)
O laço de apoio automático **ignora** terrenos. No fim, o terreno só entra no **último** slot (`slot = used < 4 ? used : 3`) se o conjunto não tem outro apoio **e** há ≥ 2 golpes de dano do tipo reforçado entre os slots já preenchidos (Elétrico/Relvado/Psíquico). Névoa nunca entra automaticamente. Resultado: de 6150 combinações (1025 espécies × 6 níveis) **só 21** conjuntos mudam (hash `sets_old` vs `sets_new`); o jogador pode pôr qualquer terreno que a espécie aprenda por nível.

### Medidas da regra (`test/sim_terrain.cpp`)
O terreno gasta a ação do usuário, e isso domina o valor. Resultados de A/B com o mesmo duelo e as mesmas sementes (72 ginásios, Nv70, treino 30):

| Tentativa | Efeito no % de vitórias (com − sem o golpe) |
|---|---|
| Terreno "grátis" (sem custar ação, só para medir) | +2 … +15 pontos, conforme o terreno |
| Terreno pagando a ação, regra livre (sempre que "vale") | ≈ −13 pontos |
| Regra final (vale + custa pouco + turnos 1–2) | **−0,1 … −0,2 pontos** (neutra) |

Com a regra final a IA abre um terreno em ~3–4 % das lutas quando o terreno é **forçado** no 4º slot de 46–61 espécies, e em ~9–10 % das lutas com os conjuntos automáticos. Nunca piora o equilíbrio de forma mensurável. **Item para o dono (pendência de desenho):** se se quiser que o terreno seja claramente positivo para quem o usa, o caminho é torná-lo "grátis" (por exemplo ativar no início da luta, sem gastar ação); isso é uma mudança de regra, não de ajuste.

## 4. Evento, replay e texto

- `BE_TERRAIN` entra no **fim** de `enum BattleEventType` (depois de `BE_RECHARGE`); `sizeof(BattleEvent) == 4`. Formato `{turn, actor | target<<4, BE_TERRAIN, value}` com `value = BT_*` (1..4); **não gasta rng**. É emitido logo depois do `BE_SUPPORT` do golpe de terreno.
- Fim do prazo: `BE_TIMER_END` com `terrainSrc` (o `EFF_*_TERRAIN` que o abriu), igual ao clima. Substituição: o novo `BE_TERRAIN` já troca o indicador.
- `replayActionEnd` inclui `BE_TERRAIN` (fecha a ação do usuário, sem criar ação fantasma); `ReplayView` ganhou `uint8_t terrain`: `BE_TERRAIN` o define e `BE_TIMER_END` de terreno o limpa.
- Textos ASCII em `i18n.h` / `i18n.cpp`:

| Chave | EN | PT |
|---|---|---|
| `S_BT_ELECTRIC` | Electric Terrain | Terreno eletrico |
| `S_BT_GRASSY` | Grassy Terrain | Terreno relvado |
| `S_BT_MISTY` | Misty Terrain | Terreno de nevoa |
| `S_BT_PSYCHIC` | Psychic Terrain | Terreno psiquico |
| `S_REPLAY_TERRAIN` | `{1}!` | `{1} ativo!` |

- **Tela** (`gyms_battle.ino`): a linha do turno mostra o terreno ativo depois do clima (`T1  Electric Terrain`); o golpe aparece como "X used/usou <Terreno>" com a segunda linha "<Terreno>!" / "<Terreno> ativo!". O buffer da linha do turno passou a 72 B.
- Ferramenta de prova no simulador: `BATMOVES a b c d` (console) fixa os 4 golpes do time A na prática (`gymsPracticeForceMoves`), usada em `sim/scripts/terrenos-8-13.txt`.

### Custo do `BattleLog` (≤ 2048 B, `BATTLE_LOG_MAX = 511`)
| Medida | 8.12 | 8.13 |
|---|---|---|
| `battle.diez_mil_batallas` (golpe padrão) | 134 / 511 | **134 / 511** |
| 1000 lutas 3v3 completas sem terreno (`recharge`) | 127 / 511 | **127 / 511** |
| 1000 lutas com terrenos forçados + cura relvada (`terrain.el_log_cabe…`) | — | **288 / 511** (0 overflows) |

Cada terreno custa 1 evento ao abrir (`BE_SUPPORT` + `BE_TERRAIN`) + 1 ao fechar (`BE_TIMER_END`); o relvado soma 1 `BE_HEAL` por Pokémon ferido por turno (a cura não emite evento se o HP já está cheio) — é isso que leva o pior caso do estresse a 288.

## 5. Determinismo (provas)

- **Huella FNV de 1500 lutas sem terreno** (golpes 0..157, itens, bagas, clima, status): calculada com `test/golden_terrain.cpp` contra a árvore da 8.12 (`git archive HEAD`) e contra a árvore nova → **idêntica**; fixada em `test/test_terrain.cpp` (`lutas_sin_terreno_dan_exactamente_lo_de_antes…`). Vencedor, turnos, `s.rng`, log inteiro e HP final de cada luta batem.
- **Conjuntos automáticos** (1025 espécies × Nv {1, 15, 30, 50, 70, 100}): idênticos à 8.12 exceto os 21 em que o terreno ocupa o último slot (`los_conjuntos_automaticos…`).
- **`python tools/gen_gyms.py`**: `gyms.h`, `gyms_plans.h`, `tools/gyms_plans.json`, `docs/battle/lideres-planos.md` não mudam; `git status` não os lista.

## 6. Equilíbrio nas 9 regiões (metas D4)

Metas: ginásios **39–50 %**, Copa **12–40 %**, Rotas **56–82 %**, economia **44–99 pontos/dia**. Medido com `test/sim_region_adj.cpp` (125 sementes nos ginásios, 1000 na Copa; treino 30 / Copa treino 40 e 60) nas duas árvores: a **8.12** (`git archive`) e a **8.13**. **Nenhuma constante de `MENU_REGION_TUNE` mudou e nenhum teste foi afrouxado**: as 9 saídas são **byte a byte idênticas** (nenhum time de referência abre terreno nas lutas de ginásio/Copa dessas simulações, porque os planos dos líderes e os conjuntos de referência não os levam).

### Ginásios (média dos 8, treino 30)
| Região | Nv30 antes → depois | Nv60 antes → depois |
|---|---|---|
| 0 Kanto | 42,02 → **42,02 %** | 46,12 → **46,12 %** |
| 1 Johto | 41,05 → **41,05 %** | 46,08 → **46,08 %** |
| 2 Hoenn | 44,53 → **44,53 %** | 44,69 → **44,69 %** |
| 3 Sinnoh | 41,65 → **41,65 %** | 45,26 → **45,26 %** |
| 4 Unova | 45,57 → **45,57 %** | 43,63 → **43,63 %** |
| 5 Kalos | 45,39 → **45,39 %** | 44,72 → **44,72 %** |
| 6 Alola | 45,84 → **45,84 %** | 45,02 → **45,02 %** |
| 7 Galar | 42,37 → **42,37 %** | 40,92 → **40,92 %** |
| 8 Paldea | 43,11 → **43,11 %** | 44,27 → **44,27 %** |

(Também Nv45/Nv80: máximo 52,22 % em Alola Nv45 e mínimo 38,19 % em Galar Nv80, os mesmos valores da 8.12 — fora da janela de teste, que cobre Nv30/Nv60.)

### Copa (campeão %, treino 40 / treino 60)
| Região | Nv30 | Nv50 | Nv70 |
|---|---|---|---|
| 0 Kanto | 21,87 / 34,44 | 15,43 / 33,75 | 16,49 / 37,60 |
| 1 Johto | 25,17 / 36,12 | 19,16 / 34,96 | 17,27 / 30,65 |
| 2 Hoenn | 20,49 / 32,38 | 16,61 / 35,58 | 19,87 / 27,94 |
| 3 Sinnoh | 20,53 / 23,73 | 26,19 / 34,06 | 18,77 / 31,03 |
| 4 Unova | 19,92 / 29,15 | 31,29 / **39,47** | 27,16 / 32,78 |
| 5 Kalos | 15,59 / 36,99 | 20,38 / 35,40 | 15,47 / 36,03 |
| 6 Alola | 15,49 / 31,00 | 24,36 / **39,42** | 22,15 / 32,54 |
| 7 Galar | 17,34 / 22,08 | 19,24 / 29,88 | 17,80 / 28,95 |
| 8 Paldea | 27,59 / 36,24 | 24,58 / 31,13 | 16,33 / 28,63 |

"Antes" = estes mesmos números (8.12 idêntica). As margens estreitas herdadas da 8.12 continuam: Unova Nv50 tr60 (39,47 %) e Alola Nv50 tr60 (39,42 %).

### Rotas e economia
- **Rotas** (`sim_trail`): `vit_geral` **75,4–81,9 %** (meta 56–82 %), igual à 8.12.
- **Economia** (`econ_week`, 12 lutas/dia): Kanto Nv25 **50,1**, Johto Nv40 **63,4**, Sinnoh Nv60 **94,3** pontos/dia, iguais à 8.12 (meta 44–99).

## 7. Provas e firmware

- **Testes C++ (`bash test/win_tests.sh`):** `813 tests, 996888 asserts, 813 passed, 0 failed` (17 testes novos em `test/test_terrain.cpp`: golpes no fim, huella, tamanhos/enum, dano de cada terreno, bloqueio de sono/status, cura relvada, prioridade sob psíquico, duração, substituição, clima, regra da IA, porta de baixo impacto, replay, textos, estresse de log, conjuntos automáticos). Ajustes conscientes em `test_moves.cpp` (`BMOVE_COUNT` ≤ 170) e `test_recharge.cpp` (`BMOVE_COUNT >= 158`).
- **Testes Python:** `python test/test_tools.py` → 45/45; `python tools/gen_gyms.py` não altera `gyms*.h`.
- **Capturas** (`sim/scripts/terrenos-8-13.txt`, rodado de `sim/build`: `./tamapoke_sim.exe --headless --script ../scripts/terrenos-8-13.txt --shots ../../docs/battle/img/terrenos-8-13`): `en-01-electrico.png`, `en-02-relvado.png`, `en-03-nevoa.png`, `en-04-psiquico.png` e as quatro `pt-0N-*.png`. Conferidas uma a uma: linha do turno com o terreno, "X used/usou <Terreno>" e a segunda linha.
- **Firmware ESP32-S3 (`arduino-cli compile --warnings=all`):** flash **2.069.115 B / 3.145.728 B (65 %)** (8.12: 2.066.423 B, +2.692 B), RAM **89.620 B / 327.680 B (27 %)** (8.12: 89.612 B), **zero avisos novos** em `battle*.h`, `gyms_battle.ino`, `console.ino`, `i18n.*` (os avisos que aparecem são de arquivos não tocados: `pet.cpp`, `wifisync.cpp`, `farm_ui.ino`, `gyms.ino`, bibliotecas).

## 8. Ferramentas novas (não entram no `make`)

- `test/golden_terrain.cpp` + `test/terrain_golden.h`: huella das lutas sem terreno e dos conjuntos automáticos (`golden_terrain sets`); compilar contra a árvore antiga e a nova e comparar.
- `test/sim_terrain.cpp`: `sim_terrain [sementes=20] [nivel=70] [todas=0]` mede com/sem o golpe de terreno nos 72 ginásios; `todas=1` força o terreno aprendido no 4º slot das 46–61 espécies que o aprendem.

## 9. Pendências

- Decisão de desenho do dono: terreno que gasta ação fica neutro no equilíbrio (seção 3); torná-lo grátis o faria positivo.
- Os planos dos líderes (`gym_plans.py`) não usam terrenos de propósito (regenerar sem diferenças); incluí-los exigiria nova rodada de equilíbrio.
- 8.14 (chefes com fases) herda as margens estreitas da Copa Unova/Alola Nv50 tr60 (ver seção 6).
