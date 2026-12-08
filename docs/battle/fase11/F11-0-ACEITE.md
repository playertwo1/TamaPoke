# F11-0 — Aceite da Fase 10 (3 dias na placa)

**Estado:** Em andamento (firmware `5c687f3` gravado em 08/12/2026). **Checkpoint:** CP0. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** a Fase 10 (`5c687f3`) completa 3 dias de uso real na placa sem travar nem perder save, PR #10 fechada e branch base pronta para receber a Onda 11A (D10).

**Pré-requisito:** nenhum (gravação da Fase 10 já concluída em `ota_2`).

## Subfases
- [ ] **F11-0.1** Validar por 3 dias na placa (`5c687f3`): repouso (`10 min`/`1 h`), rotação nos 4 lados, botões laterais (`GPIO18`/`GPIO0`), 920 golpes em PT-BR, 18 líderes via SD e consumo de bateria (`F10-Z.4`).
- [ ] **F11-0.2** Confirmar funcionamento dos botões laterais no uso diário e fechar a PR #10 no GitHub.
- [ ] **F11-0.3** Revisar as edições locais pendentes em `screens.ino` e mesclar `fase10-i-golpes` em `mods` (somente quando o dono autorizar).

## Aceite (CP0)
- 3 dias seguidos na placa sem travamento, corrupção de save ou regressão nos recursos da Fase 10, confirmados pelo dono.
- Não trava o desenvolvimento de `F11-A` a `F11-C` em branches no PC, mas nenhuma gravação da Fase 11 vai para a placa antes de CP0 (D10).
