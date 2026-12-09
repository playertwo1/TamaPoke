# F11-B — Revanche por passos / Vs. Seeker (Onda 11A)

**Estado:** Implementada no PC, aguardando aprovação do dono (CP2). **Checkpoint:** CP2. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** o jogador recarrega 1 carga de revanche a cada 500 passos (acelerômetro da placa ou sync do iPhone), sem gastar energia das Rotas, e pode desafiar treinadores de rota e líderes de ginásio já vencidos em até 5 níveis crescentes (D7).

**Pré-requisito:** nenhum para código no PC (D10); gravação na placa só em `F11-ZA` após `CP0`.

## Subfases
- [x] **F11-B.1** Implementar lógica pura em `vs_seeker.h`: acúmulo até 500 passos (teto de 1 carga pronta por vez, sem empilhar excesso de sync do iPhone), progressão em até 5 níveis por treinador/líder vencido, teto diário de pontos/XP e testes unitários no PC (D7).
- [x] **F11-B.2** Definir blob NVS próprio (ou extensão versionada) coberto por `backup.cpp`, com testes de migração a partir de save antigo sem revanche.
- [x] **F11-B.3** Ligar entrada de passos (`steps.h` e `phonesteps.h`) ao carregador e criar o acesso/indicador visual de revanche nas telas de Rotas e Ginásios (usando o replay padrão de `gyms_battle.ino`, só textos PT-BR CP437).
- [x] **F11-B.4** Re-simular economia (`econ_week`) e taxas de vitória dos 5 níveis de revanche no PC; gerar capturas SDL e registrar `PLACA-FASE11-B.md`.

## Aceite (CP2)
- Testes PC cobrem recarga em 500 passos, trava de 1 carga ao receber salto de 5.000 passos, 5 níveis crescentes e migração de save antigo.
- Economia medida permanece entre 44 e 99 pts/dia; revanche não consome energia de Rotas (`energy.h`) nem bloqueia o intento diário de ginásio.
- Build ESP32-S3 < 80% flash, 0 avisos nos arquivos tocados.
