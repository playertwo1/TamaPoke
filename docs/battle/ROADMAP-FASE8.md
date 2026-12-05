# Roadmap: Fase 8, validar, equilibrar, acabar e aprofundar

Atualizado em 2026-12-04 · Horizonte: sem data (Now / Next / Later) · Público: interno (o próprio dono do jogo)

Base: [questionário da Fase 8](../questionario/2026-12-04-fase8.md), decisões D1 a D16. Continua a [Fase 7](ROADMAP-FASE7.md) (7.1 a 7.15 feitas; a 7.0, teste na placa, entra aqui como a frente A).

**Por que sem datas:** não há medida de capacidade nem data fixa; qualquer data seria inventada. A ordem vem de D2 (placa → equilíbrio → acabamento → profundidade) e das dependências. Cada fatia tem "pronto quando" observável.

**Como se executa (D12, D14):** cada fatia roda como na Fase 7: branch `fase8-N-nome`, um subagente (Claude ou Codex, pelo maior saldo de cota) faz, o coordenador confere (testes, capturas, diff) e fecha com a skill `fechar-etapa` (commit, merge na `mods`, push no `origin`, apaga a branch). Ao fim de **cada frente** a execução para: o coordenador entrega um **roteiro de teste na placa** e o dono grava, joga e conta o que bateu (4 testes no total). Parada extra: cota de todos os provedores abaixo de 10% ou erro grave.

**Aceite da fase (D13):** o dono joga **3 dias seguidos na placa** sem travar nem perder save, com as metas de equilíbrio medidas (D4) e os 4 roteiros aprovados.

## Frente A: placa (primeiro, D2)

| Fatia | Resultado (o que o jogador sente) | Pronto quando | Depende de |
|---|---|---|---|
| 8.1 Compilar o firmware (**feita 2026-12-04**: arduino-cli 1.6.0 no Windows, core esp32 3.3.10; flash 2.061.343 B = 65%, RAM 89.516 B = 27%; avisos de formato e truncamento corrigidos; ASan segue `NOT_RUN`, WSL parado; luta em 0,7x) | O jogo realmente vira firmware: o que foi feito nas fatias 7.7 a 7.15 compila e cabe | Iniciar o WSL (`vmcompute` como administrador) ou instalar `arduino-cli` no Windows; `arduino-cli compile --warnings=all` com a placa `esp32s3` 16M/OPI; tamanho de flash e RAM medido (alvo: flash abaixo de 80%; hoje estimado ~65%); testes completos com AddressSanitizer (`make -C test asan`) no WSL; avisos novos listados | D15 |
| 8.2 Roteiro de teste da Fase 7 (**feita 2026-12-04**: `PLACA-FASE8-1.md` com 9 blocos, gravação documentada) | O dono sabe exatamente o que abrir e o que esperar na placa | `docs/battle/PLACA-FASE8-1.md`: checklist curto por etapa (XP, arte, naturezas, pedras, loja 2 e 3, trilha 1v1/2v2, golpes e ficha, itens segurados, bagas, ginásio com times novos, Elite e Copa, prêmio de líder, criação), cada item com "ação → resultado esperado"; script de gravação documentado | 8.1 |
| 8.3 Correções da placa 1 | O que o teste na placa achou de errado está corrigido | O dono grava, joga o roteiro e conta; cada defeito vira correção com teste no PC e nova gravação até o roteiro passar. **Checkpoint 1: teste na placa do dono** | 8.2 |

## Frente B: equilíbrio e revisão (D4, D7)

| Fatia | Resultado | Pronto quando | Depende de |
|---|---|---|---|
| 8.4 Corrigir as regiões fora da faixa (**feita 2026-12-04**: tabela `MENU_REGION_TUNE` por região em `battle_menu.h`; 9 regiões nas faixas de ginásios e Copa; 764 testes; ver `EQUILIBRIO-8-4.md`; pendente: ginásios nv45 de Alola/Paldea um pouco acima de 50%) | Galar e Alola ficam na meta; Kanto ganha folga | Metas de D4 (ginásios 39–50%, Copa 12–40%, Rotas 56–82%, economia 44–99/dia com 12 lutas/dia) medidas por região na tabela completa (9 regiões × níveis 30/50/70, treino 40 e 60); Galar nv70 treino 40 (hoje 1,3%) e Alola nv30 (acima do teto) corrigidos; nenhum teste de faixa afrouxado | 8.3 |
| 8.5 Revisão de conteúdo (**entregue 2026-12-04**: `revisao-8-5.html` para marcar vetos; texto da Faixa Focal corrigido; vetos do usuário, se houver, entram como ajuste depois) | Os 45 times da Elite e campeões e os 150 nomes de golpes em português estão aprovados pelo dono | Tabelas curtas (um quadro por treinador; lista dos nomes) entregues; o dono veta só o que estranhar; vetos aplicados com o gerador (`tools/gen_gyms.py`, `tools/moves_pt.json`) e testes; texto da Faixa Focal corrigido (diz "com HP cheio") | 8.4 |
| 8.6 Fechar a frente B (**feita 2026-12-04**: tabela final em `EQUILIBRIO-8-4.md`, roteiro em `PLACA-FASE8-2.md`) | Tudo medido e pronto para o teste 2 | Tabela final de equilíbrio por região no repositório; `PLACA-FASE8-2.md` com o roteiro. **Checkpoint 2: teste na placa do dono** | 8.5 |

## Frente C: acabamento (D5)

| Fatia | Resultado | Pronto quando | Depende de |
|---|---|---|---|
| 8.7 Nome do golpe no replay (**feita 2026-12-04**: evento `BE_MOVE` depois do golpe; 768 testes; firmware 65%; capturas em `docs/battle/img/replay-8-7/`; KO ainda sem nome do golpe) | A luta mostra "Charmander usou Ember" | O log da luta passa a guardar o golpe (formato novo do evento, sem estourar `BattleLog`, replay antigo continua legível ou é invalidado de forma explícita); replay mostra o nome em EN e PT; testes de log e replay; capturas | 8.6 |
| 8.8 Aviso de golpe novo (**feita 2026-12-04**: `battleNewMoves` em `battle_moveset.h`; aviso no resultado da Rota, na celebração de nível e marca NEW/NOVO na ficha; 775 testes; firmware 65%; capturas em `docs/battle/img/golpe-novo-8-8/`) | Subir de nível mostra "Charmander aprendeu Slash!" | O resultado da luta e a ficha avisam os golpes novos aprendidos no nível; testes com a tabela de aprendizado; capturas EN e PT | 8.7 |
| 8.9 Item e baga visíveis (**feita 2026-12-04**: `BE_ITEM` no replay; 787 testes; firmware 65%; capturas em `docs/battle/img/item-8-9/`; ícone de item não gasto ficou de fora) | Faixa Focal que salva, Sobras que curam e baga que corta o golpe aparecem na luta | Eventos novos no replay (item gasto, cura de Sobras, baga usada) com texto EN e PT; testes; capturas de cada caso | 8.7 |
| 8.10 Arte do Codex ligada (**adiada para o Later**: a arte de `docs/arte/fase8` não chegou; prompt em `docs/arte/PROMPT-CODEX-FASE8.md`) | Fundos das lutas, coroas e comemoração de evolução do Codex aparecem no jogo | Só começa quando a arte chega (`docs/arte/fundos`, `docs/arte/xp`); cabe na flash (relatório de tamanho); capturas no simulador. Se a arte não chegar, esta fatia vai para o Later | 8.9 |
| 8.11 Fechar a frente C (**feita 2026-12-04**: `PLACA-FASE8-3.md`) | Roteiro 3 pronto | `PLACA-FASE8-3.md`. **Checkpoint 3: teste na placa do dono** | 8.10 (ou 8.9 se a arte não chegou) |

## Frente D: profundidade (D6 a D11, D16)

| Fatia | Resultado | Pronto quando | Depende de |
|---|---|---|---|
| 8.12 Golpe forte com recarga (**feita 2026-12-04**, por Gemini 4 Carbon na Agytayne; 8 golpes `BMOVES[150..157]`, `BE_RECHARGE`, IA com regra; 796 testes; firmware 65%; 9 regiões nas faixas; `RECARGA-8-12.md`) | Golpes como Hyper Beam: dano ~2x e o Pokémon perde o turno seguinte; a IA decide quando vale | Golpes fortes entram na lista curada (D8); estado de recarga no motor; IA com regra (usar quando derruba ou quando o rival está fraco o bastante para valer o turno); replay mostra a recarga; testes e tabela de equilíbrio por região | 8.11 |
| 8.13 Terrenos (**feita 2026-12-05**; 4 golpes `BMOVES[158..161]`, `BE_TERRAIN`, IA com regra neutra no equilíbrio; 813 testes; firmware 65%; 9 regiões idênticas à 8.12; `TERRENOS-8-13.md`) | Terreno elétrico, relvado, névoa e psíquico reforçam um tipo ou protegem de um status por alguns turnos | Golpe de apoio ou item ativa; duração e regra no motor, interação com clima; replay e tela mostram o terreno; IA usa; testes e equilíbrio | 8.12 |
| 8.14 Chefes com fases (**feita 2026-12-05**; fase 2 do ás dos 9 campeões ao cair abaixo de 50 %, `BE_PHASE`, `CHAMPION_PHASES` no gerador; 824 testes; Copa 15,2–39,5 %; ginásios, Rotas e economia idênticos; `CAMPEOES-8-14.md`) | Os 9 campeões mudam na metade da vida (HP abaixo de 50%): golpe único, buff ou troca de estilo | Uma fase por campeão definida no gerador e no motor, com texto e replay; testes de disparo e de efeito; equilíbrio da Copa mantido (12–40%) | 8.13 |
| 8.15 Criação com herança (**feita 2026-12-05**: golpe, passiva e brilho de par raro herdados; `PetRec` v10, `brd` 124 B, `ebr` 12 B, `mvx` novo, migração por tamanho testada; 836 testes; firmware 66%; ver `HERANCA-8-15.md`) | O filhote herda 1 golpe de um pai, pode herdar a passiva e tem mais chance de shiny com pares raros | Regras de herança de golpe (golpes que a espécie não aprende por nível) e de passiva; chance de shiny; `PetRec`/save migrado se precisar (teste de migração); telas; testes; equilíbrio | 8.14 |
| 8.16 Fechar a fase (**feita 2026-12-05**: `PLACA-FASE8-4.md`; falta o teste na placa e os 3 dias de aceite, com o dono) | Roteiro 4 e aceite | Equilíbrio final por região; `PLACA-FASE8-4.md`. **Checkpoint 4: teste na placa do dono e depois 3 dias seguidos jogando sem travar nem perder save (aceite D13)** | 8.15 |

| 8.20 Arte da fazenda e da Bolsa + replay 0,5x (**feita 2026-12-05**: `farm_art.h` por `tools/gen_farm_art.py`, fundos RLE dia/tarde/noite 480x480, adornos, botão/abas/mochila/setas/moldura da Bolsa; replay 0,5x; 863 testes; firmware 69%, RAM 27%; capturas em `docs/battle/img/arte-8-20/`; falta teste na placa) | Arte aprovada ligada | — | 8.19 |

| 8.21 Evolução manual com cena estilo FireRed (**feita 2026-12-05**: ícone ao lado do parceiro e dos da fazenda, cena `evo_scene.ino`, fim da evolução automática da fazenda; 866 testes; firmware 69%, RAM 27%; `EVOLUCAO-8-21.md`; falta teste na placa) | O dono escolhe quando evoluir | — | 8.20 |

| 8.22 Pendências pequenas (**feita 2026-12-05**: botão da Bolsa na tela do ovo; ícone de evolução nas fichas de estado e de cuidar da fazenda; 866 testes; firmware 69%; capturas em `docs/battle/img/pequenos-8-22/`; falta teste na placa) | Bolsa com parceiro ovo; ícone nas fichas | — | 8.21 |

## Later

- Armadilhas de entrada (a luta 3v3 não troca de Pokémon, pouco efeito) — D9.
- Itens de campo segurados (sombrinha, cristal) — D9.
- Bônus de Pokémon da fazenda na luta — D11.
- Fila de um por vez, PvP e todos os ~900 golpes: fora desde a Fase 7.

## Premissas e riscos

- **Compilação:** o ambiente atual não compila firmware (WSL parado, sem `arduino-cli` no Windows). A 8.1 destrava isso; sem ela, nada da fase pode ser provado no aparelho.
- **Flash:** ~65% hoje (estimado, 2,05 MB de 3,14 MB). Golpes fortes, terrenos, chefes, arte e herança somam dados e código; sinal de alerta: passar de ~80%. Medir ao fim de cada frente.
- **Equilíbrio:** golpe forte, terrenos e passivas herdadas mudam as taxas de vitória; sinal de alerta: qualquer meta de D4 fora da faixa. Margens atuais: ginásios de Kanto nv30 ≈ 40,0% (meta 39–50%), Copa de Kanto ≈ 1,6 ponto acima do piso.
- **Save:** a criação com herança (8.15) pode mudar o save de novo; migração por tamanho de arquivo e teste com save antigo.
- **Log da luta:** 8.7 e 8.9 mexem no formato do evento (4 bytes); replay e testes precisam acompanhar.
- **Arte:** a 8.10 depende de entrega externa; se não chegar, vai para o Later.
- **Placa:** o dono é o único com a placa; os 4 checkpoints dependem dele (D3, D12). Passiva herdada pode desequilibrar passivas fortes (menor confiança de D11).

## Decisões em aberto

Nenhuma bloqueante. Decididas pelo coordenador (D15, D16; vetáveis): começar pela compilação; dentro de cada frente, primeiro o que mede e corrige; criação com herança por último por mexer no save.

## Revisão

Ao fechar cada frente e depois de cada teste na placa. Revisão antecipada se: a flash passar de 85%, a migração de saves falhar com um save real, a simulação de equilíbrio sair do alvo duas vezes seguidas, ou a placa mostrar erro de boot ou de tela na primeira gravação.

## Resultado dos testes na placa

- 2026-12-05: firmware final gravado (COM7, 2.107.808 B). Dono jogou: **velocidade da luta a 0,7x aprovada ("a luta está boa")**. Demais blocos dos roteiros 1 a 4 e os 3 dias de aceite: aguardando relato.
