# Moedas e dados de Pokémon
Status: concluído (2026-12-02) · Início: 2026-12-02 · Sessões: 2026-12-02
Objetivo: definir como o jogador ganha moeda (pontos) para comprar itens e quais dados de Pokémon (evolução, golpes, natureza, IVs, EVs) passam a valer de verdade no jogo.
Por quê: "temos que ver como ganhar moedas, que é uma forma de comprar itens no jogo"; "puxe nos canais de informações de Pokémon para ver em que nível eles evoluem, os ataques, nature, IVs, tudo isso que altera um Pokémon" (o usuário disse que esses dados são amplamente divulgados em sites de fãs).
Fora de escopo: (a definir)
Combinado: umas 12 perguntas, talvez em duas sessões · ritmo normal, uma pergunta por vez · nada delegado a Claude ainda

## Contexto
- O usuário ainda não jogou: não tem um caso real de compra. Diz que os pontos vinham do xadrez, que não existe mais, e que agora precisam vir das lutas — fonte: o usuário, 2026-12-02.
- O xadrez saiu do jogo (`PT_CHESS`, "sin uso desde la etapa 3" em `pet.h:132`), mas o ROADMAP ainda lista "Etapa 2: usar o disco de habilidade; xadrez no menu" como item aberto — fonte: `docs/battle/ROADMAP.md:115`.
- Entradas de ponto hoje: passos (1 por 1000, máx. 5/dia), vitória de rota `2 + diff/8` e líder `10 + diff/2`, ginásio `10 + diff/2`, abrir região 200, Quiz do Lazer — fonte: `pet.h:167-168`, `idle_battle.h`, `battle_gym.h:17`, `pet.cpp:476`, `docs/pesquisa/2026-12-02-dados-pokemon-e-moedas.md`.
- Economia medida: 48,9 / 67,3 / 102,6 pontos por dia (Kanto/Johto/Sinnoh, rota ligada 12 lutas/dia); com a rota apagada 26,4 / 32,4 / 47,7; teto desejado ~103, piso ~30 — fonte: `make -C test econ`, `docs/battle/FASE6-MAPA.md` seção 10.
- Preços da loja: doce 2, remédio 3, poções 5, ovo comum 10 / raro 30 / lendário 100, amuleto shiny 50, poção de evolução 100, pedra mega 150, menta 50, doce shiny 500; as 8 opções do Lazer custam 69 no total — fonte: `pet.h:95`, `docs/battle/LAZER.md:154`.
- Dados de Pokémon: o jogo usa do PokeAPI o nível de evolução por nível simples (326 de 484 espécies que evoluem) e constantes para item/troca/outros; naturezas são 5 manias de cuidado; genes são 3 (±10 %); treino 0 a 100; um ataque genérico de poder 60; o nível do bicho vem da idade, não de XP — fonte: `docs/pesquisa/2026-12-02-dados-pokemon-e-moedas.md`, `tools/gen_dex_modern.py:48-50`, `docs/battle/SPEC.md`.

## Decisões
### D1 - Fonte principal de moeda: as lutas
- Pergunta: de onde deve vir a maior parte dos pontos agora que o xadrez saiu (lutas; lutas + xadrez volta; várias fontes pequenas)?
- Decisão: das lutas (rota automática, "Lutar agora", trilha e ginásios).
- Por quê: o usuário já tinha dito que "agora temos que ganhar nas lutas"; já está medido e combina com o jogo ocioso.
- Descartado: xadrez voltando a pagar (jogo novo para refazer e equilibrar); várias fontes pequenas (mais regras para equilibrar e entender).

### D2 - Ritmo de compra: item grande em cerca de 1 semana
- Pergunta: quantos dias de jogo normal deve custar um item grande, como a pedra mega (150 pontos), sabendo que hoje leva 1,5 a 3 dias?
- Decisão: cerca de 1 semana.
- Por quê: o usuário escolheu a recomendada: itens grandes viram meta de semana sem travar o início.
- Descartado: 1 a 3 dias como hoje (itens raros deixam de ser especiais); semanas, só jogando muito (quem joga pouco nunca compra).

### D3 - Como chegar à 1 semana: subir os preços dos itens grandes, manter o ganho
- Pergunta: não feita.
- Decisão: manter o ganho de pontos (~30 a ~103 por dia, já medido) e subir os preços dos itens grandes até custarem ~1 semana (pedra mega, poção de evolução, amuleto shiny, doce shiny, ovos lendário). Os valores exatos saem da economia medida, no plano.
- Por quê: o ganho já está no teto de ~103 por dia; reduzi-lo mexeria em tudo (Lazer, itens de cuidado).
- Descartado: reduzir o ganho (afeta tudo e aperta o início).
- Decidido por: Claude, padrão (vete se errado)

### D4 - Itens novos na loja: vitaminas de treino, pedras/itens de evolução e itens de batalha
- Pergunta: que tipos de item novo a loja deve vender para mudar um Pokémon, além dos existentes (doce, remédio, poções, menta, pedra mega)? (multiSelect)
- Decisão: vitaminas de treino, pedras e itens de evolução, e itens de batalha. "Nenhum, só os que já existem" não foi escolhido.
- Por quê: o usuário escolheu as duas recomendadas e acrescentou os itens de batalha.
- Descartado: manter a loja só com os itens atuais.
- Observação: itens de batalha mexem no motor 3v3 e no equilíbrio já calibrado (D3 de FASE6-STATUS, SPEC.md); o detalhe de quais itens entra no plano.

### D5 - Profundidade dos dados de Pokémon: em camadas, em passos
- Pergunta: qual a profundidade dos dados reais (natureza, IVs, EVs, golpes, evolução) que o jogo deve seguir?
- Decisão: em camadas, em passos: primeiro evoluções reais e as 25 naturezas com efeito nos atributos, depois IVs/EVs de 6 atributos, e golpes por último.
- Por quê: o usuário escolheu a recomendada: cada passo é testável e a batalha/economia calibradas não quebram de uma vez.
- Descartado: fiel aos jogos de uma vez (reescreve o motor, recalibra tudo); só evolução e natureza (treino e genes seguem simples).

### D6 - Natureza real e mania de cuidado convivem
- Pergunta: as 25 naturezas dos jogos devem substituir as 5 manias de cuidado (NAT_*) ou conviver com elas?
- Decisão: conviver, como duas coisas separadas: a natureza real afeta os atributos de batalha; a mania continua afetando o cuidado.
- Por quê: o usuário escolheu a recomendada: nenhum save perde a mania e a menta ganha mais uma coisa para mudar.
- Descartado: substituir pelas 25 (migrar o save, inventar 25 efeitos de cuidado); só as 25 sem mania (cuidado perde personalidade).

### D7 - Condições de evolução: hora do dia e vínculo alto
- Pergunta: que condições reais de evolução, além do nível e da pedra (D4), devem valer? (multiSelect; as de fora seguem por nível fixo)
- Decisão: hora do dia (89 linhas no PokeAPI) e vínculo alto/amizade (20 linhas).
- Por quê: o usuário escolheu as duas recomendadas; o relógio e o vínculo (`bond`) já existem no jogo.
- Descartado: golpe conhecido (o jogo não tem golpes por espécie; só faria sentido na camada de golpes, bem depois); troca e casos únicos (sem amigos no jogo, seguem por nível fixo).
- Risco anotado: RTC sem hora (`pet.lastSeenEpoch == 0`) não pode decidir dia/noite; quem joga só à noite vê uma só das formas.

### D8 - Ramificação: o item ou a condição decide a forma
- Pergunta: quando uma espécie tem mais de um destino (76 espécies, como Eevee), como o jogo escolhe a forma?
- Decisão: pelo item ou condição que o jogador der (pedra, hora do dia, vínculo); sem gatilho, vai a forma padrão.
- Por quê: o usuário escolheu a recomendada: dá escolha real e reaproveita D4 e D7.
- Descartado: sorteio na hora de evoluir (sem controle); sempre a primeira forma como hoje.

### D9 - Efeito da natureza real: +10% / -10% como nos jogos
- Pergunta: quão forte deve ser o efeito da natureza real (D6) nos atributos de batalha?
- Decisão: +10% num atributo e -10% em outro (as 5 neutras sem efeito), como nos jogos.
- Por quê: o usuário escolheu a recomendada: valor conhecido e fácil de explicar.
- Descartado: ±5% (quase imperceptível); só bônus (foge dos jogos).
- Risco anotado: soma com os genes ±10%; checar de novo os ginásios (30–60% em 10 mil lutas) e a economia ao aplicar.

### D10 - Itens de batalha: os quatro tipos
- Pergunta: quais itens de batalha (D4) entram na loja? (multiSelect)
- Decisão: bagas de cura em luta, itens segurados de atributo, cura de status e itens de uso único na luta (X Attack etc.).
- Por quê: o usuário marcou todas, inclusive a não recomendada.
- Risco anotado: mexe no motor 3v3 calibrado; a rota automática não tem como escolher itens de uso único (precisa regra: gasto automático ou só em "Lutar agora"/ginásio); exige novo teste de equilíbrio. Entram em passos, junto de D5.

### D11 - Itens de uso único: só em "Lutar agora" e ginásio
- Pergunta: na rota automática, como os itens de uso único na luta (D10) são gastos?
- Decisão: só valem em "Lutar agora" e no ginásio; a rota automática não os usa.
- Por quê: o usuário escolheu a recomendada: o jogador decide quando gastar e a economia calibrada (30–103 pts/dia) não muda.
- Descartado: a rota gastar sozinha ao perder; liga/desliga automático (mais um menu).

### D12 - Ordem: recruta do nó selvagem antes de moedas e dados
- Pergunta: quando fazer a captura de recruta no nó selvagem (pendente, "isso não foi feito") em relação a este plano?
- Decisão: antes de tudo isto; fecha a Fase 6 passo 3, depois vêm os passos de moedas e dados.
- Por quê: o usuário escolheu a recomendada: é pequeno e já está no plano.
- Descartado: junto da camada 1 de dados; depois de tudo.
- Nota: o código já tem `teamRecruitWild` com testes, mas o usuário diz que a captura não foi feita; falta conferir na tela/jogo o que ele não está vendo (a verificar na sessão de implementação).

## Suposições (confirmar)
- A moeda do jogo é o ponto (`pet.earn`), e "moedas" do usuário é a mesma coisa — se estiver errado: existiria uma moeda nova a desenhar.
