# Etapa: Fase 11 — Pós-jogo ativo e efeitos de ataque estilo FireRed

**Estado:** F11-0 em andamento na placa (aceite de 3 dias da Fase 10 `5c687f3`); F11-A concluída no PC (CP1 aprovado em 08/12); F11-B implementada no PC, aguardando aprovação (CP2); F11-C concluída no PC (CP3 aprovado em 10/12). Atualizado em 10/12/2026.

**Objetivo:** adicionar atividades novas após Rotas e Ginásios (da lista de `docs/ideias/POKEEMERALD-EXPANSION.md`) e ~55 efeitos visuais de ataque estilo Pokémon FireRed via SD, entregues em duas ondas (**11A** e **11B**), preservando saves existentes, flash abaixo de 80%, FPS fluido no replay e economia entre 44 e 99 pts/dia.

**Decisões:** [questionário da Fase 11](../questionario/2026-12-08-fase11.md) (D1 a D11). **Princípio:** código e sprites da 11A em branch no PC desde já; gravação na placa só após o aceite de 3 dias da Fase 10, e 11B só após validação da 11A na placa (D3, D10).

Este arquivo é só um índice. Para trabalhar numa fase, leia apenas o documento dela.

| Fase | Resultado | Checkpoint | Estado | Documento |
|---|---|---|---|---|
| F11-0 | Fase 10 aceita na placa (3 dias), PR #10 fechada | CP0 | Em andamento | [F11-0 — Aceite da Fase 10](fase11/F11-0-ACEITE.md) |
| F11-A | ~55 sprites de ataque estilo FireRed no SD ligados ao replay (11A) | CP1 | Concluída 08/12 | [F11-A — Efeitos FireRed](fase11/F11-A-EFEITOS-FIRERED.md) |
| F11-B | Revanche por passos contra treinadores e líderes (11A) | CP2 | Implementada no PC; aguarda aprovação | [F11-B — Revanche por passos](fase11/F11-B-REVANCHE-PASSOS.md) |
| F11-C | Surto raro com aviso + clima e encontros por horário (11A) | CP3 | Concluída 10/12 | [F11-C — Surto e horários](fase11/F11-C-SURTO-HORARIOS.md) |
| F11-ZA | Onda 11A gravada em `ota_2` e validada na placa | CP4 | Condicional a CP0–CP3 | [F11-ZA — Gravação 11A](fase11/F11-ZA-GRAVACAO-11A.md) |
| F11-D | Zona Safari jogável com passos, bolas e saída segura (11B) | CP5 | Não iniciada | [F11-D — Safari jogável](fase11/F11-D-SAFARI-JOGAVEL.md) |
| F11-E | Loja por marcos + Tutor de Golpes sem item TM (11B) | CP6 | Não iniciada | [F11-E — Loja e Tutor](fase11/F11-E-LOJA-TUTOR.md) |
| F11-F | Chefes mais vivos: IA por bits, falas e Escolher 3 de 6 (11B) | CP7 | Não iniciada | [F11-F — Chefes mais vivos](fase11/F11-F-CHEFES-VIVOS.md) |
| F11-G | Vida na fazenda (temperamento/seguidor) + tint noturno (11B) | CP8 | Não iniciada | [F11-G — Fazenda e noite](fase11/F11-G-FAZENDA-NOITE.md) |
| F11-ZB | Fase 11 completa gravada em `ota_2` e aceita (3 dias) | CP9 | Condicional a CP4–CP8 | [F11-ZB — Gravação 11B](fase11/F11-ZB-GRAVACAO-11B.md) |

## Regras da etapa
- Uma branch por fase; gravação na placa apenas em `F11-ZA` (após `CP0–CP3`) e `F11-ZB` (após `CP4–CP8`), sempre com `BACKUP` prévio e `esptool` em `ota_2` (`0x610000`, nunca `arduino-cli upload`).
- Toda lógica nova vive em `.h` puro com testes no PC (`test/win_tests.sh`), textos apenas em PT-BR (CP437) e toda mudança de save com migração provada contra save antigo.
- Arte nova (sprites de ataque FireRed) é gerada pelo Codex e gravada no SD (0 B de arte na flash); se a flash encostar em 79%, liberar os ~74 KB duplicados de Kanto em `fase10_art.h` (D11).
- Re-medir equilíbrio (`econ_week` 44–99 pts/dia; taxas de vitória de ginásios/Copa nas faixas calibradas) em toda fase que toque recompensas, golpes ou IA.
