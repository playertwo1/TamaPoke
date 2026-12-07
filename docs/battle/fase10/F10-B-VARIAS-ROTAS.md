# F10-B — Várias rotas por faixa de nível (#11)

**Estado:** B.1–B.6 implementadas no PC. Validação física na F10-Z. **Checkpoint:** CP2. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** Região → faixas de nível → várias rotas selecionáveis na mesma faixa, com piloto em Kanto (2 faixas × 3 rotas) e depois as outras 8 regiões em fatias (D5).

**Pré-requisito:** CP1 aprovado (o seletor de time do #9).

## Subfases
- [x] **F10-B.1** Catálogo de rotas com IDs estáveis independente do renderer, tabelas de encontro e pesos; proibir progresso por índice de lista. — `routes_cat.h` (IDs 0–8 legada, 16+ novas; progresso por ID), `test_routes_cat.cpp`.
- [x] **F10-B.2** Migração: o progresso da trilha atual vira a rota de origem sem zerar avanço; teste com save antigo. — progresso legado intacto (`trail[0]`), novas em `rp`; teste `progreso_por_ruta_sin_tocar_la_trilha_legada`.
- [x] **F10-B.3** Piloto Kanto: 2 faixas × 3 rotas realmente distintas (encontros, terreno, recompensa); cartão com nome, faixa, terreno, tipos e recompensa; navegação com rolagem; capturas EN e PT. — 2 faixas × 3 rotas, terreno/ordem/recompensa/dificuldade distintos; capturas EN e PT em `img/rotas-varias-10b/`.
- [x] **F10-B.4** Seed e resultados com identidade da rota; a rota automática e os chefes de trilha continuam como hoje. — `routeId` na semente e no layout; AUTO e líder como hoje; sem ovo/recruta duplicado.
- [x] **F10-B.5** Medir flash/RAM e equilíbrio das Rotas (faixa 56–82%); `PLACA-FASE10-B.md`. — `PLACA-FASE10-B.md`, `test/sim_routes.sh`: todas as rotas em 56–82%.
- [x] **F10-B.6** Catálogo gerado com 54 rotas nas 9 regiões. Na simulação da implementação, as 40 rotas novas fora de Kanto ficaram entre 57,4% e 81,9% nos níveis 25 e 40. A suíte C++ no Windows registrou 956 casos e zero falhas inesperadas antes da F10-G.3.

O progresso das rotas extras fica na chave `rp` do namespace `tpidle`. O formato atual tem 45 bytes de trilha (`uint8_t`, nó no nibble baixo e volta no alto) e 6 bytes com um bit de item por rota. A leitura do formato de 9 bytes preserva o progresso e os bits de item dos cinco slots do piloto de Kanto. A leitura na NVS física continua pendente.

## Aceite (CP2)
- Três opções acessíveis por faixa; cada rota guarda o progresso após reiniciar; save antigo sem perder avanço.
- Rotas dentro de 56–82%; flash abaixo de 80%.
