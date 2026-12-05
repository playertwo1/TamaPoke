# F10-B — Várias rotas por faixa de nível (#11)

**Estado:** Condicional a CP1. **Checkpoint:** CP2. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** Região → faixas de nível → várias rotas selecionáveis na mesma faixa, com piloto em Kanto (2 faixas × 3 rotas) e depois as outras 8 regiões em fatias (D5).

**Pré-requisito:** CP1 aprovado (o seletor de time do #9).

## Subfases
- [ ] **F10-B.1** Catálogo de rotas com IDs estáveis independente do renderer, tabelas de encontro e pesos; proibir progresso por índice de lista.
- [ ] **F10-B.2** Migração: o progresso da trilha atual vira a rota de origem sem zerar avanço; teste com save antigo.
- [ ] **F10-B.3** Piloto Kanto: 2 faixas × 3 rotas realmente distintas (encontros, terreno, recompensa); cartão com nome, faixa, terreno, tipos e recompensa; navegação com rolagem; capturas EN e PT.
- [ ] **F10-B.4** Seed e resultados com identidade da rota; a rota automática e os chefes de trilha continuam como hoje.
- [ ] **F10-B.5** Medir flash/RAM e equilíbrio das Rotas (faixa 56–82%); `PLACA-FASE10-B.md`.
- [ ] **F10-B.6** Outras 8 regiões, uma fatia por região, com dados gerados e medição por região.

## Aceite (CP2)
- Três opções acessíveis por faixa; cada rota guarda o progresso após reiniciar; save antigo sem perder avanço.
- Rotas dentro de 56–82%; flash abaixo de 80%.
