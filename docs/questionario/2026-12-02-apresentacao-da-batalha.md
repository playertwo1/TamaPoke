# Apresentação da batalha e XP
Status: concluído · Início: 2026-12-02 · Sessões: 2026-12-02
Objetivo: a batalha (rotas, ginásios, copa) mostrar o que acontece: fundos, animação de ataque, dano, efetividade, passivas, XP e comemoração de nível.
Por quê: depois de ver a luta do nó selvagem no simulador, o usuário listou: "podia colocar uns fundos para as lutas nas rotas e nas demais; não tem png de animação de ataque nos sprites; após cada luta não aparece quanto XP ganhou, quanto falta para passar de nível, nem comemoração; os ataques são falados mas não mostra o HP nem quanto de dano deu, se foi normal, superefetivo ou pouco efetivo; as skills passivas não informam que estão ativas".
Fora de escopo: (a definir)
Combinado: ritmo normal, uma pergunta por vez · nada delegado a Claude ainda

## Contexto
- O nível do bicho vem da idade (minutos de vida), não de XP — fonte: `docs/battle/SPEC.md`, `docs/pesquisa/2026-12-02-dados-pokemon-e-moedas.md`.
- O replay já mostra barras de HP por posto, o nome do golpe e o clima; não mostra número de dano nem texto de efetividade — fonte: captura `docs/battle/img/fase6-mapa/r02-selvagem-replay-003.png`, `gyms_battle.ino`.
- O recruta do nó selvagem aparece no resultado (commit 6c41e01).

## Decisões
### D1 - XP de verdade, ganho nas lutas
- Pergunta: para mostrar progresso depois de cada luta, o jogo ganha uma barra de nível pela idade, XP de verdade ou XP de enfeite?
- Decisão: criar XP de verdade, ganho nas lutas.
- Por quê: o usuário escolheu a opção não recomendada: quer a sensação dos jogos, com XP, "falta X para o próximo nível" e comemoração ao subir.
- Descartado: barra só pela idade (não muda a regra); XP de enfeite somado à idade.
- Escolha do usuário apesar de: reescreve o nível, a calibração das lutas (ginásios 30–60 %, economia 30–103 pts/dia) e o save.
- Mão única: sim (nível e save). Revisar se: a calibração de ginásios sair do intervalo ou o save antigo não migrar.

### D2 - XP vira o nível; os saves ficam no nível de hoje
- Pergunta: com XP de verdade (D1), o que acontece com a idade e com os níveis dos saves existentes?
- Decisão: o XP passa a ser a única fonte de nível; a idade deixa de dar nível; cada save mantém o nível que tem hoje (convertido para o XP mínimo desse nível) e passa a subir só por XP.
- Por quê: o usuário escolheu a recomendada: ninguém perde nível e segue a regra dos jogos.
- Descartado: XP e idade somando (duas regras de nível); XP só para recrutas (o parceiro não ganharia XP).
- Mão única: sim. Revisar se: cuidar do bicho (idade) fizer falta como ganho de nível.

### D3 - 3 curvas de XP por raridade
- Pergunta: qual curva de XP o jogo usa?
- Decisão: 3 curvas simples (rápida, média, lenta) escolhidas pela raridade que já existe (`R_COMUN..R_LENDARIO`, `dex.h`).
- Por quê: o usuário escolheu o meio-termo: comuns sobem rápido, lendários devagar, sem as 6 tabelas dos jogos.
- Descartado: uma curva só para todos; as 6 curvas dos jogos por espécie.
- Nota: o mapeamento raridade → curva e as fórmulas saem no plano.

### D4 - XP por luta: pelo nível do rival, bônus em ginásio e líder
- Pergunta: quanto XP cada tipo de luta dá ao parceiro?
- Decisão: o XP cresce com o nível do rival; líder, ginásio e copa pagam bônus; derrota dá pouco ou nada. Os números saem no plano.
- Por quê: o usuário escolheu a recomendada: combina com os nós da trilha e evita farmar rota fácil.
- Descartado: valor fixo por vitória; XP dividido entre os 3 do time.
- Nota: a primeira versão dizia "só o parceiro (time[0]) ganha XP"; o usuário corrigiu (veja D10).

### D10 - O XP é dividido entre os 3 Pokémon que lutam (revisa D4 e D2)
- Pergunta: não feita; correção do usuário: "o xp é dividido pelos 3 pokemons que vão lutar, não só 1".
- Decisão: o XP de cada luta é dividido entre os 3 Pokémon do time que lutam; cada um tem seu XP e seu nível.
- Por quê: o usuário corrigiu a nota de D4 (que dizia só o parceiro).
- Invalida/ajusta: D2 (a conversão dos saves vale para os 3 do time, não só o parceiro) e D9 (o resultado mostra XP, barra e comemoração de cada um dos 3).
- Mão única: sim (o save passa a guardar XP por Pokémon do time). Revisar se: o save antigo não migrar.

### D5 - O que aparece a cada golpe: os quatro
- Pergunta: o que deve aparecer na tela a cada golpe? (multiSelect)
- Decisão: número do dano sobre o alvo, texto de efetividade (super efetivo / pouco efetivo / sem efeito), HP em número (atual/máx) sob a barra, e aviso de crítico e erro.
- Por quê: o usuário marcou todas.
- Risco anotado: o replay roda a ~9 fps no simulador; texto e números extras por golpe devem caber sem piorar isso. O motor precisa guardar dano, efetividade, crítico e erro no log (hoje o log tem só o necessário).

### D6 - Passivas: faixa com o nome quando dispara
- Pergunta: como avisar que uma habilidade passiva está ativa?
- Decisão: faixa curta com o nome da passiva e de quem a tem, no momento em que ela age.
- Por quê: o usuário escolheu a recomendada: mostra o efeito só quando importa, sem poluir a tela.
- Descartado: selinho fixo; os dois juntos.
- Nota: o log já tem eventos de Intimidar e Contágio (`BE_INTIMIDATE`); as demais passivas precisam de evento no log.

### D7 - Fundos: um por região/bioma, desenhado em código
- Pergunta: como devem ser os fundos das lutas?
- Decisão: um fundo por bioma da rota e uma arena para ginásio/copa, desenhados em código (gradiente e formas simples), sem arquivos novos na SD.
- Por quê: o usuário escolheu a recomendada: leve e sem criar imagens.
- Descartado: imagens pintadas na SD; só cor por tipo do Pokémon.

### D8 - Animação de ataque: Attack no atacante, Hurt no alvo
- Pergunta: como a animação de ataque aparece no replay?
- Decisão: o atacante faz a animação Attack e quem apanha faz Hurt, com sprites animados e um clarão da cor do tipo.
- Por quê: o usuário escolheu a recomendada. Fato: `tools/pack_pmd.py` já empacota Attack (id 6) e Hurt (id 5) nos `/mons/pNNN.bin`; a batalha hoje só usa a miniatura parada.
- Descartado: só mover/tremer a miniatura; só efeito de golpe desenhado em código.
- Risco anotado: leitura da SD e desenho por quadro; o replay roda a ~9 fps no simulador e os 6 sprites de uma luta não cabem todos animados ao mesmo tempo sem cuidado de memória.

### D9 - Resultado da luta: XP, barra, comemoração, atributos e evolução
- Pergunta: o que a tela de resultado mostra sobre XP e nível? (multiSelect)
- Decisão: XP ganho e barra até o próximo nível; comemoração ao subir (faixa, confete, sprite saltando, reaproveitando a celebração de recruta); o que mudou nos atributos; evolução na hora ao atingir o nível de evolução.
- Por quê: o usuário marcou as quatro.
- Risco anotado: a evolução passa a depender do nível por XP (D2) e se cruza com as decisões de evolução do outro questionário (D7/D8 de `2026-12-02-moedas-e-dados-pokemon.md`).

### D11 - Divisão do XP: igual para os 3, mesmo quem caiu
- Pergunta: como o XP da luta é dividido entre os 3 Pokémon do time?
- Decisão: um terço para cada um, inclusive quem caiu na luta.
- Por quê: o usuário escolheu a recomendada: simples de explicar e de mostrar.
- Descartado: mais para quem derrotou ou aguentou mais; menos para quem não entrou em campo.

### D12 - Evolução só pelo nível por XP
- Pergunta: com o XP como única fonte de nível (D2), o que segura a evolução?
- Decisão: só o nível por XP (mais as condições de hora, vínculo e item do outro questionário); a regra atual de 3/5/7 dias de idade e o desconto por descuido saem.
- Por quê: o usuário escolheu a recomendada: coerente com "XP vira o nível" e com os jogos.
- Descartado: nível e idade mínima juntos; idade só na 1ª evolução.
- Efeito: mexe no núcleo do bichinho (`levelOf`, `evoAgeNeeded`, `lvFloor`, granja na SD, backup, NVS). Quem fica na granja sem lutar não sobe de nível (sem XP).

## Em aberto
- Ordem de implementação entre as seis frentes e se entra antes ou depois dos passos de moedas e dados.
- Fundos, animação de ataque, dano/efetividade e passivas na tela: ainda sem perguntas.
