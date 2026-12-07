# F10-I — Todos os golpes (~900), só em português (futura)

**Estado:** Em andamento na branch `fase10-i-golpes` (F10-I.1 concluída; F10-I.2 em design de fatias de efeitos novos; F10-I.3 tradução dos 608 golpes em andamento). **Checkpoint:** CP10. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** o catálogo inteiro do PokeAPI (~900 golpes) disponível no Escolher golpe, com nomes **só em português do Brasil** (o inglês dos golpes sai da placa: não será usado).

**Pré-requisito:** todas as etapas em aberto fechadas (F10-E a F10-H) e F10-Z aceita. Como o jogo já estará gravado, esta etapa tem a própria gravação e aceite.

## Subfases
- [x] **F10-I.1** Tirar o inglês dos golpes: remover `BMOVE_NAME_EN` de `battle_moves.h` e deixar `BMOVE_NAME_PT`; ajustar `battle_moveset.h`, `.ino`, `tools/gen_moves.py`, `tools/gym_plans.py` e testes (`test/battle_moves_en.h` só no PC). Economia estimada: -4.611 B (-4,5 KB).
- [ ] **F10-I.2** Decidir o que fazer com os golpes cujo efeito o motor não executa (Flail, Counter, dois turnos…): entram só com os efeitos já implementados (F10-E); os demais entram como dano puro marcado, ou ficam de fora. Decisão do dono.
- [ ] **F10-I.3** Nomes em português dos ~630 golpes que faltam (`tools/moves_pt.json`), revisão do dono.
- [ ] **F10-I.4** Gerar o catálogo completo no fim de `BMOVES` (índices estáveis), com a lista de quem aprende por nível; o automático (rivais, líderes, Copa, Rotas) continua só nos 162 antigos.
- [ ] **F10-I.5** Medir flash (estimativa: +100 KB, ~75%, alerta em 80%) e RAM; testes de migração e de equilíbrio; `PLACA-FASE10-I.md`.

## Aceite (CP10)
- Flash abaixo de 80%; nenhum índice antigo mudou; save antigo intacto.
- Nenhum nome de golpe em inglês na placa; equilíbrio das faixas da Fase 8 inalterado.
