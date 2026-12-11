# F11-C — Surto raro com aviso + clima e encontros por horário (Onda 11A)

**Estado:** Concluída no PC; CP3 aprovado pelo dono em 10/12/2026. Evidências: [PLACA-FASE11-C](../PLACA-FASE11-C.md). **Checkpoint:** CP3. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** cada região tem clima diário e encontros variando em 4 faixas do dia (Manhã 6–11h, Dia 12–17h, Tarde 18–20h, Noite 21–5h; fallback Dia sem relógio), e surtos raros são avisados com 1–2 dias de antecedência, trazendo espécie rara em destaque, chance extra de shiny/genes bons e 1 vaga bônus de recruta por surto fora do teto semanal de 3 (D8).

**Pré-requisito:** nenhum para código no PC (D10); gravação na placa só em `F11-ZA` após `CP0`.

## Subfases
- [x] **F11-C.1** Implementar lógica pura em `daypart.h` e `outbreak.h`: faixas de horário com fallback Dia sem RTC, clima diário determinístico por região/dia e agenda de Surto raro (aviso 1–2 dias antes, duração 1–2 dias, bônus de encontro/shiny/genes e controle de 1 vaga bônus por surto) + testes PC (D8).
- [x] **F11-C.2** Integrar pools por faixa do dia e substituição de encontro selvagem do Surto no motor de Rotas (`idle_battle.h` / `routes.ino`), respeitando sempre o limite de 30 da fazenda ao recrutar a vaga bônus.
- [x] **F11-C.3** Persistir estado/consumo da vaga bônus na NVS (coberto por `backup.cpp`, com migração de save antigo) e exibir aviso de surto iminente/ativo + faixa do dia na interface (só PT-BR CP437).
- [x] **F11-C.4** Rodar testes de migração, checagem de equilíbrio e capturas SDL (aviso prévio e surto ativo); registrar `PLACA-FASE11-C.md`.

## Aceite (CP3)
- Testes PC provam determinismo por data/RTC, fallback Dia sem relógio, limite exato de 1 vaga bônus por surto (fora dos 3/semana de `team.h`, mas respeitando teto de 30 da fazenda) e migração limpa.
- Não quebra lutas de Rotas normais quando não há surto ativo; economia e taxa de vitória nas Rotas mantidas nas faixas da Fase 8/10.
- Build ESP32-S3 < 80% flash, 0 avisos nos arquivos tocados.
