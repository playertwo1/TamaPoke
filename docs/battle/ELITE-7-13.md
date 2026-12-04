# 7.13 — Elite dos Quatro e campeões (2026-12-04)

Os 45 times da Liga (9 regiões × (4 da Elite + 1 campeão), 135 Pokémon; contagem real conferida em `tools/gyms_data.json`) ganharam
personalidade por regra determinística no gerador. A lista para o usuário vetar está em **`docs/battle/elite-campeoes.md`** (gerada: nome, região, time com
posição, 4 golpes com a assinatura marcada, passiva, item, baga e o plano de uma frase). `docs/battle/lideres-planos.md` (gerado) traz os 117 com a
assinatura marcada (★) na elite e nos campeões. Os 72 ginásios **não mudaram** (checksum FNV-1a dos 216 Pokémon igual ao da 7.12b, teste
`liga_no_toca_los_gimnasios_ni_el_formato`); Rotas e trilha não usam a Liga.

## O que muda, por regra (`tools/gym_plans.py`: `monta_liga`; sem aleatoriedade, idempotente)

| # | Regra | Detalhe |
|---|---|---|
| 1 | Assinatura (★) | um golpe fixo por Pokémon. Atacante: o melhor golpe do tema (ou do próprio tipo). Parede/suporte: o golpe de status do tema (a 1ª opção de `THEME_STATUS` que a espécie aprende). Sem repetir golpe **nem efeito de status** em dois membros do mesmo treinador. Sempre entre os 4 golpes |
| 2 | Item | atacante frágil: Faixa Focal; senão a Placa do tipo da assinatura ou Faixa de Poder. Parede: Sobras (HP base ≥ 90) ou o Colete da defesa mais fraca. Suporte: Faixa Focal se frágil, senão Sobras |
| 3 | Baga | resistência (Fogo/Água/Planta) ao tipo que mais ameaça o membro; sem fraqueza a eles: parede Cura, suporte Antiestado. Atacante sem baga: nenhuma, **exceto** o ás do time (maior soma de stats base) e todos os atacantes do campeão, que levam Baga de Cura |
| 4 | Passiva | atacante Moxie (frágil: Potência antes); parede Armadura/Regeneração; suporte Intimidar/Regeneração; assinatura de clima = Invocador; nunca Robustez com Faixa Focal |
| 5 | Posição | o 3º do time (fica atrás, recebe metade do dano físico) é o que mais serve: suporte > frágil > parede > atacante, a igual classe o de menor Defesa base. Os outros dois mantêm a ordem original. **A ordem do time da Liga em `gyms.h` passou a ser essa** (o JSON do anime não muda) |
| 6 | Plano | uma frase: arquétipo (ofensiva / muralha / de controle / equilibrada), quem abre com que assinatura e quem fica atrás |
| 7 | Quatro golpes de verdade | na 7.12b 28 membros da Liga tinham vagas vazias (35 vagas) por lista de aprendizado curta; agora **0 vagas em 135 membros**: completa com golpes aprendidos e, para 21 pares espécie/golpe, uma lista curada (`LEAGUE_CURATED_MOVES`, só vale para a Liga: `rivalApplyPlan(..., league=true)`) |

Honestidade sobre o "item mais forte do campeão": a hipótese era Colete nas paredes do campeão; a simulação mostrou o contrário (tabela abaixo, tentativa 1→2), então
o campeão usa a mesma regra de item da Elite e a diferença do campeão está na baga.

## Flash

A tabela `RIVAL_PLANS` já tinha os 5 postos da Liga: **não cresce** (`sizeof` 2457 B, igual à 7.12). Assinatura, "frágil" e plano vivem só no JSON/Markdown (host).
Custo novo no firmware: `LEAGUE_CURATED_MOVES` = 21 entradas × 4 B = **84 B** de flash + ~40 B de código de `rivalLeagueMoveCurated` (estimado, sem medida). O firmware segue
em ~65 % (~2,05 MB); **não foi compilado** (arduino-cli não está instalado nesta máquina: NOT_RUN).

## Equilíbrio

Alvos: Copa 12–40 % (Kanto, Nv30/50/70, treino 40 e 60, 1000 sementes × 10 equipes: `menu.simulacion_copa_cura_total_y_rivales_sin_entrenar`), ginásios 39–50 %, Rotas 56–82 %.
**Nenhuma faixa foi afrouxada e nenhuma constante `MENU_CUP_*` mudou**: tudo foi resolvido com regras do gerador para a Liga (a ordem de tentativas pedida: item/baga primeiro).

### Tentativas (Kanto; `test/sim_cup_levels.cpp`, só o gerador muda)

| # | Tentativa | Kanto treino 40 (Nv30 / 50 / 70) | Kanto treino 60 (Nv30 / 50 / 70) | Alola Nv30 tr40 | Galar Nv70 tr40 | Resultado |
|---|---|---|---|---|---|---|
| 0 | 7.12b (antes: regras genéricas) | 14,88 / 19,31 / 14,53 | 24,29 / 36,95 / 34,30 | 46,14 | 1,45 | referência |
| 1 | personalidade completa: ordem + assinatura + item (campeão com Colete) + passiva | 15,29 / 20,07 / 15,38 | 25,62 / **40,08** / 36,74 | 45,40 | 1,88 | **falha** (40,08 > 40) |
| 1a | só a ordem (o 3º atrás) | 14,79 / 20,21 / 15,43 | 23,75 / 38,18 / 35,59 | — | — | ordem = +1,2 pt |
| 1b | assinatura e passiva sozinhas | idênticas à 0/1 | idênticas | — | — | sem efeito em Kanto |
| 2 | campeão sem Colete (Sobras se HP ≥ 90, a regra da Elite) | 14,79 / 20,21 / 15,43 | 23,75 / 38,18 / 35,59 | 45,40 | 1,88 | dentro, folga só 1,8 pt |
| 3 | + Baga de Cura nos atacantes do campeão | = 2 em Kanto | = 2 | 25,27 | 1,80 | corrige Alola Nv30; Kanto igual |
| 4 | + Baga de Cura em todos os atacantes sem baga da Liga | 14,26 / 17,97 / 13,50 | 23,12 / 34,39 / 31,49 | 24,40 | 1,69 | folga 1,5 pt embaixo: descartada |
| 5 | + Baga de Cura só no ás atacante da Elite | 14,53 / 20,10 / 15,33 | 23,35 / 37,60 / 35,41 | 29,33 | 1,70 | boa, mas o campeão ainda cai em Alola |
| 6 | 3 + 5 (**escolhida**) | 14,53 / 20,10 / 15,33 | 23,35 / 37,60 / 35,41 | 24,42 | 1,70 | folga ≥ 2,4 pt nos dois lados |
| 7 | 6 + 4 golpes reais em todos os membros (35 vagas → 0) — **estado final** | **13,88 / 18,51 / 13,59** | **23,34 / 37,57 / 34,32** | **24,06** | **1,52** | dentro (folga 1,6 pt embaixo, 2,4 em cima) |

### Estado final por região (10 equipes × 1000 sementes; só Kanto tem faixa exigida pelo teste)

| Região | Copa tr40 Nv30 / 50 / 70 antes → depois | Copa tr60 Nv30 / 50 / 70 antes → depois |
|---|---|---|
| 0 Kanto | 14,9 / 19,3 / 14,5 → **13,9 / 18,5 / 13,6** | 24,3 / 37,0 / 34,3 → **23,3 / 37,6 / 34,3** |
| 1 Johto | 37,1 / 29,8 / 25,0 → 25,2 / 19,2 / 17,3 | 52,9 / 50,2 / 40,4 → 36,1 / 34,9 / 30,7 |
| 2 Hoenn | 18,5 / 9,3 / 12,8 → 20,5 / 11,3 / 18,7 | 24,8 / 22,0 / 25,8 → 32,4 / 20,2 / 24,6 |
| 3 Sinnoh | 24,0 / 14,3 / 12,2 → 20,5 / 22,8 / 17,7 | 28,9 / 25,9 / 25,6 → 23,7 / 27,4 / 25,5 |
| 4 Unova | 34,3 / 16,7 / 18,3 → 32,5 / 21,9 / 19,1 | 41,4 / 25,1 / 21,2 → 38,8 / 30,2 / 22,8 |
| 5 Kalos | 31,0 / 33,0 / 20,2 → 23,6 / 38,6 / 26,5 | 49,6 / 49,7 / 33,4 → 45,8 / 50,0 / 44,4 |
| 6 Alola | **46,1** / 16,0 / 7,4 → **24,1** / 11,6 / 6,2 | 58,8 / 29,8 / 13,8 → 38,3 / 22,0 / 10,6 |
| 7 Galar | 18,2 / 9,0 / **1,5** → 17,3 / 16,6 / **1,5** | 29,1 / 20,4 / 11,0 → 22,1 / 26,5 / 12,4 |
| 8 Paldea | 23,0 / 21,3 / 16,3 → 27,6 / 24,6 / 16,3 | 40,8 / 28,8 / 25,2 → 36,2 / 31,2 / 28,5 |

Pontos fracos da 7.12b: **Alola Nv30** (46 % > 40) foi corrigido (24 %), pela Baga de Cura do campeão Kukui e do ás da Elite, sem custo em Kanto. **Galar Nv70 treino 40 continua ~1,5 %**
(1,45 → 1,52; com treino 60 vai a 12,4 %): o problema é de nível/força de Galar (Dragapult, Cinderace, Charizard do campeão Leon), não de regra de item; não é alcançável sem mexer em
`MENU_CUP_*`, o que não foi feito. Alola Nv70 (6,2 %) e Alola Nv50 (11,6 %) ficaram um pouco abaixo da 7.12b (7,4 / 16,0), pela mesma Baga de Cura; só Kanto tem faixa exigida.

### Outros alvos (não dependem da Liga; conferidos de novo)

- Ginásios de Kanto (`test/sim_status.cpp`, 10 equipes × 8 ginásios × 125 sementes, treino 30): **40,03 % (Nv30) e 40,49 % (Nv60)**, iguais à 7.12b (faixa 39–50).
- Rotas (`test/sim_trail.cpp`): `vit_geral` 75,4–81,8 %, igual (faixa 56–82). Economia: `economia_de_puntos_de_una_semana_en_rotas` passa; Rotas não incluem `battle_menu.h`.

## Provas

- `bash test/win_tests.sh`: ver o relatório final (728 ou mais, 0 falhas). Testes novos em `test/test_rivals.cpp`: `liga_los_45_equipos_con_firma_sin_repetir_y_datos_validos` (45 treinadores,
  135 Pokémon: assinatura entre os 4 golpes e aprendida, sem repetir golpe nem efeito, ≥ 1 golpe de dano, passiva/item/baga válidos, 3º = melhor para ficar atrás, plano com "atrás"),
  `liga_el_juego_usa_el_orden_y_los_datos_del_generador` (jogo = JSON, assinatura sobrevive a Nv100), `liga_no_toca_los_gimnasios_ni_el_formato`,
  `los_golpes_curados_solo_se_aplican_a_la_liga_y_a_la_especie`; `n == 4` golpes na Liga.
- `python test/test_tools.py`: o gerador roda duas vezes e dá os mesmos bytes (md5) em `gyms.h`, `gyms_plans.h`, `gyms_plans.json`, `lideres-planos.md`, `elite-campeoes.md`, e iguais ao versionado.
- Simulador: `sim/scripts/elite-7-13.txt`, capturas em `docs/battle/img/elite-7-13/` (Copa de Kanto em prática, Garchomp Nv100): Lorelei (Elite 1) e Blue (campeão).

## O que não foi provado

- Nada na placa (7.0) e nenhum firmware compilado (arduino-cli ausente): o tamanho em flash é estimado.
- O simulador mostra a ordem e o "Tras"/"Back" do 3º, mas a luta dura 3 turnos com um Garchomp Nv100: não exercita bagas, Faixa Focal nem passivas dos rivais; isso só é provado pelos testes e pelas simulações em C++.
- O gosto: se Cloyster atrás de Lorelei, Arcanine "Intimidar" de Blue, etc., fazem sentido é decisão do usuário (por isso `elite-campeoes.md`).
- A folga na Copa de Kanto é de ~1,6 ponto embaixo (Nv70 tr40 13,6 % contra 12) e ~2,4 em cima (Nv50 tr60 37,6 contra 40): qualquer mudança futura no motor pode movê-la.
