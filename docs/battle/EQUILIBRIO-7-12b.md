# 7.12b — Equilíbrio dos times rivais (2026-12-04)

A 7.12a deu a cada rival de ginásio, elite e campeão 4 golpes, passiva, item e baga explícitos (`battle_rival.h`, `gyms_plans.h`).
Isso deixou os líderes mais fortes que o conjunto automático da 7.7 e tirou ginásios e Copa de Kanto das faixas. Esta fatia
**só recalibra constantes de nível** em `battle_menu.h`; o gerador (`tools/gym_plans.py`, `tools/gen_gyms.py`), os dados
(`gyms_plans.h`) e o relatório `lideres-planos.md` **não mudaram**.

## Ajuste final

| Constante (`battle_menu.h`) | 7.7 / 7.12a | 7.12b | Efeito |
|---|---|---|---|
| `MENU_GYM_BONUS_FIRST` | 2 (nível do rival = média + 2 … + 9) | **0** (média + 0 … + 7) | o rival do ginásio 1 tem o nível médio do time e o do 8 tem +7 |
| `MENU_CUP_ADJ_BASE` (antes `- 2` fixo) | 2 | **4** | Copa: ajuste de nível inicial −4 |
| `MENU_CUP_ADJ_STEP` (antes `/ 4` fixo) | 4 | **5** | Copa: +1 nível do ajuste a cada 5 níveis médios acima de 30 |
| `MENU_GYM_TRAIN_PCT` (55 %), `MENU_CUP_BONUS` {6,7,7,8,9} | — | sem mudança | — |

Testes de valor exato ajustados (não as faixas): `nivel_del_ginasio_de_0_a_7` (era `_de_2_a_9`) e `nivel_de_la_copa_crece_por_ronda_y_nivel_del_equipo`
(`test/test_menu.cpp`). **Nenhuma faixa foi afrouxada.**

Por que o ajuste é pequeno: com o bonus em +0, o rival de 7.12a (item, baga, golpes do plano) fica com a mesma taxa de vitória que o automático da 7.7
tinha em +2 (≈ 2 níveis de força). A Copa precisa de um pouco mais porque o alto mando é de dificuldade crescente e a regra antiga somava
+1 nível a cada 4 níveis do time (o rival chegava a Nv86 contra um time Nv70).

## Medidas (Kanto, 10 equipes bem montadas)

### Ginásios (`test/sim_status.sh`, 10 equipes × 8 ginásios × 125 sementes, treino 30; alvo 39–50 %)

| Nível | 7.12a (antes) | 7.12b (depois) |
|---|---|---|
| Nv30, sem status do rival | 30,66 % | **40,03 %** |
| Nv30, com status do rival | 30,66 % | **40,03 %** |
| Nv60, sem status do rival | 37,74 % | **40,49 %** |
| Nv60, com status do rival | 37,74 % | **40,49 %** |

(O rival com plano explícito ignora a opção "com status": o golpe de status já vem no plano, por isso as duas colunas são iguais, como já eram.)
Por ginásio de Kanto (antes → depois): Nv30: 76,9→83,2 · 5,8→38,5 · 25,6→29,3 · 84,2→87,0 · 41,9→56,7 · 9,7→10,5 · 1,1→9,0 · 0,1→6,0;
Nv60: 77,0→78,5 · 13,0→16,6 · 28,5→29,6 · 92,6→96,4 · 60,1→67,0 · 10,6→14,3 · 0,5→1,5 · 19,7→20,1.
O ginásio 2 (Misty) era o mais afetado (5,8 % com Faixa Focal + Placa de Água); os ginásios 6–8 continuam duros a Nv30 com treino 30, como na 7.7.

### Copa de Kanto (`menu.simulacion_copa_cura_total_y_rivales_sin_entrenar`, 1000 sementes/equipe, faixa 12–40 %)

| Nível | treino 40 antes | treino 40 depois | treino 60 antes | treino 60 depois |
|---|---|---|---|---|
| Nv30 | 11,39 % (falha) | **14,88 %** | 15,65 % | **24,29 %** |
| Nv50 | 8,87 % (falha) | **19,31 %** | 19,68 % | **36,95 %** |
| Nv70 | 6,96 % (falha) | **14,53 %** | 17,65 % | **34,30 %** |

(7.7: 14,01 / 22,92 / 19,91 com treino 40 e 25,01 / 37,89 / 34,66 com treino 60: a Copa voltou ao mesmo patamar.)
Onde o time cai (treino 40, 300 sementes, antes): Nv50/70 quase 71 % caem no 3º do alto mando (Agatha, Fantasma); depois: 46 % / 67 % — o 3º continua sendo
o muro, e o que muda é quem chega ao campeão.

### Rotas e economia (não usam `battle_menu.h`; `idleFightRun` com o conjunto automático)

Conferido que `sim_trail.cpp`, `econ_week.cpp` e `idle_battle.h` não incluem `battle_menu.h` nem usam as constantes acima. Resultados idênticos aos da 7.9:
- `sim_trail` (9 cenários): `vit_geral` 75,4–81,8 % (faixa 56–82).
- `econ_run` com 12 lutas/dia: Kanto 50,1 · Johto 63,4 · Sinnoh 94,3 pontos/dia (faixa 44–99). Com 0 e 6 lutas: 26,3/32,9/44,9 e 38,0/50,6/70,7
  (os cenários de baixa atividade seguem abaixo de 44 como na 7.7; não fazem parte da meta de 12 lutas).

## Todas as regiões (10 equipes × 8 ginásios × 125 sementes, treino 30; só informativo, o teste só exige Kanto 30–62 %)

| Região | Ginásios Nv30 antes → depois | Ginásios Nv60 antes → depois | Copa tr40 Nv30 / Nv50 / Nv70 antes | depois |
|---|---|---|---|---|
| 0 Kanto | 30,7 → 40,0 | 37,7 → 40,5 | 11,4 / 9,0 / 6,9 | 14,6 / 19,0 / 15,0 |
| 1 Johto | 34,8 → 48,3 | 42,4 → 48,9 | 19,9 / 21,8 / 14,4 | 37,2 / 29,7 / 25,7 |
| 2 Hoenn | 29,7 → 35,3 | 26,5 → 30,8 | 8,1 / 5,8 / 4,3 | 18,6 / 8,7 / 12,9 |
| 3 Sinnoh | 38,7 → 48,2 | 45,1 → 51,0 | 20,1 / 8,8 / 7,1 | 24,7 / 14,7 / 12,9 |
| 4 Unova | 24,1 → 32,6 | 28,6 → 35,0 | 26,2 / 11,0 / 9,3 | 33,8 / 16,9 / 18,1 |
| 5 Kalos | 26,3 → 37,1 | 30,7 → 35,6 | 10,5 / 19,6 / 5,3 | 31,7 / 32,6 / 20,5 |
| 6 Alola | 12,7 → 17,3 | 23,9 → 29,4 | 15,1 / 8,3 / 3,9 | 46,1 / 16,5 / 7,6 |
| 7 Galar | 17,2 → 21,3 | 28,2 → 32,3 | 10,3 / 1,6 / 0,0 | 18,3 / 9,1 / 1,3 |
| 8 Paldea | 11,1 → 16,1 | 15,6 → 17,8 | 12,2 / 12,3 / 11,5 | 22,9 / 21,4 / 16,7 |

As regiões difíceis ficam alcançáveis: Alola, Galar e Paldea chegam a 16–32 % nos ginásios (média dos 8) e entre 1 e 46 % na Copa (treino 40). Pontos fracos que
**não** são de 7.12b: Galar Nv70 treino 40 (1,3 %) e Alola Nv70 (7,6 %) seguem quase fora de alcance (com treino 60: 10,7 % e 14,6 %); Alola Nv30 na Copa
(44,5 % no teste com 40 sementes, 46 % com 200) fica acima de 40 %. Nenhum teste exige faixa nessas regiões; a 7.13 mexe no alto mando e nos campeões.

## Tentativas (Kanto, ginásios Nv30 / Nv60 e Copa treino 40 Nv30 / Nv50 / Nv70)

Ferramentas: `test/sim_rival_ablate.cpp` (ginásios) e `test/sim_cup_levels.cpp` (Copa), não entram no `make`.

| # | Tentativa | Ginásios Nv30 / Nv60 | Copa tr40 (Nv30 / 50 / 70) | Resultado |
|---|---|---|---|---|
| 0 | 7.12a, sem mudar nada | 30,66 / 37,74 | 11,4 / 8,9 / 7,0 | fora das faixas |
| 1 | Ablação (Nv30, todos os ginásios): sem baga / sem item / sem passiva / golpes automáticos / sem nada do plano | 31,48 / 34,76 / 32,20 / 33,25 / 41,66 | — | nenhum fator sozinho resolve; o item pesa mais (Misty 5,8→28,2 %) |
| 2 | Treino do rival 55 %→40 % / 30 % | 31,55 / 39,29 e 32,31 / 41,16 | — | Nv30 segue baixo |
| 3 | Bonus de nível +2→+1 | 34,34 / 38,14 | — | insuficiente |
| 4 | Item e baga fora dos ginásios 1–2 e baga fora do 3–4 (regra de progressão do gerador) | 33,58 / 39,43 | — | insuficiente no Nv30 |
| 5 | Item e baga fora dos ginásios 1–4 | 34,68 / 42,31 | — | insuficiente no Nv30 |
| 6 | **Bonus +2→+0** (escolhida) | **40,03 / 40,49** | — | dentro, só com constante |
| 7 | Bonus +0 e sem item/baga nos ginásios 1–2 (e sem baga no 3–4) | 41,22 / 42,68 | — | dá mais folga, mas muda 36 líderes do gerador sem necessidade |
| 8 | Copa: −1 nível em todas as rodadas (K=3) | — | 12,2 / 10,1 / 8,3 | falha Nv50 e Nv70 |
| 9 | Copa: −2 níveis em todas as rodadas | — | 14,6 / 12,6 / 9,5 | falha Nv70 |
| 10 | Copa: sem item no alto mando e campeão | — | 13,6 / 15,0 / 12,9 | no limite; tira o item justo da 7.13 |
| 11 | Copa: `/6 − 3` | — | 12,2 / 18,7 / 16,8 (tr60 20,0 / 37,1 / 39,0) | Nv30 e tr60 Nv70 sem folga |
| 12 | Copa: `/5 − 3` | — | 12,2 / 12,6 / 12,7 | sem folga |
| 13 | Copa: **`/5 − 4`** (escolhida) | — | **14,9 / 19,3 / 14,5** (tr60 24,3 / 37,0 / 34,3) | dentro, folga ≥ 2,5 pts na parte baixa e 3,0 na alta |

Por que não mexer no gerador: com só o bonus de nível as duas faixas fecham, e o plano de cada líder (golpes, passiva, item, baga) continua o da 7.12a;
tirar golpe ou item dos primeiros ginásios só entraria se a folga de 1 ponto (40,03 % contra 39 %) incomodar. As sementes são fixas (resultado repetível), mas
qualquer mudança futura no motor ou nos dados (7.13) pode movê-la.

## O que não foi provado

- Nenhuma medida na placa (7.0) e firmware (`arduino-cli`) não foi compilado: o WSL segue parado (NOT_RUN).
- A folga do Nv30 nos ginásios de Kanto é de ~1 ponto; a Copa tr60 no Nv50 fica em 37 % (40 % é o teto).
- A luta de ginásio no simulador não foi aberta: só muda o nível do rival (2 níveis a menos), a tela não muda.
