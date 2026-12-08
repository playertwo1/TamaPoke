# F11-D — Zona Safari jogável (Onda 11B)

**Estado:** Não iniciada. **Checkpoint:** CP5. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** a Zona Safari deixa de ser 1 rolagem única (`safariRoll`) e vira uma mini-expedição interativa com orçamento de passos, Safari Balls e botão "Sair mantendo o ganho", preservando custo 3 de energia de Lazer e `SAFARI_CAP = 2` em 7 dias (D2, D11).

**Pré-requisito:** nenhum para protótipo/código no PC em branch; gravação na placa só em `F11-ZB` após `CP4`.

## Subfases
- [ ] **F11-D.1** Implementar lógica pura em `safari_run.h`: passos iniciais, Safari Balls, encontros da região, ações (jogar bola, isca/aproximar, fugir, sair mantendo parte do ganho) e motivos de saída + testes PC (D11).
- [ ] **F11-D.2** Construir a tela interativa do Safari em `fun.ino` / `lazer_ui.ino` (só PT-BR CP437), preservando custo `ENERGY_LAZER_SAFARI_COST = 3` (`energy.h:30`) e teto `SAFARI_CAP = 2` em 7 dias (`lazer.h:116`).
- [ ] **F11-D.3** Tratar casos de borda (fazenda cheia de 30, falta de energia de Lazer, saída antecipada mantendo ganho, reinício no meio da expedição), gerar capturas SDL e registrar `PLACA-FASE11-D.md`.

## Aceite (CP5)
- Testes PC cobrem fim por passos zerados, bolas zeradas, captura no teto semanal, fazenda cheia de 30 e saída antecipada segura.
- Capturas SDL legíveis em 480×480; build ESP32-S3 < 80% flash, 0 avisos nos arquivos tocados.
