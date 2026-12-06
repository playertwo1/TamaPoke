# F10-B — Várias rotas por faixa de nível (#11)

**Estado:** Piloto Kanto implementado no PC (F10-B.1–B.5); B.6 (outras regiões) pendente. Aguarda F10-Z para gravar. **Checkpoint:** CP2. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** Região → faixas de nível → várias rotas selecionáveis na mesma faixa, com piloto em Kanto (2 faixas × 3 rotas) e depois as outras 8 regiões em fatias (D5).

**Pré-requisito:** CP1 aprovado (o seletor de time do #9).

## Subfases
- [x] **F10-B.1** Catálogo de rotas com IDs estáveis independente do renderer, tabelas de encontro e pesos; proibir progresso por índice de lista. — `routes_cat.h` (IDs 0–8 legada, 16+ novas; progresso por ID), `test_routes_cat.cpp`.
- [x] **F10-B.2** Migração: o progresso da trilha atual vira a rota de origem sem zerar avanço; teste com save antigo. — progresso legado intacto (`trail[0]`), novas em `rp`; teste `progreso_por_ruta_sin_tocar_la_trilha_legada`.
- [x] **F10-B.3** Piloto Kanto: 2 faixas × 3 rotas realmente distintas (encontros, terreno, recompensa); cartão com nome, faixa, terreno, tipos e recompensa; navegação com rolagem; capturas EN e PT. — 2 faixas × 3 rotas, terreno/ordem/recompensa/dificuldade distintos; capturas EN e PT em `img/rotas-varias-10b/`.
- [x] **F10-B.4** Seed e resultados com identidade da rota; a rota automática e os chefes de trilha continuam como hoje. — `routeId` na semente e no layout; AUTO e líder como hoje; sem ovo/recruta duplicado.
- [x] **F10-B.5** Medir flash/RAM e equilíbrio das Rotas (faixa 56–82%); `PLACA-FASE10-B.md`. — `PLACA-FASE10-B.md`, `test/sim_routes.sh`: todas as rotas em 56–82%.
- [ ] **F10-B.6** Outras 8 regiões, uma fatia por região, com dados gerados e medição por região.

## Aceite (CP2)
- Três opções acessíveis por faixa; cada rota guarda o progresso após reiniciar; save antigo sem perder avanço.
- Rotas dentro de 56–82%; flash abaixo de 80%.
