# Menu de atividades: Rotas, Ginásios, Torneio, Lazer e a tela de status
Status: concluído · Início: 2026-12-02 · Sessões: 2026-12-02
Objetivo: o menu de atividades passa a girar em torno das batalhas: Rotas (lutas fáceis em todas as regiões), Ginásios (lutas difíceis, Pokémon mais fortes), Torneio (Copa de cada região contra a Elite Four, só depois de todos os ginásios da região, com item bom de prêmio) e um Lazer com mais opções e sem depender do xadrez; mais uma tela para ver os status e as habilidades do Pokémon, podendo trocar e escolher.
Por quê: "hoje tá sem graça e tá ligado com sistema de xadrez que não temos"; o Torneio de hoje (esportes) não tem luta.
Fora de escopo: 4 golpes como nos jogos; trocar o tipo do ataque; PvP; o resto da Fase 6 (condições de status como veneno e sono, mapa de rotas com nós, clima na luta, efeitos novos).
Combinado: 14 perguntas · ritmo normal · usuário prefere apagar código sem uso a deixá-lo dormindo

## Contexto
- O menu de atividades tem 5 linhas: Fazenda, Torneio, Ginásios, Jogos (Lazer) e Amigos — fonte: farm_ui.ino:100, 137-159.
- O Torneio de hoje é de esportes (corridas, saltos, pesos, escalada), "nada de peleas", e dá a pedra mega — fonte: sports.ino:1-7, i18n.cpp:702 (`S_HUB_SPORTS_HINT`).
- Já existe a Liga de cada região dentro de Ginásios: Elite Four (4) e campeão com times reais, aberta com as 8 insígnias, uma tentativa por dia; vencer dá ovo lendário e amuleto shiny — fonte: gyms.h:113, pet.cpp:834-847.
- As insígnias dão presentes: ovo raro com 2, 4 e 6 insígnias e ovo lendário com 8 — fonte: pet.cpp:825-829.
- Os Jogos (horta, pesca, mina, expedição) gastam pontos e usam a "sorte" do dia, que vem de ter jogado ou vencido no chess.com — fonte: fun.ino:1-7, pet.cpp:1146-1150, TamaPoke.ino:690-699.
- Cada espécie tem um único suporte e uma única passiva em `battle_data.h` (12 efeitos do MVP); não há lista de habilidades para escolher — fonte: EFFECTS.md, battle_data.h:1072-1094.
- Os pontos (moeda da loja e dos Jogos) "se ganan jugando al ajedrez"; as lutas também dão pontos (`earn(PT_REWARD)`) — fonte: pet.h:60-61, idle.ino:72.
- Itens da mochila incluem amuleto shiny, ovos (comum, raro, lendário, água, fóssil), pedra e fragmento mega, poções, frutas, menta; não existe ovo shiny — fonte: pet.h:62-75.
- Nível dos rivais de ginásio hoje: 12 + região×8 + ginásio (Kanto 12–19, Liga de Kanto 20–24; última região até ~88); líderes com genes e treino maiores conforme a dificuldade — fonte: gym.h:28-41, battle_gym.h:5.
- O pet cresce rápido: um Squirtle chega ao nível 16 com 3 dias de idade, 36 com 5 dias e depois +1 a cada 4 h (100 em ~2–3 semanas) — fonte: pet.cpp:596-617, pet.h:13-25.
- Já existe a ficha do pet (`renderCard`) com páginas de perfil, "Batalha" (treino de Atq/Vel/Def, peso, passos), medalhas e progresso — fonte: screens.ino:470-700.
- Com só 12 efeitos, muitas espécies vão ter 1 ou 2 opções de suporte e passiva até a Fase 6 trazer efeitos novos — fonte: EFFECTS.md (estimativa, não contada).
- Amigos = encontros com placas vizinhas e correio — fonte: farm_ui.ino:181, mail_ui.ino:35.
- Regra do fork: código novo em arquivos novos e o mínimo nos existentes, para seguir puxando o upstream — fonte: docs/battle/ROADMAP.md:20.

## Decisões
### D1 - Torneio no lugar de Amigos
- Pergunta: o Torneio (Copa com a Elite Four) entra no lugar de Amigos ou ao lado (6 linhas; no lugar com Amigos dentro de outra tela; no lugar com Amigos saindo do jogo)?
- Decisão: no lugar; Amigos sai do jogo.
- Por quê: o menu fica com 5 linhas, todas ligadas às batalhas.
- Descartado: 6 linhas (linhas mais baixas); Amigos escondido dentro de outra tela.

### D2 - Apagar o código de Amigos
- Pergunta: tirar Amigos só do menu (código dormindo) ou apagar o código de encontros e correio?
- Decisão: apagar o código (encontros, correio e o que depende deles, como o amigo que completa o time no ginásio, gyms.ino:207).
- Por quê: firmware mais leve, sem código morto.
- Descartado: só tirar do menu (código sem uso na placa).
- Ressalva: escolha do usuário apesar de contrariar a regra do fork de mexer o mínimo nos arquivos existentes (ROADMAP.md:20): cada atualização do upstream vai dar conflito em mail_ui.ino, link_ui.ino, friend_play.ino, link.cpp e nos pontos que os chamam.
- Mão única: depois de apagado e com o upstream divergindo, voltar custa recuperar pelo git e refazer as ligações.
- Revisar se: o upstream trouxer uma mudança grande em Amigos que o usuário queira.

### D3 - Torneio reaproveita a Liga que já existe
- Pergunta: não feita
- Decisão: a Copa de cada região usa os times da Liga em `gyms.h` (`LEAGUE`, Elite Four + campeão) e o estado que já existe (`leagueWon`, `leagueTry`, abertura com as 8 insígnias); sai de dentro de Ginásios e vira a linha Torneio, em modo Batalha 3v3.
- Por quê: o pedido ("Copa de cada região com a Elite Four, só depois de todos os ginásios") é o que a Liga já faz; muda só o lugar e o tipo de luta.
- Descartado: nenhuma alternativa sensata
- Decidido por: Claude, padrão (vete se errado)

### D4 - Formato da Copa: 5 seguidas sem curar
- Pergunta: as 5 lutas (4 da Elite Four + campeão) seguidas sem curar, seguidas curando, ou uma por dia?
- Decisão: 5 lutas seguidas; o dano passa de uma para a outra; perder uma recomeça a Copa no dia seguinte (uma tentativa por dia, como `leagueTry`).
- Por quê: é o desafio mais difícil e dá valor ao prêmio.
- Descartado: curando entre lutas (some a estratégia de poupar o time); uma por dia (perde o clima de Copa).
- Status: substituída por D21

### D5 - Prêmio da Copa: um aleatório por vitória
- Pergunta: que prêmios a Copa dá (ovo lendário, pedra mega, disco de habilidade rara, amuleto shiny)?
- Decisão: "todos eles de forma aleatória, menos o amuleto shiny, que só pode ganhar uma vez; na próxima vira ovo shiny, que vem garantido um Pokémon shiny". Lido como: cada vitória numa Copa dá 1 prêmio sorteado entre ovo lendário, pedra mega, disco de habilidade rara e amuleto shiny; quem já tem o amuleto recebe, no lugar dele, um ovo shiny (item novo, choca sempre shiny).
- Por quê: prêmio bom e com surpresa.
- Descartado: dar todos juntos; manter só ovo lendário + amuleto (como hoje, pet.cpp:842-847).

### D6 - A Copa pode ser vencida de novo
- Pergunta: não feita
- Decisão: depois de campeão, a Copa da região continua aberta (uma tentativa por dia) e cada nova vitória dá outro prêmio sorteado (D5). Hoje `winLeague` só premia a primeira vez (pet.cpp:843).
- Por quê: decorre de D5 ("na próxima vira ovo shiny").
- Descartado: nenhuma alternativa sensata
- Decidido por: Claude, padrão (vete se errado)

### D7 - Rotas: lutar agora e deixar rodando
- Pergunta: na tela de Rotas, o que se faz numa região (lutar agora e deixar rodando, só a rota automática, só lutas na hora)?
- Decisão: tocar numa região faz uma luta fácil na hora, com replay e gastando energia; o liga/desliga da rota automática (2 em 2 h, Fase 5) sai da lista de Ginásios e vem para esta tela.
- Por quê: junta tudo de rota num lugar.
- Descartado: só automática (nunca se vê uma luta de rota); só na hora (perde o progresso com a placa parada).

### D8 - Regras da luta na hora
- Pergunta: não feita
- Decisão: a luta na hora usa o mesmo nível de rival da rota (média do time + ajuste por `routeLv`, ver o registro do time inicial, D6) e o mesmo sorteio de treinadores por bioma; custa 10 de energia e precisa de `sportsBlocked() == nullptr`; dá os mesmos pontos e treino da rota automática e entra no teto de treino de +6 por dia; não tem teto de lutas além da energia; pode recrutar como a automática (mesmo teto de 3 por semana).
- Por quê: decorre de D7; um só conjunto de regras para rota.
- Descartado: nenhuma alternativa sensata
- Decidido por: Claude, padrão (vete se errado)

### D9 - Rotas só nas regiões liberadas
- Pergunta: nas Rotas, quais regiões ficam abertas para um jogador novo (só as liberadas, todas desde o início)?
- Decisão: só as já liberadas, como nos Ginásios (`unlockedRegions()`): começa em Kanto e abre a próxima conforme avança.
- Por quê: mantém a sensação de viagem e dá motivo para vencer ginásios.
- Descartado: todas abertas (perde a progressão por região).

### D10 - Ginásio só batalha; apagar os esportes
- Pergunta: com o Torneio de esportes saindo, o que acontece com as Provas esportivas dos Ginásios (só batalha e apagar esportes, só batalha com esportes dormindo, manter Provas)?
- Decisão: Ginásios passam a ser só luta 3v3; o código dos minijogos esportivos (Torneio e Provas) sai. `sport.h` (`Athlete`, `typeOf`, `evoStage`) fica, porque a batalha usa.
- Por quê: combina com apagar Amigos (D2) e deixa tudo girando em batalha.
- Descartado: esportes dormindo (código sem uso); manter Provas (o ginásio segue com algo que não é luta).
- Ressalva: substitui a decisão D6 de docs/battle/DECISIONS.md (Batalha convive com Provas) e aumenta o conflito com o upstream (sports.ino, gyms.ino).
- Mão única: como D2.
- Revisar se: o usuário sentir falta dos minijogos.

### D11 - Ginásio sempre acima do time
- Pergunta: como os Ginásios ficam mais difíceis (sempre acima do time, escada fixa mais íngreme, mesmos níveis com líderes mais fortes)?
- Decisão: nível do líder = média do time + 3 no 1º ginásio, subindo até + 10 no 8º; Copa (Elite Four e campeão) + 12 a + 15; nunca abaixo do nível de hoje (12 + região×8 + ginásio). Líderes mantêm genes e treino maiores (`leaderAthlete`).
- Por quê: continua difícil em qualquer fase; vencer depende de montar o time.
- Descartado: escada fixa (pet nível 100 atropela as primeiras regiões); mesmos níveis (fácil em poucos dias).

### D12 - Sorte do Lazer sorteada a cada dia
- Pergunta: a "sorte do dia" do Lazer (hoje vem do chess.com) vem de onde (lutas do dia, sorteada a cada dia, tirar)?
- Decisão: sorteada a cada dia (mesmo valor o dia todo, não muda ao reiniciar).
- Por quê: simples e independe do xadrez.
- Descartado: lutas do dia (sorte baixa em dia sem luta); tirar (perde a surpresa).

### D13 - Apagar o xadrez
- Pergunta: a sincronização diária com o chess.com (que dá pontos): apagar ou deixar dormindo?
- Decisão: apagar o código (chess.h/chess.cpp, sincronização em TamaPoke.ino:690-699, `chessDay`/`chessWinDay`, comandos `SYNC`/`LUCK`); os pontos passam a vir só das lutas e do resto do jogo.
- Por quê: segue D2 e D10 e tira uma conexão que o usuário não usa.
- Descartado: deixar dormindo (código e Wi-Fi sem uso).
- Mão única: como D2.
- Revisar se: a economia de pontos ficar curta sem o xadrez.

### D14 - Opções novas no Lazer: as quatro
- Pergunta: quais opções novas entram no Lazer além de horta, pesca, mina e expedição (Dojo de treino, Quem é esse Pokémon?, Cozinha, Zona Safari)?
- Decisão: todas: Dojo de treino (pontos → treino de um atributo de luta de um Pokémon escolhido), Quem é esse Pokémon? (silhueta + 4 nomes, acertar dá pontos), Cozinha (frutas e peixe viram uma receita com bônus na próxima luta), Zona Safari (encontro selvagem para pegar um Pokémon para a fazenda).
- Por quê: o Lazer "tá sem graça"; mais opções.
- Descartado: nenhuma.

### D15 - Limites das opções novas do Lazer
- Pergunta: não feita
- Decisão: as quatro custam pontos como as outras do Lazer, qualquer tipo pode fazer (sem a regra de tipo de `funOf`), e cada uma tem uma vez por dia. Dojo: +1 num atributo, entra no teto de treino de +6 por dia junto com as rotas. Quiz: 5 perguntas por rodada. Cozinha: o bônus vale só para a próxima luta (rota, ginásio ou Copa) e não acumula. Safari: uma tentativa por dia, espécie comum do bioma de uma região liberada, chance de captura sobe com a sorte do dia (D12); tem teto próprio e não gasta os 3 recrutas da semana; segue um por espécie e precisa de SD.
- Por quê: decorre de D14, D12 e da regra de um por espécie; evita que o Lazer vire fonte infinita de treino ou de Pokémon.
- Descartado: nenhuma alternativa sensata
- Decidido por: Claude, padrão (vete se errado)

### D16 - O que se troca: suporte e passiva
- Pergunta: o que o jogador pode trocar nas habilidades (suporte e passiva; também o tipo do ataque; 4 golpes como nos jogos)?
- Decisão: escolhe o suporte e a passiva entre os que a espécie aprende nos jogos (mapeados para os efeitos implementados); o disco de habilidade rara (D5) libera qualquer suporte ou passiva para aquele Pokémon. O ataque segue fixo (tipo principal, poder 60).
- Por quê: dá escolha sem mexer na fórmula da luta.
- Descartado: tipo do ataque (mexe no motor); 4 golpes (refaz motor, IA, dados e equilíbrio; desfaz D3 e D9 de docs/battle/DECISIONS.md).

### D17 - Tela de status: ficha do pet e cada um da fazenda
- Pergunta: onde fica a tela de status e habilidades, e para quais Pokémon (ficha do pet e cada um da fazenda, só na montagem do time, só o pet)?
- Decisão: a página "Batalha" da ficha do pet vira a tela de status e habilidades; tocar num Pokémon na Fazenda abre a mesma tela para ele.
- Por quê: dá para preparar o time inteiro.
- Descartado: só na montagem do time (não dá para olhar fora da luta); só o pet (2 dos 3 sem escolha).

### D18 - O que a tela mostra e onde guarda as escolhas
- Pergunta: não feita
- Decisão: mostra nível, tipos, os 6 atributos de luta calculados (HP, Atq, Def, AtqEsp, DefEsp, Vel, pela fórmula de SPEC.md), genes, treino, vínculo, o suporte e a passiva escolhidos com uma linha de efeito cada, e as opções para trocar. As escolhas ficam no save do pet (NVS) e no registro da fazenda (`PetRec` sobe de versão, com leitura das versões antigas como já é feito em pet.h:198-201); sem escolha = padrão da espécie.
- Por quê: decorre de D16 e D17.
- Descartado: nenhuma alternativa sensata
- Decidido por: Claude, padrão (vete se errado)
- Mão única: muda o formato do save e da fazenda no SD; a revisão do plano tem de cobrir a migração.
- Revisar se: a migração do `PetRec` falhar num cartão com fazenda antiga.

### D19 - Menu final
- Pergunta: não feita
- Decisão: 5 linhas: Fazenda, Rotas, Ginásios, Lazer, Torneio (Amigos sai, D1; o Torneio de esportes vira Rotas).
- Por quê: decorre de D1, D7 e D10; a Fazenda continua.
- Descartado: nenhuma alternativa sensata
- Decidido por: Claude, padrão (vete se errado)

### D20 - Ordem: lutas primeiro
- Pergunta: o que vem primeiro (lutas; status e habilidades; limpeza)?
- Decisão: 1) Rotas, Ginásios mais difíceis e Copa, junto com apagar Amigos e esportes e o menu novo; 2) status e habilidades (com o disco de habilidade); 3) Lazer novo e apagar o xadrez. O time inicial (outra sessão) vem antes de tudo.
- Por quê: destrava jogar e lutar logo.
- Descartado: status primeiro (lutas novas demoram mais); limpeza primeiro (primeira entrega sem nada novo).

### D21 - Copa curando entre lutas e rivais +6 a +9 (revisa D4 e a parte da Copa de D11, 2026-12-02)
- Fato novo: a simulação da etapa 1 (docs/battle/MENU.md, branch `claude/etapa1-menu-8a7269`) deu 0,0% de campeão em 36 combinações com 5 lutas sem curar e rivais +12 a +15; curando e com +6 a +9, ~25%.
- Pergunta: o que mudar (curar e baixar para +6/+9; sem curar com rivais bem mais fracos; curar e manter +12/+15)?
- Decisão: o time volta inteiro a cada luta da Copa e os rivais ficam de +6 a +9 níveis acima da média do time (Elite Four +6 a +8, campeão +9); o resto de D4 segue (5 seguidas, perder recomeça no dia seguinte).
- Por quê: continua difícil (~25% de campeão), mas possível para um time normal.
- Descartado: sem curar com rivais fracos (cada luta fica fácil); curar com +12/+15 (só time com treino no máximo vence).

## Riscos
- Apagar Amigos, esportes e xadrez (D2, D10, D13) aumenta muito o conflito com o upstream — sinal de alerta: um `git merge` do upstream com conflitos em sports.ino, gyms.ino, TamaPoke.ino, i18n.cpp.
- Sem o xadrez, os pontos vêm só das lutas e do Lazer; a loja pode ficar cara — sinal de alerta: menos de ~30 pontos por dia numa simulação de uma semana jogando normal.
- Ginásio sempre acima do time (D11) pode ficar impossível para um time mal montado — sinal de alerta: taxa de vitória abaixo de 30% na simulação com time de tipos variados.
- Até a Fase 6, muitas espécies terão 1 ou 2 opções de suporte e passiva, e a troca pode parecer vazia — sinal de alerta: contar no gerador quantas espécies têm só 1 opção.

## Em aberto
- Ligação com a sessão "time inicial": o botão de rota na lista de Ginásios muda para a tela de Rotas (D7) e o nível do ginásio passa a seguir o time (D11) · bloqueia: não · decidir quando: no plano da etapa 1 · depende de: o que a sessão "time inicial" entregar
- Animação e layout das telas novas (Rotas, Copa, status, Lazer novo) · bloqueia: não · decidir quando: na implementação, por capturas `SHOT` · depende de: usuário ver na placa

## Próximos passos
- Esperar o time inicial (sessão "time-inicial") ser revisado e integrado, para não mexerem ao mesmo tempo em `idle_battle.h`, `gyms.ino` e `i18n.*`.
- Etapa 1, numa sessão nova: plano em `docs/battle/MENU.md` com revisão independente; Rotas (lutar agora + rota automática), Ginásios só batalha e acima do time, Copa com 5 lutas seguidas e prêmio sorteado (ovo shiny novo); apagar Amigos e esportes; menu de 5 linhas; registrar em `docs/battle/DECISIONS.md` que D6 (Provas) foi substituída.
- Etapa 2: tela de status e habilidades (gerador com a lista de suportes e passivas por espécie, `PetRec` nova versão, disco de habilidade).
- Etapa 3: Lazer novo (Dojo, Quiz, Cozinha, Safari), sorte sorteada por dia, apagar o xadrez; simular a economia de pontos.
