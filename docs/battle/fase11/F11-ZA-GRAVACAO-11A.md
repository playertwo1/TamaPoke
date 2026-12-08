# F11-ZA — Gravação e validação da Onda 11A na placa

**Estado:** Condicional a CP0–CP3. **Checkpoint:** CP4. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** Onda 11A (`F11-A` + `F11-B` + `F11-C`) integrada, gravada em `ota_2` (`0x610000`) com os sprites FireRed no SD, FPS e memória medidos na placa e estabilidade validada pelo dono antes da gravação da Onda 11B (D3, D10).

**Pré-requisito:** CP0 (aceite de 3 dias da Fase 10), CP1, CP2 e CP3 aprovados.

## Subfases
- [ ] **F11-ZA.1** Integrar `F11-A`, `F11-B` e `F11-C` numa branch de integração; rodar suíte completa PC (`test/win_tests.sh`), auditoria de migrações de save e compilação ESP32-S3 (`arduino-cli compile --warnings=all`, < 80% flash, 0 avisos novos).
- [ ] **F11-ZA.2** Executar `BACKUP` na serial (`COM7`), enviar os arquivos de sprites FireRed (`/mons/vfx*.bin`) para o SD e gravar `build/TamaPoke.ino.bin` em `ota_2` (`0x610000` via `esptool`, nunca `arduino-cli upload`) com autorização do dono.
- [ ] **F11-ZA.3** Conferir `HEALTH` após boot e medir FPS/heap real durante replay com sprites FireRed + 6 Pokémon PMD + líder SD (`gyms_battle.ino:467`); registrar em `PLACA-FASE11-ZA.md`.
- [ ] **F11-ZA.4** Decidir com o dono a duração da validação da Onda 11A na placa e confirmar estabilidade antes de avançar para gravação da 11B.

## Aceite (CP4)
- `BACKUP` ok antes da gravação; `HEALTH` saudável após boot; replay com sprites FireRed sem queda severa de FPS nem estouro de heap/PSRAM.
- Revanche por passos (500 passos), aviso de surto e saves migrados confirmados na placa pelo dono.
