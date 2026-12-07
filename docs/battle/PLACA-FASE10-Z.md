# Placa — Fase 10.Z (migração de save, build integrado e gravação)

**Estado:** F10-Z.1 (auditoria de migrações) e F10-Z.2 (build integrado e suíte completa) concluídas no PC na branch `fase10-z-integracao`. **Nada foi gravado na placa** (F10-Z.3 e F10-Z.4 aguardam aceite físico da Fase 9 / CP0).

## Auditoria das 5 migrações de save (F10-Z.1)

| Área | Namespace / Chave NVS (ou SD) | Tamanho antigo → novo / Fallback | Onde ocorre no código | Testes unitários que cobrem |
| :--- | :--- | :--- | :--- | :--- |
| **Time das Rotas** | `tpidle` / `"rt"` | Ausente / ≠ 4 B → `4 B` (`int16_t[2] = {0, 0}`, modo automático: favoritos primeiro, depois maior nível) | [idle.ino](../../idle.ino#L163), [idle.ino](../../idle.ino#L182-L187), [TamaPoke.ino](../../TamaPoke.ino#L325), [routeteam.h](../../routeteam.h#L9-L42) | `test_routeteam.cpp`: `automatico_favoritos_y_luego_mas_nivel`, `elegido_manda_y_no_rellena`, `ficha_ausente_se_avisa_y_no_se_sustituye`, `sin_especie_repetida` |
| **Rotas (estado idle)** | `tpidle` / `"st"` | `24 B` (v1, `IDLE_V1_SIZE`, 22 B úteis + 2 B padding) → `36 B` (`IdleState` v2, `IDLE_VER = 2`; `trail[]` e `itemDone[]` zerados) | [idle_battle.h](../../idle_battle.h#L26-L48), [idle_battle.h](../../idle_battle.h#L115-L121), [idle.ino](../../idle.ino#L142-L148) | `test_idle.cpp`: `valid_reprova_versao_regiao_rota_e_rotacao_fora_de_faixa`, `trilha_de_kanto_comeca_1v1_depois_2v2_e_da_um_ovo_por_volta` (ver *Lacunas*) |
| **Rotas (progresso extra)** | `tpidle` / `"rp"` | Ausente (pré-10.B) → `51 B` zerados; piloto Kanto (`9 B`: 8 B trilha + 1 B itens) → `51 B` (`RouteProg`: `trail[45]` + `itemDone[6]`, copia 5 slots + máscara `& 0x1f`) | [routes_cat.h](../../routes_cat.h#L122-L131), [idle.ino](../../idle.ino#L149-L162) | `test_routes_cat.cpp`: `ids_unicos_estables_y_dos_faixas_de_tres`, `progreso_por_ruta_sin_tocar_la_trilha_legada`, `legada_identica_con_o_sin_id`, `otras_regiones_usan_su_slot_y_item_sin_tocar_kanto` (ver *Lacunas*) |
| **Energia** | `tpidle` / `"en"` | Ausente / inválido (pré-10.C) → `20 B` (`EnergyState`, `ENERGY_VER = 1`; Rotas `10/20` +2/h, Lazer `8/8` +2/h, `stamp = 0`, grava uma vez) | [energy.h](../../energy.h#L126-L198), [idle.ino](../../idle.ino#L18-L42), [idle.ino](../../idle.ino#L276) | `test_energy.cpp`: `blob_versionado_migracao_save_antigo_e_persistencia_nvs`, `backup_restauracao_com_e_sem_chave_en_preserva_pet_fazenda_e_progresso` |
| **Golpes (Pet NVS)** | `tamapoke` / `"mv0".."mv3"`, `"mvx"` → `"mw0".."mw3"`, `"mwx"` | `1 B` (`uint8_t`) → `2 B` (`uint16_t`) por chave; lê `"mw*"`/`"mwx"` e faz fallback para `"mv*"`/`"mvx"`, regravando sempre no formato 16 bits | [pet.cpp](../../pet.cpp#L1994-L1998), [pet.cpp](../../pet.cpp#L2099-L2103) | `test_moveid.cpp`: `migracion_nvs_save_antigo_uint8_para_uint16`, `roundtrip_16_bits_en_pet_nvs_ficha_y_athlete` |
| **Golpes (Ficha SD)** | SD fazenda (`PetRec`) | `84 B` (v9) / `88 B` (v10, `PET_REC_V10_SIZE`) → `100 B` (v11, `PET_REC_VER = 11`); promove `moves8[4]` → `moves[4]` e `eggMove8` → `eggMove` | [pet.h](../../pet.h#L259-L368) | `test_moveid.cpp`: `migracion_ficha_granja_v9_y_v10_e_ida_e_volta`; `test_moveset.cpp`, `test_movepick.cpp` |
| **Golpes (Criação)** | `tamapoke` / `"brd"` e `"ebr"` | `"brd"`: `108 B` (v1) / `124 B` (v2) → `140 B` (v3); `"ebr"`: `10 B` (v1) / `12 B` (v2) → `14 B` (v3) | [breed.h](../../breed.h#L53-L88), [pet.cpp](../../pet.cpp#L2171-L2185) | `test_moveid.cpp`: `migracion_breed_v2_para_v3_conserva_golpes`, `roundtrip_16_bits_en_breed_y_log_replay` |
| **Tela / repouso** | `tamapoke` / `"rest"` | Ausente ou `>= 4` → `1 B` (`uint8_t`, padrão `REST_DEFAULT = 2` = `10 min` / `600000 ms`, via `restOptSanitize`) | [power.h](../../power.h#L18-L67), [TamaPoke.ino](../../TamaPoke.ino#L138), [TamaPoke.ino](../../TamaPoke.ino#L442) | `test_rest.cpp`: `chave_nvs_ausente_usa_padrao_10_min`, `quatro_limites_exatos_acordado_no_limite_e_repouso_1ms_depois` |

### Lacunas encontradas na cobertura de testes
1. **Rotas (`tpidle`/`"st"` v1 → v2 e `"rp"` 9 B → 51 B):** `idleMigrateV1()` em [idle_battle.h](../../idle_battle.h#L115-L121) e o ramo `routeBytes == 9` em [idle.ino](../../idle.ino#L153-L162) estão implementados no código, mas não possuem teste unitário dedicado em `test_idle.cpp` ou `test_routes_cat.cpp` alimentando um blob real de `24 B` ou `9 B` na NVS mock.
2. **Time das Rotas (`tpidle`/`"rt"`):** `test_routeteam.cpp` cobre a lógica pura (`rtIsManual`, `rtResolve`), sem testar diretamente `idleLoad()`/`routeTeamSave()` com chave `"rt"` ausente ou corrompida (a leitura/gravação de `"rt"` em NVS aparece apenas como dado de backup em `test_energy.cpp`).

## PC

- Build ESP32-S3 integrado (`arduino-cli compile --warnings=all`, branch `fase10-z-integracao`, reunindo F10-A a F10-H): **2.339.243 B de flash (74% / alerta 80%, máx. 3.145.728 B)** e **91.988 B de RAM estática (28%, sobram 235.692 B / máx. 327.680 B)**. Zero avisos nos arquivos tocados (aviso de `farm_ui_breed.ino:246` zerado). Binário gerado em `build/TamaPoke.ino.bin`.
- Suíte C++ completa no PC (`test/win_tests.sh`, `test/build/win_run.log`): **957 testes, 1.496.128 asserções, 954 aprovados, 0 falhas** (1 pulado, 1 falha conhecida e 1 marca de demonstração do framework).
- Validações auxiliares no PC: `tools/test_i18n_formats.py` OK (833 IDs, 15 medalhas em 2 idiomas); `tools/arte_fase10.py --validar` OK (44 PNGs válidos).

## Bancada (antes e depois da gravação)

- [x] Executar `BACKUP` antes de qualquer alteração ou gravação na placa e confirmar o arquivo salvo (`copia: 124 entradas guardada`, `copia ok`).
- [x] Enviar os 3 fundos para a SD:
  `python tools/send_sd.py --port COM7 tools/sdcard/mons/fight8.bin tools/sdcard/mons/fight9.bin tools/sdcard/mons/fight10.bin` (todos `OK`/`DONE`, ~200 KB/s).
- [x] Gravar o firmware integrado **apenas em `ota_2` (`0x610000`)** — **nunca usar `arduino-cli upload`** (`2.339.488 B` gravados em 7,5 s, `Hash of data verified`).
- [x] Conferir a placa após o boot com o comando `HEALTH`: `up=21s heap=209836 min=204636 sd=1 mon=1 stk=4904 net=14924 psram=6382976 psmin=6382976 nvs=357/630` (`DONE`).
- [ ] Iniciar e acompanhar o aceite de **3 dias** corridos sem travar nem perder save (F10-Z.4 / CP9).
