# Checkpoint F10-J — Somente PT-BR + 18 líderes via SD

- **Data:** 2026-12-08
- **Branch:** `fase10-i-golpes`
- **Escopo concluído:**
  - **F10-J.1–J.3:** removidos `STRINGS[LANG_EN]`, `MED_NAME`/`MED_LBL`/`MED_DSC` EN, `gLang`, `Lang`, `LANG_EN`/`LANG_PT`/`LANG_COUNT`, `LANG_CODES`, `oIngles()`, `loadLang()`, `setLang()` (e migração `lang2`/`lang3` da NVS); `langDayFirst()` fixado em `true`.
  - **18 líderes via SD:** criado `tools/export_gym_sd.py` gerando `tools/sdcard/mons/gym00.bin..gym17.bin` (4.580 B cada, magic `GYM1`, 4 poses 48×46 + emblema 16×16 em 4bpp + paleta RGB565); loader sob demanda em `gyms_sprites.ino` / `gyms.ino` / `gyms_battle.ino` com cache de 1 tipo e fallback para Kanto em flash / emblema procedural.
  - **Limpeza:** removidos avisos de `f10RockPilot()`, `f10Leader()` (`gyms_sprites.ino`) e `col` (`routes.ino:107`).
- **Build ESP32-S3 (`arduino-cli compile --warnings=all`):**
  - **Antes:** `2.484.999 B` flash (78%) | `92.188 B` RAM (28%)
  - **Depois:** `2.470.587 B` flash (78%, **−14.412 B líquidos** mesmo incluindo o loader SD) | `96.756 B` RAM (29%, +4,5 KB do cache de 1 líder)
  - **Avisos nos arquivos alterados:** 0
- **Testes PC (`test/win_tests.sh`):** código 0 (0 falhas inesperadas).
- **Pendente na placa (quando o usuário solicitar):** enviar `tools/sdcard/mons/gym00.bin..gym17.bin` para o SD via `tools/send_sd.py --port COM7` e gravar `build/TamaPoke.ino.bin` em `ota_2` (`0x610000`).
