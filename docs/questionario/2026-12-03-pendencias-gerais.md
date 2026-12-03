# Pendências gerais do TamaPoke
Status: em andamento · Início: 2026-12-03 · Sessões: 2026-12-03
Objetivo: um jogo estilo tamagotchi com batalhas idle, com profundidade (escolher ataque e passiva faz diferença), Pokémon que lutam com inteligência, coleção e evolução numa grande fazenda, ginásios e torneios difíceis e emocionantes que pedem estratégia, e itens que fazem diferença. Para o próprio usuário jogar.
Por quê: "um jogo estilo tomagochi e batalhas idle onde tenha uma certa profundidade onde escolher o ataque a pasiva e outras coisas facam diferenca na luta, que os pokemons lutando tenham uma inteligecia na luta nao so ataque sem pensar, que podemos colecionar e evoluir os pokemons criando uma grande fazenda, que tenha lutas divertidas e dificies no caso de ginasio e torneio para se tonar emocionante e ter que pensar em uma estrategia para vencer, que os items tambem facam diferenca"
Combinado: umas 25 perguntas, talvez em duas sessões · ritmo normal · uma pergunta por vez (pedido do usuário)

## Contexto
- Nada do trabalho recente foi commitado nem enviado (branch `square`; mudanças só locais) — fonte: git status da sessão
- Tudo foi verificado só em testes no PC (625), simulador e compilação do firmware (73% da flash); nada na placa — fonte: sessão
- Arte do XP do Codex ligada ao jogo (resultado da Rota, nível na tela principal, evolução); 3 banners idênticos e outros defeitos medidos — fonte: docs/arte/xp/, xp_art.ino
- Fundos das lutas: prompt para o Codex entregue, arte ainda não existe — fonte: sessão
- 322 evoluções por nível batem com o PokeAPI; 110 evoluções que não são por nível usam nível de reserva — fonte: tools/audit_evo_levels.py
- Kanto: volta 1 = 1v1, volta 2 = 2v2, depois 3v3, com 1 ovo comum garantido ao vencer o líder das duas primeiras — fonte: idle_battle.h idleTrailSize

## Decisões
### D1 - Quais pontos da visão estão mais fracos
- Pergunta: dos pontos descritos (inteligência na luta, escolhas que pesam, ginásio/torneio difíceis, itens que fazem diferença), qual está mais fraco hoje?
- Decisão: "todas elas precisam ser refinadas" — nenhuma está pronta.
- Por quê: o usuário ainda não sente a profundidade que descreveu.
- Descartado: apontar só um ponto fraco.

### D2 - Por qual ponto começar
- Pergunta: como as quatro precisam de refino, por qual começamos?
- Decisão: "Escolhas que pesam" primeiro (golpe e passiva que mudam o resultado da luta).
- Por quê: é a base das outras três (inteligência, desafios e itens dependem de haver escolhas ricas).
- Descartado: começar por inteligência na luta, por ginásio/torneio ou por itens.

### D3 - Como o ataque é escolhido
- Pergunta: hoje o jogador escolhe só suporte e passiva e o ataque sai do tipo e dos atributos; como deve ser a escolha de ataque?
- Decisão: 4 golpes por Pokémon; cada um leva até 4 golpes reais da espécie (tipo, poder, efeito) e o motor escolhe o melhor a cada turno.
- Por quê: dá a profundidade que o usuário descreveu e deixa a inteligência da luta aparecer.
- Descartado: 1 golpe principal escolhido (menos estratégia); estilo por categoria (menos identidade); ataque automático como hoje (não atende o "escolher o ataque").
- Mão única: muda o formato da ficha do Pokémon (PetRec, arquivos da granja) e o motor de batalha, com migração de saves.
- Revisar se: a lista de golpes por espécie (1025) ficar grande demais para a flash ou a tela de montar golpes ficar pesada para usar.

### D4 - De onde vêm os golpes
- Pergunta: de onde vêm os 4 golpes de cada Pokémon e como o jogador os escolhe?
- Decisão: dos jogos, por nível: cada espécie aprende golpes reais por nível (dados do PokeAPI) e o jogador monta 4 entre os já aprendidos.
- Por quê: dá sensação de crescer e usa dados confiáveis.
- Descartado: lista curta por tipo (perde a identidade da espécie); mistura das duas (duas regras para manter).

### D5 - Quantos golpes e o que cada um faz
- Pergunta: quantos golpes diferentes o jogo deve ter e quanto cada um faz de diferente?
- Decisão: uns 150, com efeito: lista escolhida de ~150 golpes, cada um com tipo, categoria, poder, precisão e efeito (queimar, curar, subir atributo). As espécies só usam os que estão na lista.
- Por quê: cada golpe muda a luta e cabe na flash.
- Descartado: todos os ~900 só com dano (golpes de status perdem o sentido, mais dados); uns 40 simples (pouca identidade).

### D6 - O que a inteligência da luta decide
- Pergunta: quais decisões os Pokémon devem tomar sozinhos a cada turno com os 4 golpes?
- Decisão: os 3 primeiros: (1) golpe pela eficácia e dano esperado, (2) alvo certo (derrubar o mais fraco, o mais perigoso ou quem tem suporte forte), (3) preparo na hora certa. E mais: "tem golpe que não dá dano mas vai beneficiar a equipe como recuperar hp, ou aumentar agilidade, ataque, ou dar debuf na outra equipe, tem que pensar nisso também".
- Por quê: o usuário quer que os Pokémon "pensem" e que golpes de apoio e de debuff sejam parte da estratégia.
- Descartado: guardar golpe forte com recarga (fica fora da primeira versão).

### D7 - O suporte vira golpes de status
- Pergunta: com os 4 golpes, o que acontece com o slot de suporte que existe hoje?
- Decisão: o suporte vira golpes de status; os 4 golpes misturam dano e apoio/debuff (curar, subir atributo, queimar, clima, proteger) e o slot de suporte separado deixa de existir.
- Por quê: unifica tudo como nos jogos e atende o pedido de golpes que beneficiam a equipe ou enfraquecem o rival.
- Descartado: suporte separado com 4 golpes de dano (escolha dividida); suporte + 4 golpes com status (dois lugares para apoio, confuso).
- Mão única: reescreve o motor de batalha (battle.h, battle_status.h) e o formato do save (supportSel); os 12 efeitos atuais precisam virar golpes.
- Revisar se: migrar os saves ou o equilíbrio dos ginásios quebrar de um jeito que não dá para corrigir com ajuste de números.

### D8 - Outras escolhas que pesam na luta
- Pergunta: além de golpes e passiva, que outras escolhas do jogador devem pesar na luta?
- Decisão: todas as quatro: item segurado, formação do time, natureza e treino, ordem e posição.
- Por quê: o usuário quer profundidade em todas as frentes de escolha.
- Descartado: nenhuma.

### D9 - Ordem e posição
- Pergunta: hoje os 3 de cada lado lutam ao mesmo tempo; como a ordem e a posição devem funcionar?
- Decisão: frente e trás: 2 na frente e 1 atrás; quem está atrás recebe menos ataques físicos e age como apoio; quem está na frente recebe o grosso. Os 3 continuam lutando juntos.
- Por quê: mantém o modelo de 3 contra 3 simultâneo e já vira estratégia.
- Descartado: fila de um por vez (reescreve motor e replays); prioridade escolhida (efeito menor).

### D10 - O que torna ginásio e torneio difíceis
- Pergunta: o que deve tornar o ginásio e o torneio difíceis e emocionantes, e não só mais fortes?
- Decisão: rivais com estratégia própria: cada líder monta um time completo (4 golpes, passiva, item, posição) com um plano reconhecível (chuva, veneno, ataque veloz); o jogador lê o time e monta o seu contra ele.
- Por quê: cria a estratégia que o usuário pediu.
- Descartado: só nível e atributos maiores (vence quem treina mais, sem pensar); chefes com fases e golpes únicos (mais difícil de fazer e equilibrar).

### D11 - Como os times dos 117 líderes são feitos
- Pergunta: existem 117 líderes (9 regiões × 8 ginásios, 4 da elite e 1 campeão); como os times com estratégia própria devem ser feitos?
- Decisão: por regra + retoque: um gerador monta cada time a partir do tipo e do tema do líder, e os campeões e a elite (45 times) são retocados à mão.
- Por quê: dá estratégia em todos sem montar 117 à mão.
- Descartado: todos à mão (muito trabalho e revisão); só gerados (times parecidos, elite perde brilho).

### D12 - Tipos super/pouco efetivos pesam na luta
- Pergunta: não feita; o usuário acrescentou: "tem que levar em conta também os tipos de pokemon que são super efetivos, pouco efetivos etc dependendo do tipo do pokemon".
- Decisão: a efetividade de tipo vale por golpe: o tipo do golpe contra os dois tipos do defensor (super efetivo, pouco efetivo, sem efeito), mais o bônus de tipo igual (STAB), e entra na escolha do golpe e do alvo pela IA (D6) e nos times dos líderes (D10, D11).
- Por quê: o usuário quer que o tipo do Pokémon decida a luta e que a escolha do golpe e do time importe.
- Descartado: nenhuma.
- Decidido por: o usuário (pedido na conversa); só a forma de aplicar vem de Claude.

### D13 - Como a efetividade aparece para o jogador
- Pergunta: hoje a efetividade só usa o tipo principal do atacante e quase não aparece na tela; como o jogador deve vê-la e usá-la?
- Decisão: mensagem + dica no time: na luta aparece "super efetivo!" / "pouco efetivo" e, antes de lutar, a tela do time mostra a vantagem de cada um contra o rival.
- Por quê: ensina o jogador e faz montar o time contra o líder.
- Descartado: só mensagem na luta; descobrir sozinho (risco de frustração).

### D14 - Que itens mexem na luta
- Pergunta: quais tipos de item devem mexer de verdade na luta?
- Decisão: itens segurados variados (1 slot, efeito claro: sobreviver com 1 de HP, reforçar um tipo, curar sozinho, reduzir um tipo de dano) e bagas de uso único (cura, tirar status, reduzir golpe super efetivo).
- Por quê: dá escolha real a cada Pokémon e peso na estratégia.
- Descartado (fora da primeira versão): itens de campo e clima; itens de pontos e treino como parte da luta (continuam só na loja).

### D15 - Como se consegue itens segurados e bagas
- Pergunta: como o jogador consegue os itens segurados e as bagas?
- Decisão: loja + prêmio de líder: os comuns se compram com pontos na loja; cada ginásio, elite e campeão dá um item raro único na primeira vitória.
- Por quê: dá meta e emoção às lutas grandes.
- Descartado: só loja (sem motivo extra para vencer líderes); loja + sorteio nas Rotas (sorte pesa mais que estratégia).

### D16 - Evoluções sem nível real (troca, item segurado, golpe, lugar)
- Pergunta: 110 evoluções usam um nível de reserva (25, 30 ou 40) que não existe nos jogos; o que fazer?
- Decisão: nível de reserva por tipo (a escolha do usuário; os números exatos ficam para a D17).
- Por quê: quase nenhum trabalho e mantém tudo por nível.
- Descartado: itens de evolução (recomendado por Claude; ~20 itens novos); deixar 25/30/40 como está.
- Ressalva: escolha do usuário contra a recomendação de Claude: continua sendo uma simplificação fora dos jogos.

### D17 - Níveis de reserva
- Pergunta: quais níveis de reserva usar para essas 110 evoluções?
- Decisão: pela fase da evolução: 1ª evolução no nível 20 e 2ª no 36, qualquer que seja a condição.
- Por quê: bate com o que o usuário disse (segundas formas em torno de 16 a 25, finais mais acima) e é fácil de lembrar.
- Descartado: por tipo de condição (troca 36, troca com item 40, golpe 32, lugar 32); números ditos pelo usuário por espécie.

### D18 - Defeitos na fazenda e na coleção
- Pergunta: o que na fazenda hoje não está do jeito que você imagina uma "grande fazenda"?
- Decisão: nenhum defeito encontrado até agora; o usuário aceita recomendações de Claude para pensar.
- Por quê: "acho que esta não achei nenhum defeito por enquanto nisso, mas se tiver alguma recomendação me fala que eu penso"
- Descartado: nenhuma.

### D19 - Criação na fazenda
- Pergunta: para a fazenda ficar mais viva, qual ideia considerar (criação com genes, fazenda que produz, deixar como está)?
- Decisão: criação com genes: dois Pokémon da fazenda geram um ovo que herda genes e natureza.
- Por quê: aproveita genes e naturezas já feitos e dá motivo para colecionar e treinar.
- Descartado: fazenda que produz itens por dia; deixar como está.

### D20 - Como a criação começa
- Pergunta: como a criação começa e quanto custa?
- Decisão: o jogador escolhe o par na fazenda; os dois ficam um tempo juntos (por exemplo 12 horas) e geram 1 ovo; limite de 1 ovo por dia por par.
- Por quê: dá estratégia na escolha dos pais e evita encher a fazenda.
- Descartado: automática (sem escolha dos pais); paga com pontos (vira só mais um item de loja).

### D21 - O que o ovo herda (detalhe)
- Pergunta: não feita.
- Decisão: a espécie do ovo é a forma básica de um dos pais (sorteio); herda a natureza de um dos pais e 3 dos 6 genes (os outros 3 são sorteados). Os 12 horas e o limite diário vêm da D20.
- Por quê: detalhe técnico reversível que decorre da D19 e D20.
- Descartado: nenhuma alternativa sensata.
- Decidido por: Claude, padrão (vete se errado)

### D22 - Ordem de construção
- Pergunta: em que ordem construir para já sentir ganho no meio do caminho?
- Decisão: motor primeiro: 1) golpes e efetividade de tipo no motor; 2) posição frente e trás; 3) itens segurados e bagas; 4) times dos líderes; 5) criação.
- Por quê: cada passo já melhora a luta e as outras partes dependem dele.
- Descartado: itens e criação primeiro (teriam que ser refeitos quando os golpes chegarem); um pouco de cada (mais retrabalho entre as partes).

### D23 - Commit, merge, push e roadmap
- Pergunta: nada do trabalho recente foi commitado nem enviado; o que fazer antes de começar o motor novo?
- Decisão: "faça commit merge e push e acrescente ao roadmap com a skill roadmap um plano estruturado e bem fatiado" — commitar em blocos, integrar na `mods` (branch principal), dar push, e escrever o plano das decisões deste questionário com a skill `roadmap`.
- Por quê: proteger o trabalho e já deixar o plano do motor novo escrito.
- Descartado: commit sem push; esperar.
- Mão única: o push publica o trabalho no remoto.
- Revisar se: o teste na placa mostrar um problema grave no que foi enviado.

### D24 - Idiomas do jogo
- Pergunta: os nomes dos golpes devem aparecer nos 8 idiomas do jogo ou só em inglês?
- Decisão: "só em inglês e português, retire tudo de todos os outros idiomas, faça uma limpa, não vamos usar eles" — o jogo passa a ter só inglês e português; chinês, espanhol, francês, alemão, italiano, japonês e coreano saem do código, dos dados e da fonte chinesa.
- Por quê: o usuário não vai usar os outros idiomas; menos texto para traduzir (inclusive os ~150 golpes novos) e menos flash.
- Descartado: manter os 9 idiomas; traduzir os golpes em todos.
- Mão única: apaga as traduções do código (o histórico do git guarda), muda a numeração dos idiomas no save (nova chave "lang3" com migração).
- Revisar se: o usuário quiser outro idioma de volta (as traduções antigas ficam no histórico do git).

## Em aberto
- Tudo o que ainda não foi perguntado: prioridades, commit/push, teste na placa, arte, evoluções, profundidade da luta, itens, fazenda, idiomas e docs.
