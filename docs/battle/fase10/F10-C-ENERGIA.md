# F10-C — Energia independente para Rotas e Lazer (#12)

**Estado:** Condicional a CP2. **Checkpoint:** CP3. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** duas reservas (Rotas teto 20, 10 iniciais; Lazer teto 8) com recarga de +2 por hora, custo 2 por luta, sem lutas offline (D3, D4).

**Pré-requisito:** CP2 aprovado.

## Subfases
- [ ] **F10-C.1** Lógica pura das reservas: saldo + marca de recarga por bloco de uma hora, teto rígido, relógio inválido/retrocesso; armazenamento versionado.
- [ ] **F10-C.2** Rotas: débito de 2 por luta iniciada (manual e automática, vitória ou derrota), inclusive chefe de trilha; remover a recuperação offline de lutas, manter a recarga offline da reserva.
- [ ] **F10-C.3** Lazer: Quiz 1, Culinária 2, Treino/Dojo 2, Safari 3; validar saldo antes e debitar uma vez (sem cobrança dupla nem prêmio duplicado).
- [ ] **F10-C.4** Telas: saldo, custo e tempo até a próxima recarga; mensagem de quanto falta e quando; EN e PT; capturas.
- [ ] **F10-C.5** Re-simular a economia com 24 lutas/dia (44–99 pts/dia); ajustar o prêmio por luta, não o ritmo (D4).
- [ ] **F10-C.6** Testes de 59:59 vs 60:00, teto, 48 h e 7 dias offline (20/20 e zero lutas retroativas), reinício, backup e save antigo; `PLACA-FASE10-C.md`.

## Aceite (CP3)
- Com 10 iniciais cabem 5 lutas; com a reserva cheia, 10; a 11ª bloqueia sem gasto.
- Economia dentro de 44–99 pts/dia; nenhuma luta retroativa.
