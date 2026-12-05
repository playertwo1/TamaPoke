# F10-D — Golpes: base e escolher golpe (#6)

**Estado:** Condicional a CP3. **Checkpoint:** CP4. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** o slot de golpe abre Escolher golpe (aprendidos e preview dos bloqueados com nível/método) e o pipeline de dados/migração aguenta até 500 golpes.

**Pré-requisito:** CP3 aprovado.

## Subfases
- [ ] **F10-D.1** Inventariar limites: ID/sentinela de golpe, buffer de 40 aprendidos, `gyms_plans.h`, serialização dos 4 slots; decidir ampliação com teste de formato/migração.
- [ ] **F10-D.2** Pipeline de dados: reusar `tools/curate_moves.py`, `gen_moves.py`, `battle_moveset.h`; acréscimos estáveis de índice; sem duplicatas.
- [ ] **F10-D.3** Tela Escolher golpe: nome PT/EN, tipo, categoria, poder, precisão, PP, prioridade e efeito relevante; capturas.
- [ ] **F10-D.4** Escolhas que mudam o replay (preciso vs forte); testes determinísticos com mesma seed e um slot trocado.
- [ ] **F10-D.5** Medir flash/RAM; migração e save/reload de pet e fazenda; `PLACA-FASE10-D.md`.

## Aceite (CP4)
- Save antigo e planos dos líderes inalterados (golpes nos índices antigos iguais).
- Flash abaixo de 80%; testes da Fase 9 intactos.
