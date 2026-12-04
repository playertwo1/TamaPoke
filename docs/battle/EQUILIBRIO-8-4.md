# 8.4 — Regiões fora da faixa (2026-12-04)

Fatia 8.4 do [roadmap da Fase 8](ROADMAP-FASE8.md). A [7.12b](EQUILIBRIO-7-12b.md) calibrou **só Kanto**; as outras 8 regiões usavam as mesmas
constantes e algumas ficaram fora da meta (D4). Esta fatia põe **as 9 regiões** nas faixas, sem tocar no gerador (`tools/gym_plans.py`,
`tools/gen_gyms.py`), nos dados (`gyms_plans.h`) nem nas Rotas/economia.

Metas (D4): ginásios **39–50 %** (média dos 8, 10 equipes, treino 30, Nv30 e Nv60), Copa **12–40 %** (Nv30/50/70, treino 40 e 60), Rotas 56–82 %,
economia 44–99 pontos/dia com 12 lutas/dia.

## O que mudou (`battle_menu.h`)

Uma tabela por região, `MENU_REGION_TUNE[9]` (`MenuRegionTune`), e `menuGymFoeLevel` / `menuCupFoeLevel` ganharam o parâmetro `region`:

| Campo | Significado |
|---|---|
| `gym[2]` | ajuste (em níveis) do rival de ginásio com o time em Nv30 e Nv60; entre os dois interpola, abaixo de Nv30 vale o primeiro, acima de Nv60 segue a inclinação do último tramo |
| `cup[3]` | idem para a Copa, com o time em Nv30 / Nv50 / Nv70 |
| `member[5]` | delta por combate da Copa (alto mando 0–3, campeão 4) somado ao `MENU_CUP_BONUS` {6,7,7,8,9} |

O nível do rival fica `média + MENU_GYM_BONUS_FIRST + gym + ajuste` (ginásio) e `média + MENU_CUP_BONUS[m] + member[m] + ajuste` (Copa).
`MENU_CUP_ADJ_BASE` e `MENU_CUP_ADJ_STEP` (7.12b: −4 e +1 a cada 5 níveis) saíram: eram a mesma tabela com âncoras `{-4, 0, +4}` para todas as regiões.
`MENU_GYM_BONUS_FIRST` (0), `MENU_GYM_TRAIN_PCT` (55) e `MENU_CUP_BONUS` não mudaram. Região desconhecida usa a linha de Kanto.

| Região | `gym` Nv30 / Nv60 | `cup` Nv30 / 50 / 70 | `member` |
|---|---|---|---|
| 0 Kanto | −1 / −2 | −6 / 0 / +3 | 0, 0, −1, 0, +1 |
| 1 Johto | +1 / +1 | −4 / 0 / +4 | — |
| 2 Hoenn | −2 / −5 | −4 / −2 / +2 | — |
| 3 Sinnoh | +1 / +2 | −4 / 0 / +4 | — |
| 4 Unova | −2 / −4 | −2 / 0 / +4 | — |
| 5 Kalos | −3 / −3 | −3 / +3 / +6 | 0, +1, +1, 0, −1 |
| 6 Alola | −5 / −5 | −3 / −2 / −2 | — |
| 7 Galar | −6 / −5 | −4 / −3 / −1 | — |
| 8 Paldea | −6 / −11 | −4 / 0 / +4 | — |

Sinnoh e Paldea (Copa) ficaram com o que tinham. Johto (Copa) também. Os ginásios de Johto (48,3 / 48,9, folga de 1,7 ao teto) e de Sinnoh (Nv60 em 51,0, acima do teto) subiram o rival 1 e 1–2 níveis, só o suficiente para ganhar folga.

### Por que uma tabela de âncoras e não duas constantes por região

Primeiro tentei só constantes por região (a regra antiga `−K + (média−30)/D`, com K e D por região; ginásios `−base − (média−30)/step`). Funcionou para
quase todas, mas não para três casos:

- **Kalos (Copa):** precisa de ajuste **−3 em Nv30, +3 em Nv50 e +6 em Nv70**: sobe 6 níveis no primeiro trecho e 3 no segundo, e a regra linear dá o mesmo passo nos dois; não existe (K, D)
  que feche os três níveis. As âncoras por nível resolvem isso (cada nível é calibrado sozinho). Os elites 1º e 4º de Kalos são o muro (caem 23 % e 39 % dos times em Nv30, treino 40) e o campeão é fraco
  (2 %): um `member` achatado (`0, +1, +1, 0, −1`) levou a margem de Nv30 de ~0 para 3 pontos.
- **Hoenn e Paldea (ginásios):** a distância entre Nv30 e Nv60 é grande (o treino do líder cresce com o nível do time: `time_tr + nível × 55 %`), então o ajuste precisa
  de inclinação: Paldea −6 → −11, Hoenn −2 → −5.
- **Kanto (Copa):** com `member` `{0,0,−1,0,+1}` (3º do alto mando 1 nível mais fraco, campeão 1 mais forte) a menor margem passou de 1,8 para 3,3 pontos.

As âncoras são independentes entre si (o nível Nv30 só usa a âncora de Nv30 etc.), o que permitiu calibrar cada ponto separadamente (varreduras de ajuste fixo
de −12 a +12 por região, 400–500 sementes) e depois conferir tudo junto com as funções de verdade (1000 sementes na Copa).

## Medidas (antes → depois)

Mesmas equipes e sementes de `test/test_menu.cpp` (10 equipes bem montadas; ginásios: 10 equipes × 8 ginásios × 125 sementes, treino 30; Copa: 10 equipes × 1000
sementes). "Antes" = o `HEAD` desta branch (a 7.12b + 7.13 + fatias seguintes, que mudaram os números da tabela da 7.12b). Faixas: ginásios 39–50, Copa 12–40.
Ferramenta: `test/sim_region_adj.cpp` (modo `r`).

### Ginásios (média dos 8, %)

| Região | Nv30 | Nv60 |
|---|---|---|
| 0 Kanto | 40,0 → **42,0** | 40,5 → **45,1** |
| 1 Johto | 48,3 → **41,0** | 48,9 → **45,3** |
| 2 Hoenn | 35,3 → **44,5** | 30,8 → **44,6** |
| 3 Sinnoh | 48,2 → **41,6** | 51,0 (teto) → **45,1** |
| 4 Unova | 32,6 → **45,6** | 35,0 → **45,9** |
| 5 Kalos | 37,1 → **45,4** | 35,5 → **43,7** |
| 6 Alola | 17,3 → **45,8** | 29,4 → **44,8** |
| 7 Galar | 21,3 → **42,4** | 32,3 → **42,9** |
| 8 Paldea | 16,1 → **43,1** | 17,8 → **44,3** |

Folga mínima à faixa agora: 2,05 pontos (Johto Nv30). Antes: 1,03 em Kanto e 7 regiões fora.

### Copa (campeão, %, treino 40 / treino 60)

| Região | Nv30 | Nv50 | Nv70 |
|---|---|---|---|
| 0 Kanto | 13,9 → **21,9** / 23,3 → **34,4** | 18,5 → **15,3** / 37,6 → **31,0** | 13,6 → **16,4** / 34,3 → **35,7** |
| 1 Johto | 25,2 / 36,1 (igual) | 19,2 / 34,9 (igual) | 17,3 / 30,7 (igual) |
| 2 Hoenn | 20,5 / 32,4 (igual) | **11,3 (fora)** → **17,3** / 20,2 → **35,9** | 18,7 → **20,7** / 24,6 → **28,7** |
| 3 Sinnoh | 20,5 / 23,7 (igual) | 22,8 / 27,4 (igual) | 17,7 / 25,5 (igual) |
| 4 Unova | 32,5 → **19,9** / 38,8 → **29,1** | 21,9 / 30,2 (igual) | 19,1 / 22,8 (igual) |
| 5 Kalos | 23,6 → **15,6** / **45,8 (fora)** → **37,0** | 38,6 → **20,5** / **50,0 (fora)** → **35,5** | 26,5 → **15,6** / **44,4 (fora)** → **34,4** |
| 6 Alola | 24,1 → **15,5** / 38,3 → **31,0** | **11,6 (fora)** → **20,1** / 22,0 → **34,3** | **6,2 (fora)** → **18,5** / **10,6 (fora)** → **28,3** |
| 7 Galar | 17,3 / 22,1 (igual) | 16,6 → **19,0** / 26,5 → **29,5** | **1,5 (fora)** → **17,6** / **12,4** → **28,3** |
| 8 Paldea | 27,6 / 36,2 (igual) | 24,6 / 31,2 (igual) | 16,3 / 28,5 (igual) |

Folga mínima à faixa agora: 3,0 pontos (Kalos Nv30 treino 60, 37,0 %); em Kanto 3,3 (antes 1,6). Alola **Nv30 não estava mais acima do teto** quando medi
(24,1 / 38,3 %; os 46 % da 7.12b eram anteriores às fatias 7.13+); o que estava fora em Alola era Nv50 treino 40 e Nv70.
O Nv90 não é meta; a extrapolação segue a inclinação do último tramo (Johto, Sinnoh e Paldea mantêm a mesma reta de antes: +1 a cada 5 níveis).

### Rotas e economia (não dependem de `battle_menu.h`; conferido de novo)

`sim_trail` (9 cenários): `vit_geral` 75,4–81,8 % (faixa 56–82). `econ_week` com 12 lutas/dia: Kanto 50,1 · Johto 63,4 · Sinnoh 94,3 pontos/dia (faixa 44–99).
Com 0 e 6 lutas/dia: 26,3 / 32,9 / 44,9 e 38,0 / 50,6 / 70,7 (os cenários de baixa atividade seguem abaixo de 44, como desde a 7.7; fora da meta de 12 lutas).
**Margem estreita que não é desta fatia:** a Rota de Kanto Nv25 fica em 81,8 % (teto 82).

## Testes

- Ajustados (valor exato, não faixa): `nivel_del_ginasio_de_0_a_7` e `nivel_de_la_copa_crece_por_ronda_y_nivel_del_equipo` (`test/test_menu.cpp`): agora com o parâmetro `region`,
  os valores de Kanto da tabela, interpolação, tetos e regiões desconhecidas, e a conferência de que as âncoras de **todas** as regiões dão exatamente o valor da tabela.
- Novos (mais estritos que antes: a 7.12b só exigia faixa em Kanto): `simulacion_ginasios_en_las_9_regiones_39_a_50` (125 sementes) e `simulacion_copa_en_las_9_regiones_12_a_40`
  (200 sementes, treino 40 e 60, Nv30/50/70). **Nenhum teste de faixa foi afrouxado.** O teste de Kanto com 1000 sementes (12–40 %) e o de ginásios de Kanto (30–62 %) seguem iguais.
- Chamadores atualizados com a região: `gyms_battle.ino` (`gyRegion`), `test/test_rivals.cpp` (`l.region`), `test/sim_battle.cpp`, `test/sim_status.cpp` (Kanto = 0), `test/sim_rival_ablate.cpp`.

## Limites e o que não foi provado

- **Ginásios em Nv45, Alola 52,2 % e Paldea 51,2 %:** acima de 50 em um nível que a meta não mede (a meta é Nv30 e Nv60; Nv45 fica entre as duas âncoras). Os números por nível
  intermediário são ruidosos (equipes e ginásios discretos); se o dono quiser Nv45 também, a solução é uma terceira âncora em `gym`.
- **Galar Nv80** nos ginásios: 38,2 % (um pouco abaixo de 39) pela extrapolação linear; idem não é nível medido.
- O proxy são as 10 equipes "bem montadas" do `test_menu.cpp`; equipes fracas ou de tipos ruins ficam abaixo (Alola e Galar com time fraco seguem muito difíceis, como já era no MENU.md).
- Nenhuma medida na placa: as taxas vêm do simulador (sementes fixas, repetível). Qualquer mudança no motor ou nos dados (8.5 mexe nos nomes e no texto da Faixa Focal) pode mover os números.
- Os `member` de Kanto e Kalos são o único ponto de "gosto de design": mudam quem é o muro da Copa nessas duas regiões (Kanto: Agatha 1 nível mais fraca; Kalos: o campeão fica 1 nível
  mais fraco e os elites 2º e 3º, 1 nível mais fortes). A 8.5 revisa os times da Elite.

## Tentativas

| # | Tentativa | Resultado |
|---|---|---|
| 0 | Linha de base (`HEAD`, 9 regiões, tabela acima) | ginásios: 7 de 9 regiões fora; Copa: Hoenn, Kalos, Alola, Galar fora |
| 1 | Ginásios: deslocamento uniforme por região (−10…+2), 125 sementes | Kanto, Johto, Sinnoh, Unova, Kalos, Alola, Galar fecham; Hoenn e Paldea não: a distância Nv30↔Nv60 é maior que a faixa |
| 2 | Ginásios: `−base − (média−30)/passo` por região | fecha todas (Hoenn base 2 passo 10, Paldea base 6 passo 6, Unova base 2 passo 15…); trocado pela tabela de âncoras Nv30/Nv60 (mais legível, cada ponto separado) |
| 3 | Copa: `−K + (média−30)/D` por região (K 0–10, D 3–100), 200 sementes | fecha Johto, Hoenn (K4 D8), Sinnoh, Unova (K2 D10), Alola (K3 D15), Galar (K4 D15), Paldea; **não** fecha Kalos (nem dá margem em Kanto, 1,85) |
| 4 | Copa: âncoras por nível (ajuste fixo −12…+12 × 500 sementes por região) | cada nível se calibra sozinho; Kalos fica com margem ≤ 0,1 (Nv30: 15,2 / 39,9) |
| 5 | Copa Kalos e Kanto: `member` ∈ {−1,0,+1} por combate × 243 combinações | Kalos `0,+1,+1,0,−1`: margem 2,8 (400 sementes); Kanto `0,0,−1,0,+1`: 3,5 (era 1,8) |
| 6 | Tabela final em `battle_menu.h`, medida com as funções reais (1000 sementes) e `win_tests.sh` | **escolhida** |

## Ferramentas (não entram no `make`)

`test/sim_region_adj.cpp`: `r REGIÃO [sementes-ginásio=125 [sementes-copa=1000]]` mede ginásios (Nv30/45/60/80) e Copa (Nv30/50/70 × treino 40/60) com as funções de `battle_menu.h`;
`g REGIÃO BASE PASSO [sementes] [níveis]` e `c REGIÃO K D [sementes] [DELTAS]` são as varreduras de deslocamento (ver o cabeçalho do arquivo). Compilar como `sim_rival_ablate.cpp`
(`g++ -std=c++17 -O2 -include win_compat.h -I shim -I ../sim/third_party/ArduinoJson/src -o build/sim_region_adj sim_region_adj.cpp shim/shim.cpp ../pet.cpp ../i18n.cpp ../weather.cpp ../holiday.cpp ../stackchan.cpp`).
