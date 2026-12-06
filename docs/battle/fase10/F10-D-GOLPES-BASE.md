# F10-D — Golpes: base e escolher golpe (#6)

**Estado:** Implementada no PC (aguarda F10-Z para gravar). **Checkpoint:** CP4. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** o slot de golpe abre Escolher golpe (aprendidos e preview dos bloqueados com nível/método) e o pipeline de dados/migração aguenta até 500 golpes.

**Pré-requisito:** CP3 aprovado.

## Subfases
- [x] **F10-D.1** Inventariar limites: ID/sentinela de golpe, buffer de 40 aprendidos, `gyms_plans.h`, serialização dos 4 slots; decidir ampliação com teste de formato/migração. — índice 16 bits, saves 8→16 com migração, `test_moveid.cpp`.
- [x] **F10-D.2** Pipeline de dados: reusar `tools/curate_moves.py`, `gen_moves.py`, `battle_moveset.h`; acréscimos estáveis de índice; sem duplicatas. — `gen_moves.py` regenera com `BMoveId`; novos golpes entram na F10-E.
- [x] **F10-D.3** Tela Escolher golpe: nome PT/EN, tipo, categoria, poder, precisão, PP, prioridade e efeito relevante; capturas. — `battle_pick.h` + `move_pick_ui.ino`, capturas em `img/escolher-golpe-10d/`.
- [x] **F10-D.4** Escolhas que mudam o replay (preciso vs forte); testes determinísticos com mesma seed e um slot trocado. — `test_movepick.cpp`: 3 cenários que mudam o replay.
- [x] **F10-D.5** Medir flash/RAM; migração e save/reload de pet e fazenda; `PLACA-FASE10-D.md`. — `PLACA-FASE10-D.md`: 71% flash, 28% RAM, 924 testes.

## Aceite (CP4)
- Save antigo e planos dos líderes inalterados (golpes nos índices antigos iguais).
- Flash abaixo de 80%; testes da Fase 9 intactos.
