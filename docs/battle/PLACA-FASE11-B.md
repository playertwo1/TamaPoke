# F11-B — Revanche por passos (Vs. Seeker): evidências no PC

Branch `fase11-b-revanche-passos`. Nada gravado na placa (COM7). Capturas em `docs/battle/img/vs-seeker-11b/` (480x480).

## Testes
- `test/win_tests.sh`: 1006 testes, 1002 passaram, 1 falha pré-existente (`battle_replay.every_hit_names_a_move_the_actor_knows`), 1 pulado, 1 falha conhecida.
- `vs_seeker`: 8/8 (184 asserts), 0 avisos em `-Wall -Wextra`. `i18n`: 7/7 com as 14 strings novas (PT-BR CP437).
- Contrato: `VsState` = 56 B (`static_assert`), NVS `tpidle`/`vs`, `VS_VER=1`, carga máxima 1 (500 passos, excesso descartado), teto 10 pts/dia e 3 lutas com XP/dia.

## Economia (`econ_week`, pts/dia, média semanal)
| Perfil | Chamada | Kanto Nv25 | Johto Nv40 | Sinnoh Nv60 |
|---|---|---:|---:|---:|
| Regular | `-1 6 6` (antes) | 44,6 | 60,9 | 84,4 |
| Regular | `-1 6 6 2` (2 revanches/dia) | 47,1 | 64,4 | 86,1 |
| Casual | `-1 0 3 2` | 27,9 | 32,1 | 48,0 |
| Intenso | `-1 12 12 2` | 73,7 | 90,4 | 136,1 |
Regular fica dentro de 44–99 (e ~30–103). Casual e Intenso: valores do baseline já eram 26,9–46,3 e 69,1–131,9; a revanche soma +1,0 a +5,5 pts/dia. Reexecutei `-1 6 6` e `-1 6 6 2` e bateram.

## Taxa de vitória por nível (`test/sim_vs_seeker.cpp`, relato do worker; não reexecutei)
| Nível | Rota (geral) | Líder (geral) |
|---|---:|---:|
| R1 | 90,3% | 64,3% |
| R2 | 82,2% | 55,0% |
| R3 | 68,7% | 45,2% |
| R4 | 55,1% | 37,6% |
| R5 | 44,7% | 30,1% |
Queda monotônica nos dois. Líder R1–R3 entra na faixa 30–60% do projeto; R1 (64%) e R5 (30%) ficam nas bordas.

## Firmware ESP32-S3
`arduino-cli compile --warnings=all`: 2.478.215 B (78% de flash), 96.908 B de RAM (29%). Sem aviso novo nos arquivos tocados (3 avisos em `gyms.ino` linhas 286/377/430 são de código antigo).

## Simulador SDL
`VS STEPS 250` -> 250/500; `VS STEPS 5000` -> 500/500 pronta=1 (sem empilhar). 5 capturas conferidas.

## Não provado
Rodar na placa; trava de gravação `vsSave()` com falha real; salto de dia/meia-noite com relógio real; taxa de vitória reexecutada pelo coordenador.
