# F10-C — Energia independente para Rotas e Lazer (#12)

**Estado:** Implementada no PC (aguarda F10-Z para gravar). **Checkpoint:** CP3. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** duas reservas (Rotas teto 20, 10 iniciais; Lazer teto 8) com recarga de +2 por hora, custo 2 por luta, sem lutas offline (D3, D4).

**Pré-requisito:** CP2 aprovado.

## Subfases
- [x] **F10-C.1** Lógica pura das reservas: saldo + marca de recarga por bloco de uma hora, teto rígido, relógio inválido/retrocesso; armazenamento versionado. — `energy.h` + `test_energy.cpp`.
- [x] **F10-C.2** Rotas: débito de 2 por luta iniciada (manual e automática, vitória ou derrota), inclusive chefe de trilha; remover a recuperação offline de lutas, manter a recarga offline da reserva. — `idle_battle.h`/`idle.ino`/`routes.ino`: 2 por luta da reserva de Rotas, sem lutas offline.
- [x] **F10-C.3** Lazer: Quiz 1, Culinária 2, Treino/Dojo 2, Safari 3; validar saldo antes e debitar uma vez (sem cobrança dupla nem prêmio duplicado). — `fun.h` (`funEnergyCost`, `LazerSession`), `lazer_ui.ino`.
- [x] **F10-C.4** Telas: saldo, custo e tempo até a próxima recarga; mensagem de quanto falta e quando; EN e PT; capturas. — capturas em `img/energia-10c/`.
- [x] **F10-C.5** Re-simular a economia com 24 lutas/dia (44–99 pts/dia); ajustar o prêmio por luta, não o ritmo (D4). — `PLACA-FASE10-C.md`: prêmio mantido (`DIV` 9, decisão do dono); intenso 126 pts/dia, acima da meta 99.
- [x] **F10-C.6** Testes de 59:59 vs 60:00, teto, 48 h e 7 dias offline (20/20 e zero lutas retroativas), reinício, backup e save antigo; `PLACA-FASE10-C.md`. — 21 testes em `test_energy.cpp` (inclui 59:59/60:00, 48 h, 7 dias, boot >30 dias); suite 909/909.

## Aceite (CP3)
- Com 10 iniciais cabem 5 lutas; com a reserva cheia, 10; a 11ª bloqueia sem gasto.
- Economia dentro de 44–99 pts/dia; nenhuma luta retroativa.
