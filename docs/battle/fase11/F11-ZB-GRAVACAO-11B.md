# F11-ZB — Gravação e aceite final da Onda 11B na placa

**Estado:** Condicional a CP4–CP8. **Checkpoint:** CP9. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** Fase 11 completa (Onda 11A + Onda 11B) integrada, gravada em `ota_2` (`0x610000`) abaixo de 80% de flash e aceita após 3 dias de uso real na placa sem travar nem perder save (D3, D10).

**Pré-requisito:** CP4 (Onda 11A validada na placa) e CP5–CP8 aprovados no PC.

## Subfases
- [ ] **F11-ZB.1** Integrar `F11-D` a `F11-G` sobre a base validada da 11A; rodar suíte completa PC (`test/win_tests.sh`), testes de migração de todos os saves, simulações de equilíbrio e build ESP32-S3 (`arduino-cli compile --warnings=all`, < 80% flash, 0 avisos novos).
- [ ] **F11-ZB.2** Executar `BACKUP` na serial (`COM7`), atualizar eventuais arquivos novos no SD e gravar `build/TamaPoke.ino.bin` em `ota_2` (`0x610000` via `esptool`, nunca `arduino-cli upload`) com autorização do dono; conferir `HEALTH` e registrar `PLACA-FASE11-ZB.md`.
- [ ] **F11-ZB.3** Aceite final de 3 dias na placa (Safari jogável, Tutor por marcos, chefes com IA/falas/3 de 6, fazenda e modo noturno, junto com 11A) e atualizar `ROADMAP-FASE11.md` e `ROADMAP.md`.

## Aceite (CP9)
- 3 dias seguidos na placa sem travamento nem perda de save, confirmados pelo dono.
- Flash < 80%, `HEALTH` saudável, todas as migrações de save provadas no PC e na placa.
