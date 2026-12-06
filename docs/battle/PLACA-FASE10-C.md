# Placa — Fase 10.C (energia independente para Rotas e Lazer, #12)

Capturas do simulador: `docs/battle/img/energia-10c/` (scripts `sim/scripts/energia-10c.txt` e `sim/scripts/energia-10c-falta.txt`, EN e PT).
**Não grava na placa ainda** (D10): vai junto na gravação única F10-Z, depois do aceite da Fase 9.

## O que mudou
- `energy.h` (lógica pura): duas reservas independentes com teto rígido (`EnergyPool` de 8 B e `EnergyState` de 20 B, `ENERGY_VER = 1`), persistidas no blob NVS `"tpidle"` / `"en"` (já coberto por `backup.cpp` na lista de namespaces `NS`).
  - **Rotas (D4):** `ENERGY_ROUTES_INIT = 10`, `ENERGY_ROUTES_CAP = 20`, `ENERGY_ROUTES_REGEN = 2` (+2/h em blocos inteiros de `ENERGY_TICK_S = 3600` s), `ENERGY_ROUTE_FIGHT_COST = 2` por luta iniciada (manual ou automática, vitória ou derrota, chefe de trilha e rotas da F10-B incluídos).
  - **Lazer (D12):** `ENERGY_LAZER_INIT = 8`, `ENERGY_LAZER_CAP = 8`, `ENERGY_LAZER_REGEN = 2`, custos por atividade em `fun.h` (`funEnergyCost`): Quiz `1`, Culinária `2`, Treino/Dojo `2`, Safari `3`; atividades antigas por tipo (`FUN_OLD`) custam `0`.
  - **Relógio e proteção:** fração de hora preservada enquanto abaixo do teto; excesso acima do teto é descartado (`stamp = 0`, nova hora começa ao gastar). Relógio inválido (`0`), retrocesso (`now < stamp`) e salto suspeito (`> ENERGY_JUMP_MAX_S` = 30 dias) não concedem pontos sem `energyRevalidate`; `energyRebase` preserva a fração em mudança de fuso/NTP; `energyTickMono` usa tempo monotônico enquanto ligada sem hora de parede válida (`gEnergyClockOk == false`).
  - **Migração única:** save antigo sem a chave `"en"` inicializa com `10/20` e `8/8` uma única vez sem tocar em dados do pet, fazenda ou progresso (`tamapoke`, `tpidle`/`st`, `rp`, `rt`, `tpteam`).
- `idle_battle.h` e `idle.ino` (D3): removidas as lutas offline (`IDLE_ENERGY`, `IDLE_OFFLINE_MIN_S`, `IDLE_WINDOW_S`, `IDLE_CATCHUP_MAX`). `idleDiscardOverdue` descarta todos os horários vencidos e agenda apenas o próximo horário futuro na cadência de 2 h, mantendo a rota automática ligada se estava ligada. `idleFightRun` e `idleAdvance` debitam `ENERGY_ROUTE_FIGHT_COST` da reserva de Rotas sem tocar em `pet.energy`.
- **Reequilíbrio do prêmio (C.5, D4):** `IDLE_WIN_DIFF_DIV` alterado de `9` para `30` em `idle_battle.h` (`IDLE_WIN_BASE = 2` mantido; vitória comum paga `IDLE_WIN_BASE + diff / IDLE_WIN_DIFF_DIV`) para manter a economia dentro de 44–99 pts/dia no novo ritmo de até 24 lutas/dia sem mexer no ritmo.
- `routes.ino`, `fun.h`, `fun.ino`, `lazer_ui.ino`, `screens.ino`, `i18n.h`/`i18n.cpp`, `TamaPoke.ino`: exibição de saldo e tempo até a próxima recarga (`mm:ss` / `XhYYm`), custos na lista e na confirmação, toast de falta (`energyToastLack`: quanto falta e em quanto tempo volta a caber), além de `LazerSession` (`lazerSessionBegin` / `lazerSessionCharge` / `lazerSessionRollback`) contra toque duplo e falha de gravação (`energySave` / SD).

## Medido (PC)

### Economia (`test/econ_week.cpp`, 7 dias, reserva compartilhada 10/20 +2/h custo 2)
Parâmetros da simulação: 3 ginásios/semana (3 lutas cada), `5` pts/dia de passos, meta **44–99 pts/dia** (D4). Valores em **pts/dia** para **Kanto Nv 25 / Johto Nv 40 / Sinnoh Nv 60**:

| Perfil (auto + manual / dia) | Antes (`IDLE_WIN_DIFF_DIV = 9`) | Depois (`IDLE_WIN_DIFF_DIV = 30`) | Com coleção +5% (`SIM_COL=50`, depois) | Meta 44–99 |
|---|---|---|---|---|
| Casual (`0 + 3` = 3 lutas/dia) | 26,9 / 33,3 / 46,3 | **26,9 / 30,9 / 41,1** | — | baixa atividade |
| Regular (`6 + 6` = 12 lutas/dia) | 44,6 / 58,6 / 86,6 | **44,6 / 51,4 / 67,7** | **44,6 / 51,3 / 67,1** | ✔ todas na faixa |
| Intenso (`12 + 12` = 24 lutas/dia, teto D4) | 68,6 / 93,3 / **126,0** (acima) | **68,6 / 80,4 / 87,4** | **70,6 / 79,6 / 88,3** | ✔ todas na faixa |

Referência `EQUILIBRIO-9-B` (sem manuais, `econ_week -1 {0,6,12} 0` com `DIV = 30`): `0` auto = `20,9 / 26,0 / 36,3`; `6` auto = `31,4 / 40,1 / 47,7`; `12` auto = **`44,6 / 51,7 / 62,3`** pts/dia (todas na faixa).
Lazer: as 8 opções custam 69 pts no total; energia do Lazer 8/8 (+2/h), soma das 4 atividades = 8 en (1/2/2/3); Quiz com 3/5 paga 6 pts (custa 3 pts + 1 en).

### Taxa de vitória nas Rotas (`test/sim_routes.sh`, 600 trilhas, faixa 56–82%)
- **legada (0):** 81,6% (Nv 25) · 81,4% (Nv 40)
- **Bosque (16):** 74,2% (Nv 25) · 81,6% (Nv 40)
- **Praia (17):** 80,8% (Nv 25) · 81,0% (Nv 40)
- **Montana (18):** 66,2% (Nv 25) · 79,0% (Nv 40)
- **Vulcan (19):** 79,8% (Nv 25) · 81,0% (Nv 40)
- **Campo (20):** 68,5% (Nv 25) · 80,4% (Nv 40)
Todas dentro de **56–82%**.

### Testes unitários (`bash test/win_tests.sh`)
- **908 testes, 1.472.573 asserções, 908 passando, 0 falhas** (20 testes da suíte `energy` em `test/test_energy.cpp`: 10 iniciais / 5 lutas / 6ª bloqueia; cheia / 10 lutas / 11ª bloqueia; vitória/derrota/chefe/rota 10-B sem mexer em `pet.energy`; 59:59 vs 60:00 em Rotas e Lazer; teto rígido e nova hora ao gastar; cálculo de falta/espera; 48 h e 7 dias offline com 20/20, 8/8, zero lutas retroativas, no máximo 10 lutas seguidas e automática só no próximo horário futuro; sem hora válida não recarrega offline até revalidar; tempo monotônico e transição para RTC; reinício preservando saldo e fração; backup/restauração com e sem chave `"en"` preservando pet/fazenda/progresso; independência entre Rotas e Lazer; confirmação dupla nas 4 atividades de Lazer e rollback em falha de gravação).

## Roteiro na placa (depois de F10-Z)
1. **Backup e migração única:** rodar `BACKUP` antes; ao ligar com save anterior sem `"en"`, conferir `10/20` em Rotas e `8/8` em Lazer, sem alterar pet, fazenda ou trilhas; testar `RESTORE` com backup sem `"en"` e com backup já migrado.
2. **Rotas e bloqueio sem gasto:** com `10/20`, iniciar 5 lutas seguidas (manual/AUTO) até `0/20`; confirmar que `pet.energy` não é consumido e que a 6ª tentativa mostra o toast de falta (`Faltam 2 (XXm)`) sem gastar nem avançar nó. Com `20/20`, confirmar no máximo 10 lutas seguidas e bloqueio na 11ª.
3. **Lazer e independência:** executar Quiz (`1`), Culinária (`2`), Dojo (`2`) e Safari (`3`), conferir Lazer em `0/8`, Rotas intacta e ausência de débito/prêmio duplicado em toque rápido na confirmação.
4. **Reinício:** reiniciar com reserva parcial (`6/20`, `5/8`) e anotar saldo + contador `mm:ss` antes e depois — não pode zerar nem voltar aos iniciais (`10/20`, `8/8`).
5. **Recarga de RTC usando a opção de repouso da #7 (após F10-F/F10-Z):** ligar a rota automática, deixar as reservas baixas, entrar em repouso (opção #7) ou desligar com RTC válido por > 1 h (e depois por período longo / overnight): confirmar recarga de `+2/h` limitada a `20/20` e `8/8`, **zero lutas retroativas** no retorno e disparo da automática somente no próximo horário futuro na cadência de 2 h.
6. **Sem RTC válido:** testar boot sem hora de parede: confirmar que o período offline não concede recarga ao sincronizar NTP/revalidar e que ligada a contagem avança por tempo monotônico.

## Não provado
- **Compilação do firmware (`arduino-cli`):** tamanho de flash e RAM após a F10-C não foi medido neste turno (fica para o coordenador verificar antes do F10-Z).
- **Placa real (ESP32-S3):** NVS real, `backupSave`/`backupRestore` em SD real, toque físico, falha real de gravação na flash/SD, opção de repouso da #7 (entra na F10-F) e sincronização real de NTP após boot sem bateria do RTC.
- **`test_walltime`:** excluído no Windows por `test/win_tests.sh` (testado apenas em ambiente POSIX).

## Auditoria do coordenador (antes de fechar)
- Achado e corrigido: depois de **mais de 30 dias desligada** com a reserva abaixo do teto, o "salto suspeito" congelava a recarga para sempre (nada revalidava no boot). Agora `energyBoot` (boot com RTC válido) enche até o teto nesse caso e re-ancora uma âncora que ficou no futuro (relógio que voltou), sem lutas simuladas. Teste: `boot_apos_mais_de_30_dias_enche_ate_o_teto_e_reancora_relogio_que_voltou`.
- Decisão a confirmar (D4): o prêmio da vitória comum caiu (`IDLE_WIN_DIFF_DIV` 9→30). Em regiões iniciais quase não muda; nas altas (diff grande) cai de ~11 para ~4 pts por vitória comum. Foi o que manteve o perfil intenso (24 lutas/dia) em 87 pts/dia em vez de 126.
- Firmware compila: flash 2.204.967 B (70%), RAM 91.372 B (27%). Suite: 909/909. Não gravado na placa (F10-Z).

## Decisão do dono (2026-12-06): prêmio como era
O dono preferiu **manter os pontos como estavam** (`IDLE_WIN_DIFF_DIV` volta a 9) e o ritmo de até 24 lutas/dia: encolher o prêmio tira a graça e vira trabalho. As seções acima sobre `DIV = 30` ficam só como histórico.
Economia medida de novo com `DIV = 9` (Sinnoh nv 60, pts/dia): casual (3 lutas/dia) 46,3 · regular (12 lutas/dia) 86,6 · intenso (24 lutas/dia) **126,0**. Só o perfil intenso passa de 99 (a faixa 44–99 era uma meta da Fase 8, não uma regra do jogo); regular e casual ficam dentro. Suíte: 909/909 com `DIV = 9`.
Revisar se: o ganho de pontos de quem joga no máximo desequilibrar a loja/progressão (então descer o prêmio só acima de certo número de lutas/dia, ou aumentar o custo de energia).
