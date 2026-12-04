# Roadmap: Fase 7, profundidade da luta

Atualizado em 2026-12-03 · Horizonte: sem data (Now / Next / Later) · Público: interno (o próprio dono do jogo)

Base: [questionário de pendências gerais](../questionario/2026-12-03-pendencias-gerais.md), decisões D1 a D23. Continua a [Fase 6](ROADMAP.md) e usa o motor de [SPEC.md](SPEC.md).

**Por que sem datas:** não há medida de capacidade (horas por semana) nem data fixa; qualquer data seria inventada. A ordem vem das dependências (D22: motor primeiro). Cada fatia tem "pronto quando" observável.

**Visão (D1 a D14):** escolher golpes, passiva e item muda a luta; os Pokémon decidem com inteligência (golpe pela eficácia, alvo certo, preparo na hora certa, golpes de apoio e debuff); o tipo importa; ginásios e torneios pedem estratégia; itens pesam.

## Now

| Fatia | Resultado (o que o jogador sente) | Pronto quando | Depende de |
|---|---|---|---|
| 7.0 Teste na placa do que já foi enviado | Confiança de que XP, arte, naturezas, pedras, loja 2 e a trilha 1v1/2v2 funcionam no aparelho | Gravado na placa e jogado: uma Rota, uma luta de ginásio, uma evolução, a loja 2; achados anotados | Placa e cabo (usuário) |
| 7.1 Dados de golpes | Existe uma lista de ~150 golpes (tipo, categoria, poder, precisão, efeito) e o que cada espécie aprende por nível | `tools/gen_moves.py` gera `battle_moves.h` a partir do PokeAPI; amostras batem (ex.: Charizard aprende Lança-chamas por nível); flash do arquivo medida e dentro do orçamento | —  *(feita em 2026-12-03: 150 golpes por regra automática `tools/curate_moves.py` + `tools/gen_moves.py` → `battle_moves.h`, 6459 entradas de aprendizado, ~20 KB calculados; ainda não medido no binário porque nada inclui o arquivo até a 7.2; nomes em português a revisar)* |
| 7.2 Dano por golpe | A luta usa o tipo do golpe contra os dois tipos do defensor, com STAB, categoria e precisão | Testes: super/pouco efetivo/sem efeito, STAB e dupla fraqueza; as lutas antigas continuam determinísticas com o golpe padrão | 7.1 *(feita em 2026-12-03: `BattleMon.move` + `battleAtkOf`; golpe padrão = poder 60, tipo 1, sem STAB; 638 testes; firmware 64% (+1,4 KB); ainda nenhum golpe é escolhido na luta real, isso vem na 7.4/7.5)* |
| 7.3 Golpes de status | Curar, subir atributo, baixar atributo do rival, status, clima e proteger viram golpes; o suporte separado some | Os 12+ efeitos atuais (`EFF_*`) existem como golpes; migração de saves (`supportSel` vira golpes) testada com saves antigos; `make asan` limpo | 7.2 *(feita em 2026-12-03: 24 dos 25 efeitos viram golpes (os 6 que faltavam entraram na lista: Coaching, Heal Pulse, Follow Me, Reflect, Tailwind, Trick Room); `Athlete.statusSel` manda sobre `supportSel`; save antigo vira o golpe equivalente sem mexer no save (decisão do usuário); congelar fica sem golpe de estado, mantém o caminho antigo; 641 testes, ASan limpo; firmware 64%. A luta ainda executa o suporte pelo caminho antigo: escolher/usar golpes é a 7.4/7.5)* |
| 7.4 IA de golpe e alvo | Os Pokémon escolhem o melhor golpe, o alvo certo e usam apoio na hora certa | Cenários de teste (derrubar o fraco, curar o aliado, debuff no mais perigoso) passam; simulação de 10 mil lutas sem golpe nunca usado nem sempre usado | 7.3 *(feita em 2026-12-03 por subagente Codex gpt-6.2-sol/high, revisada por mim: `BattleMon.moves[4]`, `battleChooseAttack` (dano esperado x precisão, derrubar vence), apoio por golpe reutiliza `battleSupportTarget`; conjunto vazio = luta idêntica byte a byte (5.000 lutas); 653 testes + ASan; 10.000 lutas sem estouro de log, nenhum golpe sempre/nunca escolhido; firmware 64%. Ninguém monta conjuntos ainda: é a 7.5)* |
| 7.5 Montar os 4 golpes | Na ficha o jogador monta 4 golpes entre os já aprendidos; o padrão automático monta um bom conjunto | Tela vista no simulador (capturas), trocar golpe vale em Rota, ginásio e Copa; golpes aprendidos ao subir de nível aparecem | 7.3 *(feita em 2026-12-03, lógica e save por Codex gpt-6.2-sol/high revisados por mim, tela por mim: `battle_moveset.h` (padrão automático, validação, ciclo), `PetRec` v9 com `moves[4]` (v1–v8 migram com os golpes automáticos), tela de estado com 2×2 golpes tocáveis (capturas no simulador, EN e PT sem acento), `petAthlete`/`farmAthlete` aplicam o conjunto a Rota, ginásio e Copa; 670 testes + ASan; firmware 65% (+22 KB). Rivais ainda usam o golpe padrão: a 7.12 monta os deles e a 7.7 recalibra o equilíbrio; subir de nível mostra os golpes novos no ciclo, sem aviso na tela)* |
| 7.6 Efetividade na tela | "Super efetivo!" / "pouco efetivo" no replay; dica de vantagem no time contra o rival | Capturas do replay e da tela do time; dica correta em 10 combinações de tipo | 7.2 *(feita em 2026-12-03: o texto "super efetivo / pouco efetivo / imune" já existia no replay desde a Fase 5, não foi tocado; novo: `team_hint.h` + triângulo verde/vermelho na tela de escolher o time contra o rival, com legenda, 10 combinações de tipo testadas; 676 testes + ASan limpo; firmware 65%. O replay ainda não mostra o NOME do golpe: o log de 4 bytes não guarda o golpe)* |
| 7.7 Equilíbrio do motor novo | Ginásios, Copa e Rotas usam golpes automáticos nos rivais | Ginásios de Kanto 39–50%, Copa de Kanto 12–40%, Rotas 56–82%, economia 44–99 pontos/dia | 7.4, 7.5 *(feita em 2026-12-03. Ginásios de Kanto 42,93% / 49,18% no Nv30 / Nv60. Copa de Kanto 14,01% / 25,01% no Nv30, 22,92% / 37,89% no Nv50 e 19,91% / 34,66% no Nv70, com treino 40 / 60. Nove cenários de Rota entre 76,1% e 81,7%. Com 12 lutas automáticas/dia, 51,6 / 68,1 / 93,7 pontos em Kanto / Johto / Sinnoh. A economia ficou abaixo de 44 em Kanto e Johto com 0 lutas (26,3 / 32,4) e em Kanto com 6 (38,3), limitação estrutural dos cenários de baixa atividade já medida na base (24,6 / 32,4 e 33,1). Testes de lógica: 678 passaram, 0 falharam. Firmware ESP32-S3: 2.045.839 B de flash (65%) e 89.292 B de RAM estática. Validação em placa pendente.)* |
| 7.8 Evoluções de reserva 20/36 (**feita em 2026-12-03**: 70 em nível 20, 40 em 36; `audit_evo_levels.py` confere; 629 testes passam; 6 cadeias deixam de crescer, por regra) | As 110 evoluções sem nível real usam 20 (1ª) e 36 (2ª) | `tools/audit_evo_levels.py` mostra os 110 casos com o nível novo; testes de evolução atualizados; independente do resto | — |

## Next

| Fatia | Resultado | Pronto quando | Depende de |
|---|---|---|---|
| 7.9 Posição frente e trás | 2 na frente e 1 atrás; quem está atrás recebe menos golpes físicos | Motor, tela do time e replay mostram a posição; testes de alvo e dano; sim de equilíbrio refeita | 7.7*(feita em 2026-12-04, motor por Codex gpt-6.2-sol/high revisado por mim, tela por mim: o 3º do time fica atrás e recebe 50% (arredonda para cima, mínimo 1) do dano físico, golpe padrão incluído, até caírem os 2 da frente; `battleIsBack` em `battle.h`, a IA estima com a mesma regra, log de 4 bytes sem mudança. Tela do time marca "Back"/"Tras" no 2º escolhido e o replay marca quem está atrás. Equilíbrio refeito sem mudar constantes: ginásios 40,3–48,9%, Copa 17,3–37,1%, Rotas 75,4–81,8%, economia 50,1/63,4/94,3 com 12 lutas/dia. 683 testes; firmware 65% (2.047.707 B). Não houve troca ativa de posição nem escolha de quem fica atrás além da ordem de seleção)* |
| 7.10 Itens segurados | Cada Pokémon leva 1 item com efeito claro (sobreviver com 1 de HP, reforçar um tipo, curar sozinho, reduzir um tipo de dano) | Catálogo de ~8 itens no motor, na loja e na ficha, com testes; faixa de poder atual migrada | 7.2*(feita em 2026-12-04; motor, loja e ficha em parte por Claude Sonnet 5.5 (conta fael, parou por limite de 5h) e terminada e revisada por mim: 9 itens (faixa de poder igual a antes, Faixa Focal, Sobras, 4 Placas de tipo +20%, Colete Sólido e Especial -20%), um por bicho, não se gastam; `heldSane` trata valor >9 como nenhum; `BattleMon.held` ocupa o preenchimento (44 B, static_assert); Faixa Focal e Sobras usam eventos de HP existentes, log de 4 B sem mudança; IA estima com placas e coletes; loja 3 e mochila 3 (páginas 7 e 8), ficha mostra "Leva/Holds" com o efeito, EN e PT. Capturas no simulador. 708 testes (build nativo no Windows, sem `test_walltime`); firmware NOT_RUN: o WSL ficou indisponível (vmcompute parado, precisa de administrador). Rivais seguem sem item: 7.12)* |
| 7.11 Bagas de uso único | Bagas de cura, de tirar status e de reduzir golpe super efetivo | ~5 bagas no motor e no kit de luta; testes e captura | 7.10*(feita em 2026-12-04, por mim; Claude e Codex estavam sem cota: 5 bagas no kit de luta. As 2 de antes (cura 50%, tira o primeiro status) já existiam; novas: 3 bagas de resistência (Fogo, Água, Planta) que cortam à metade (mínimo 1) um golpe super efetivo do tipo e se gastam, sem evento novo no replay; bits do kit 8/16/32, marca salva com `KIT_ALL` (antes `& 7`); preço 20, ficam na loja 3 e mochila 3 (12 itens); EN e PT. 716 testes (build nativo no Windows, sem `test_walltime`), captura da loja no simulador. Firmware NOT_RUN (WSL parado). Rivais sem bagas até a 7.12; a IA não estima a baga do rival)* |
| 7.12 Times dos líderes por regra | Os 117 líderes têm time completo (4 golpes, passiva, item, posição) com plano reconhecível | `tools/gen_gyms.py` monta os times pelo tema; relatório mostra um plano por líder; simulação de vitória por ginásio no alvo | 7.4, 7.9, 7.10 *(7.12a e 7.12b feitas em 2026-12-04. 7.12a: os 117 líderes (351 Pokémon) com 4 golpes, passiva, item e baga explícitos, `battle_rival.h`, `gyms_plans.h` gerado por `tools/gym_plans.py` via `tools/gen_gyms.py`, relatório `docs/battle/lideres-planos.md`. 7.12b (`docs/battle/EQUILIBRIO-7-12b.md`): o 7.12a tirou ginásios (Kanto 30,66 / 37,74 % no Nv30 / Nv60) e Copa de Kanto (tr40 11,4 / 8,9 / 7,0 %) das faixas; só constantes de nível em `battle_menu.h`: bônus do ginásio +2→+0 e ajuste da Copa −2 e +1 a cada 4 níveis → −4 e +1 a cada 5, sem afrouxar nenhuma faixa nem mexer no gerador. Medido: ginásios de Kanto 40,03 / 40,49 % (Nv30 / Nv60, com e sem status do rival; alvo 39–50); Copa de Kanto tr40 14,88 / 19,31 / 14,53 % e tr60 24,29 / 36,95 / 34,30 % no Nv30 / Nv50 / Nv70 (alvo 12–40); Rotas 75,4–81,8 % nos 9 cenários e economia 50,1 / 63,4 / 94,3 pontos/dia com 12 lutas (não mudaram: não usam `battle_menu.h`). Tabela por região no doc: Alola, Galar e Paldea ficam em 16–32 % nos ginásios. 724 testes (build nativo no Windows, sem `test_walltime`), 0 falhas. Firmware NOT_RUN (WSL parado); validação em placa pendente)* |
| 7.13 Retoque da elite e dos campeões | Os 45 times mais importantes ganham personalidade | Os 45 revisados à mão com o usuário; capturas e simulação | 7.12 |
| 7.14 Prêmio de líder | Cada ginásio, elite e campeão dá um item raro único na primeira vitória | Itens únicos na primeira vitória, não repetem; entram na ficha de medalhas | 7.10, 7.12 |
| 7.15 Criação na fazenda | Escolher 2 Pokémon da fazenda, esperar ~12 h e receber 1 ovo que herda natureza e 3 genes | Tela de criação; limite de 1 ovo por dia por par; testes de herança; save migrado | 7.0 |

## Later

- Golpe forte com recarga e decisão de quando gastar — fica fora da primeira versão (D6).
- Itens de campo e clima — fora da primeira versão (D14).
- Chefes com fases e golpes únicos — descartado agora (D10); reabrir se o resto ficar fácil.
- Fundos das lutas e comemoração de evolução da arte do Codex ligados ao jogo — depende da arte chegar.

## Fora do roadmap

- Fila de um por vez — troca o 3v3 simultâneo (D9).
- Todos os ~900 golpes dos jogos — são ~150 curados (D5).
- PvP — as batalhas são só contra a CPU (regra fixa).

## Premissas e riscos

- **Flash:** o firmware ocupa 64% (2,02 MB de 3,14 MB) depois de tirar os outros idiomas (eram 73%). Os golpes por espécie e os nomes novos precisam caber; é um chute de dezenas de KB, a medir em 7.1. Se não couber, reduzir a lista ou comprimir.
- **Migração de saves:** `PetRec` e os arquivos da granja mudam de formato em 7.3 e 7.9; erro aqui perde Pokémon. Mitigar com migração por tamanho de arquivo (como a v8) e testes com saves reais.
- **Equilíbrio:** trocar o motor muda taxas de vitória. A simulação de 10 mil lutas (7.7) é o freio.
- **Teste na placa:** quase tudo só foi visto em testes no PC e no simulador (7.0).
- **Nomes dos golpes:** só em inglês e português (D24); o jogo tem só esses dois idiomas.

## Decisões em aberto

- Lista exata dos ~150 golpes e quais efeitos entram — afeta 7.1, 7.3.
- Quantos itens segurados (~8) e bagas (~5) e quais — afeta 7.10, 7.11, 7.14.
- Como a IA dos líderes se comporta (mais esperta que a dos Pokémon da Rota?) — afeta 7.4, 7.12.
- O que acontece com os Pokémon que já têm "suporte" escolhido ao migrar para golpes — afeta 7.3.
- Quem retoca a elite e os campeões e como o usuário revisa 45 times — afeta 7.13.

## Revisão

Ao fechar cada fatia 7.x e ao terminar 7.0 (o que a placa mostrar). Revisão antecipada se: a flash passar de 85%, a migração de saves falhar com um save real, ou a simulação de equilíbrio sair do alvo duas vezes seguidas.
