# Etapa: Fase 10 — Rotas, golpes, repouso/botões, painel e testes

**Estado:** Todo o trabalho de PC da Fase 10 (A–E, F.1–F.3, G.1–G.4, H.1–H.3, Z.1–Z.2) está integrado na branch `fase10-z-integracao` (74% flash, 28% RAM, 957 testes / 0 falhas). Pendentes apenas checkpoints físicos (CP0, pinos F.4/F.5, aceite visual H.4, gravação Z.3 e 3 dias Z.4).

**Objetivo:** o dono escolhe o time das Rotas, tem várias rotas por faixa de nível com energia que limita as lutas (sem lutas offline), até 500 golpes aprendíveis com Escolher golpe, repouso de tela e botões laterais, painel de estado da luta e testes mais robustos, sem tirar o jogo das faixas de equilíbrio da Fase 8 (ginásios 39–50%, Copa 12–40%, Rotas 56–82%, economia 44–99 pts/dia) e com flash abaixo de 80%.

**Decisões:** [questionário da Fase 10](../questionario/2026-12-05-fase10.md) (D1 a D12) e as specs #6 a #12 em playertwo1/TamaPoke. **Princípio:** código em branches desde já; gravação única na placa só depois do aceite da Fase 9 (D9, D10).

Este arquivo é só um índice. Para trabalhar numa fase, leia apenas o documento dela.

| Fase | Resultado | Checkpoint | Estado | Documento |
|---|---|---|---|---|
| F10-0 | Fase 9 aceita (3 dias) | CP0 | Em andamento | [F10-0 — Aceite da Fase 9](fase10/F10-0-ACEITE.md) |
| F10-A | Escolher e salvar o time das Rotas (#9) | CP1 | Implementada no PC | [F10-A — Time das Rotas](fase10/F10-A-TIME-ROTAS.md) |
| F10-B | Várias rotas por faixa de nível nas nove regiões (#11) | CP2 | B.1–B.6 implementadas no PC | [F10-B — Várias rotas](fase10/F10-B-VARIAS-ROTAS.md) |
| F10-C | Energia de Rotas e Lazer, sem lutas offline (#12) | CP3 | Implementada no PC | [F10-C — Energia](fase10/F10-C-ENERGIA.md) |
| F10-D | Golpes: base e Escolher golpe (#6) | CP4 | Implementada no PC | [F10-D — Golpes, base](fase10/F10-D-GOLPES-BASE.md) |
| F10-E | Golpes: efeitos novos rumo a 500 (#6) | CP5 | Implementada no PC (5 fatias, catálogo 312) | [F10-E — Golpes, efeitos](fase10/F10-E-GOLPES-EFEITOS.md) |
| F10-F | Tela em repouso e botões laterais (#7, #10) | CP6 | Repouso no PC (`8fe1374`), pinos e teste físico pendentes | [F10-F — Tela e botões](fase10/F10-F-TELA-BOTOES.md) |
| F10-G | Painel de estado e testes pelo que o jogador vê | CP7 | Implementada no PC (G.1–G.4) | [F10-G — Painel e testes](fase10/F10-G-PAINEL-TESTES.md) |
| F10-H | Sprites de Rotas, Ginásios e Lazer (#8, só Codex) | CP8 | H.3 integrada; H.4 aguarda aceite no dispositivo | [F10-H — Sprites](fase10/F10-H-SPRITES.md) |
| F10-Z | Gravação única e aceite de 3 dias | CP9 | Z.1–Z.3 concluídas (gravada em `ota_2`, `HEALTH` OK); Z.4 (3 dias) em andamento | [F10-Z — Gravação](fase10/F10-Z-GRAVACAO.md) |
| F10-I | Todos os golpes (~900), só em português | CP10 | Implementada e gravada (920 golpes, 0 falhas) | [F10-I — Todos os golpes](fase10/F10-I-TODOS-OS-GOLPES.md) |
| F10-J | Remover todo o texto em inglês (somente PT-BR, ~15,3 KB livres) | CP11 | Implementada no PC (`PLACA-FASE10-J.md`, −14,4 KB líquidos + 18 líderes via SD) | [F10-J — Somente PT-BR](fase10/F10-J-SO-PTBR.md) |

## Regras da etapa
- Uma branch por fatia e `fechar-etapa` no fim de cada uma; nada vai para a placa antes de F10-Z (D10); os CPs de F10-A a F10-G se provam no PC (testes, simulador, capturas) e a prova na placa é o aceite de F10-Z.
- Mudança de save (time, rotas, energia, golpes, repouso) só com migração por tamanho e teste com save antigo; `BACKUP` antes de gravar.
- Equilíbrio sempre re-medido (`sim_region_adj`, `econ_week`) a cada fase que o toque; alerta de flash 80% (hoje 69%).
- Arte só pelo Codex (F10-H); até chegar, ícones provisórios desenhados por código.
