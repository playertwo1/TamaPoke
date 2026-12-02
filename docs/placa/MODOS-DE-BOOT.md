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

- Os 3 modos ligam depois da nova tabela (log serial passa do bootloader nos três; no Pokémon aparece `TamaPoke fw v2026.11.30`).
- Backup de antes da mudança (tabela, NVS, `otadata`, `ota_0`, `ota_1`, FFAT) em `C:\Users\notefael\backup-placa-2026-12-02\`.

## Não verificado

- O botão de troca de modo dos apps de trabalho e programação foi escrito fora deste repositório: não se sabe se chega ao `ota_2`.
- A FFAT foi apagada e reformatada pelo app; os 4 JSONs antigos (`tasks`, `alarms`, `cache`) estão só no backup.
- O TamaPoke ainda não tem botão para voltar aos outros modos: a volta é por `boot_mode.py`.
