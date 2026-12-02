# Fase 6 — Profundidade das batalhas
Status: concluído · Início: 2026-12-02 · Sessões: 2026-12-02
Objetivo: as batalhas 3v3 ganham efeitos novos, clima real, status (veneno, sono…) e um mapa de rotas com nós.
Por quê: é o próximo item do roadmap (docs/battle/ROADMAP.md, Fase 6); a tela de habilidades da etapa 2 está quase vazia sem efeitos novos.
Fora de escopo: ver a seção "Fora de escopo"
Combinado: umas 8 a 12 perguntas · ritmo normal · usuário prefere apagar código sem uso a deixá-lo dormindo

## Contexto
- 57% das espécies (582 de 1025) têm só 1 opção de suporte; só 8 têm mais de uma passiva sem o disco — fonte: relatório da etapa 2, docs/battle/STATUS.md.
- 12 efeitos do MVP; banco de ideias com Wish, Heal Bell, Aqua Ring, Friend Guard, Wide Guard, Lightning Rod, Taunt, Encore, Instruct, Baton Pass, Ally Switch, Destiny Bond, Transform, Trace, Drizzle/Drought/Sand Stream/Snow Warning, terrenos, Pickup/Honey Gather — fonte: docs/battle/EFFECTS.md:44-82.
- O clima real já é baixado (Open-Meteo) de hora em hora com USB e a cada 3 h com bateria: `WX_CLEAR, WX_CLOUDY, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM`; sem dados há 4 h, fica "normal" — fonte: weather.h:10-15.
- Log de batalha: eventos de 4 bytes, até 511 por luta; a maior luta simulada usou 134 — fonte: docs/battle/SPEC.md, ROADMAP.md Fase 2.
- Lutas offline (rota automática) são recalculadas no boot pelo RTC, sem a placa saber o clima daquela hora — fonte: docs/battle/IDLE.md.

## Decisões
### D1 - Frentes da Fase 6: as quatro
- Pergunta: quais frentes entram agora (efeitos novos, clima real, status, mapa de rotas com nós)?
- Decisão: todas: efeitos novos, clima real na luta, status (veneno, sono…) e mapa de rotas com nós.
- Por quê: profundidade completa da luta e da exploração.
- Descartado: nenhuma.

### D2 - Ordem: efeitos e clima, depois status, depois mapa
- Pergunta: em que ordem entram as quatro frentes (efeitos+clima → status → mapa; mapa primeiro; status primeiro)?
- Decisão: 1) efeitos novos e clima real; 2) status no motor; 3) mapa de rotas com nós.
- Por quê: cada passo usa o anterior (o mapa pode ter nós de clima e de status) e os efeitos dão opções à tela de habilidades já.
- Descartado: mapa primeiro (nasce sem clima nem status); status primeiro (começa pela parte mais cara).

### D3 - Efeitos novos: uns 12, dobrando os de hoje
- Pergunta: quantos efeitos novos entram no 1º passo (uns 12; uns 6; todo o banco de ~25)?
- Decisão: uns 12 novos, escolhidos pelos golpes e habilidades que mais espécies aprendem nos jogos, com meta de a maioria das espécies ter 2 ou mais opções de suporte.
- Por quê: resolve a troca vazia da tela de habilidades sem estourar a memória.
- Descartado: uns 6 (muitas espécies seguem com 1 opção); todo o banco (mais risco de desequilíbrio e mais trabalho).
- Decisão minha: a lista exata dos 12 sai da contagem nos dados (dex_data) na implementação, e vai para aprovação no plano antes do código.

### D4 - Clima real vale em toda luta
- Pergunta: como o clima real entra nas lutas (em toda luta; só nas ao vivo; bônus leve sem penalidade)?
- Decisão: o clima da hora vale em toda luta: chuva fortalece Água e enfraquece Fogo, sol o contrário, neve ajuda Gelo, tempestade ajuda Elétrico. A rota automática offline usa o último clima conhecido.
- Por quê: dá motivo para olhar o tempo lá fora; é o clima dos jogos.
- Descartado: só ao vivo (fica fora do grosso das lutas); bônus leve sem penalidade (perde a sensação de clima de verdade).
- Decisões minhas: nublado e neblina não mudam nada; céu limpo só conta como sol de dia (à noite é neutro); habilidade de clima (Drizzle, Drought…) troca o clima só naquela luta, como nos jogos; sem dados há 4 h, a luta é sem clima (regra que já existe em weather.h).

### D5 - Status: os 5 clássicos
- Pergunta: quais status entram no motor (os 5 clássicos; só veneno/queimadura/paralisia; os 5 + confusão)?
- Decisão: veneno, queimadura, paralisia, sono e congelamento, como nos jogos.
- Por quê: cobre os golpes mais comuns e cada um tem uma ícone clara.
- Descartado: só 3 (perde sono e gelo, que dão viradas); 5 + confusão (mais um caso no replay e mais sorte).
- Decisões minhas: o status acaba com a luta (rota e Copa já curam entre lutas); a IA do rival usa golpes de status pelas mesmas regras do jogador; cada status vira evento no log de 4 bytes, para o replay mostrar.

### D6 - Mapa: trilha por região, a rota avança sozinha
- Pergunta: como o mapa de nós funciona nas Rotas (trilha que avança sozinha; bifurcações para escolher; só visual)?
- Decisão: cada região vira uma trilha de uns 10 nós; a rota automática e o "Lutar agora" andam um nó por vez, e o nó decide o que acontece: treinador (luta), item, encontro selvagem (pode recrutar) e líder no fim.
- Por quê: mantém o jogo ocioso, que é o jeito das Rotas hoje.
- Descartado: bifurcações (trava a rota automática até o usuário abrir a tela); só visual (perde os nós de item e selvagem).

### D7 - Venceu o líder: a trilha recomeça mais difícil
- Pergunta: ao vencer o líder no fim da trilha, o que acontece (recomeça mais difícil; vai para a próxima região; recomeça igual)?
- Decisão: ganha um prêmio (pontos e item) e a trilha volta ao nó 1 com rivais +1 nível, como o rotaLv de hoje sobe.
- Por quê: a rota nunca acaba e acompanha o time.
- Descartado: passar para a próxima região (a última precisaria de outra regra); recomeçar igual (o líder vira só mais uma luta).

### D8 - Perdeu num nó: volta ao início da trilha
- Pergunta: ao perder a luta de um nó (treinador ou líder), o que acontece (fica no nó; volta um nó; volta ao início)?
- Decisão: a trilha recomeça do nó 1, estilo roguelike. A regra de hoje do nível continua (−1 após derrota), então o recomeço é um pouco mais fácil.
- Por quê: máxima tensão; escolha do usuário em vez da recomendada (ficar no nó).
- Descartado: ficar no nó (pouca tensão); voltar um nó (meio-termo).
- Risco aceito: um time fraco pode nunca ver o líder; mitigado pelo nível −1 a cada derrota. A simulação do plano mede quantas lutas, em média, levam ao líder.

### D9 - Só o nó selvagem recruta
- Pergunta: o nó de encontro selvagem vira a forma de recrutar (só ele; os dois juntos; selvagem só dá pontos e itens)?
- Decisão: a chance de 8% por vitória sai; no nó selvagem o time luta contra Pokémon do bioma e, se vencer, um deles entra no time. O teto de 3 por semana continua.
- Por quê: o nó ganha sentido e o recruta fica previsível.
- Descartado: os dois juntos (o nó perde o papel); selvagem só dá pontos (vira quase um treinador).
- Decisões minhas: a luta selvagem é 3v3 contra 3 selvagens do bioma (o motor é só 3v3) e quem entra é o mais forte dos três; acima do teto semanal, a vitória dá pontos em vez do recruta.

### Decisões minhas sobre o mapa (D6 a D9)
- Trilha de 10 nós sorteada com a semente da trilha: 6 treinadores, 1 item, 2 selvagens, 1 líder (sempre o último). Proporção a conferir na simulação.
- O nó de item dá um item do sorteio de prêmios que já existe (sem item novo) e não gasta energia.
- A rota automática offline anda pela trilha igual à ligada (cada luta = um nó; o item não conta como luta).
- O progresso da trilha (nó atual, semente) entra no blob da rota em NVS com versão nova; a leitura do formato antigo começa no nó 1.
- O mapa só existe nas Rotas; Ginásios e Copa ficam como estão.

## Fora de escopo
- Confusão, atração e outros status temporários (D5).
- Terrenos, Transform, Trace e o resto do banco de ideias além dos 12 efeitos (D3).
- Bifurcações e escolha de caminho no mapa (D6).
- Mapa nos Ginásios e na Copa.

## Em aberto
- A lista exata dos 12 efeitos (sai da contagem nos dados; aprovação no plano).
- Proporção dos nós e prêmio do líder: confirmar na simulação de economia (meta: não passar de ~103 pontos/dia nem cair abaixo de ~30).

## Próximos passos
- Confirmado em 2026-12-02: implementar numa sessão nova, um passo por vez (D2). Passo 1 = efeitos e clima: plano primeiro, com a lista dos 12 efeitos para aprovação antes do código.
