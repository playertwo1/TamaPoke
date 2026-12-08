# F10-J — Só português do Brasil (futura)

**Estado:** Implementada no PC em 08/12/2026 (`PLACA-FASE10-J.md`). **Checkpoint:** CP11. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** todo o firmware do TamaPoke passa a operar exclusivamente em português do Brasil (sem `LANG_EN`, sem chave de idioma na NVS e sem botão de idioma em Configurações), simplificando `i18n` e recuperando ~15 KB de flash (ou ~19,5 KB caso `F10-I.1` ainda não tenha removido `BMOVE_NAME_EN`).

**Pré-requisito:** F10-I concluída e aceita (CP10). Caso seja executada antes da F10-I, a remoção de `BMOVE_NAME_EN` ocorre aqui e não se soma novamente na F10-I.1.

## Economia estimada de flash

Partição de app de 3 MB = **3.145.728 B** (ponteiros `const char*` de **4 B** no ESP32-S3; valores líquidos descontam literais idênticos entre EN e PT-BR já mesclados pelo `-fmerge-constants` do GCC).

| Bloco | Entradas | Literais + `\0` (bruto / líquido) | Ponteiros (`4 B`) | Subtotal (bruto / líquido) | % da flash (3 MB) |
|---|---:|---:|---:|---:|---:|
| `STRINGS[LANG_EN]` (`i18n.cpp`) | 833 | 11.437 B / 10.994 B | 3.332 B | 14.769 B / 14.326 B | 0,47% / 0,46% |
| Medalhas EN (`MED_NAME`, `MED_LBL`, `MED_DSC`) | 3 × 15 | 352 B / 336 B | 180 B | 532 B / 516 B | 0,02% / 0,02% |
| `LANG_CODES` + despacho de idioma / NVS (est.) | — | ~14 B | ~8 B | ~450 B | ~0,01% |
| **Total sem `F10-I.1`** *(pós-F10-I)* | **878** | **11.803 B / 11.344 B** | **3.520 B** | **~15.751 B / ~15.292 B** | **0,50% / 0,49%** |
| `BMOVE_NAME_EN` (`battle_moves.h`, já na `F10-I.1`) | 312 | 3.363 B / 3.328 B | 1.248 B | 4.611 B / 4.576 B | 0,15% / 0,15% |
| **Total contando `F10-I.1`** *(não entra em dobro)* | **1.190** | **15.166 B / 14.672 B** | **4.768 B** | **~20.362 B / ~19.868 B** | **0,65% / 0,63%** |

> **Observação:** `stackchan.cpp` (`ITEM_EN`, `NAT_EN`, `REGION_EN` e respostas MCP), `wifisync.cpp` (`PAGINA_EN`, `MSG_BAD`, `MSG_SAVED`) e `gyms.h` (nomes próprios em `.en`) existem apenas em inglês (sem par PT-BR), portanto não geram economia ao remover duplicatas.

## Subfases
- [x] **F10-J.1** Remover `STRINGS[LANG_EN]` e as 3 tabelas de medalhas EN (`MED_NAME`, `MED_LBL`, `MED_DSC`) de `i18n.cpp` / `i18n.h`; transformar `STRINGS` e `MED_*` em arrays 1D em PT-BR; remover `gLang`, `Lang`, `oIngles()`, `loadLang()`, `setLang()` (e migração `lang2`/`lang3` da NVS), fixando `langDayFirst()` como `true`.
- [x] **F10-J.2** Limpar seleções de idioma e botão de troca nas telas e lógica (`screens.ino`, `move_pick_ui.ino`, `status_ui.ino`, `farm_ui_breed.ino`, `gyms_battle.ino`, `scene.ino`, `battle_moveset.h`, `gyms.h`, `text.ino`, `console.ino`, `TamaPoke.ino`); se `BMOVE_NAME_EN` ainda existir, removê-lo como na F10-I.1.
- [x] **F10-J.3** Avaliar se `wifisync.cpp` (portal Wi-Fi) e `stackchan.cpp` (MCP) permanecem em inglês ou são traduzidos (impacto neutro em flash), e atualizar a suíte de testes (`test/test_i18n.cpp` e testes que iteram `LANG_EN`/`LANG_PT` ou `BMOVE_NAME_EN`).
- [x] **F10-J.4** Compilar no PC e para ESP32-S3, medir flash e RAM finais, rodar todos os testes e registrar em `PLACA-FASE10-J.md`.

## Aceite (CP11)
- Nenhuma string ou tabela duplicada em inglês (`STRINGS[LANG_EN]`, `MED_*[LANG_EN]`, `BMOVE_NAME_EN`) no binário.
- Datas sempre em formato `dia/mês`, zero regressão na UI (Configurações, Medalhas, Escolher golpe, Replay) e suíte de testes 100% verde no PC.
