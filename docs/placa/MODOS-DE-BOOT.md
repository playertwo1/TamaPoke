# Modos de boot da placa (trabalho, programação, Pokémon)

A placa tem 16 MB de flash e liga um de 3 apps, escolhido pela `otadata`:

| Slot | Endereço | Tamanho | App |
|---|---|---|---|
| `ota_0` | 0x010000 | 3 MB | `bento_trabalho` |
| `ota_1` | 0x310000 | 3 MB | `bento_programacao` |
| `ota_2` | 0x610000 | 3 MB | TamaPoke (modo Pokémon) |
| `ffat` | 0x910000 | 6,9 MB | dados do app de trabalho (era 9,9 MB em 0x610000) |

A tabela está em `tools/partitions_3modos.csv`. Foi gravada em 2026-12-02; `ota_0` e `ota_1` não mudaram de lugar.

## Trocar de modo (por USB)

```powershell
python tools/boot_mode.py status
python tools/boot_mode.py pokemon        # ou trabalho | programacao
```

Escreve só a `otadata` (um setor de 4 KB) e a placa reinicia no modo pedido. Não depende de nenhum app.

## Gravar o TamaPoke no slot Pokémon

O `arduino-cli upload` grava sempre em 0x10000 (`ota_0`), que é o app de trabalho. Para o Pokémon, compile e grave só o app em `ota_2`:

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
python -m esptool --port COM7 write-flash 0x610000 build/TamaPoke.ino.bin
```

Nunca use `upload` nem o `.merged.bin` com esta placa: eles regravam 0x0 a 0xFFFFFF e apagam os outros dois modos e a tabela.

## Verificado em 2026-12-02

- Os 3 modos ligam e alternam na placa com dados preservados (`ota_0` `Trabalho`: `2.352.704` B, `tasks_tot=24`, `mem_cnt=12`; `ota_1` `Programação`: `2.346.656` B; `ota_2` `TamaPoke`: `2.192.016` B, `nvs=319/630`, SD `58983 MB`, `/mons/p007.bin` carregado).
- Troca na interface da placa:
  - No Bento (`Trabalho` / `Programação` -> `Configurações`): botões individuais para os outros 2 modos (`troca_consultar_alvo` / `troca_executar_alvo`, validando imagem com `esp_image_verify` e travas de segurança).
  - No `TamaPoke` (`Ajustes` -> botão `Bento`): modal `"Trocar sistema"` com **Trabalho** (`ota_0`) e **Programacao** (`ota_1`), validando `esp_image_verify`, salvando NVS (`pet.flushSave()`), parando rádio (`netRadioTake()`) e reiniciando (`esp_ota_set_boot_partition` + `ESP.restart()`).
- Backup de antes da mudança (tabela, NVS, `otadata`, `ota_0`, `ota_1`, FFAT) em `C:\Users\notefael\backup-placa-2026-12-02\`.
