# Integração da Batalha com os ginásios

- **Modo.** A ficha do ginásio ou da Liga começa em Provas. Toque na
  faixa dos modos para alternar entre Provas e Batalha. Com um amigo,
  a faixa mantém apenas as três provas.
- **Equipe e tentativa.** Selecione dois Pokémon da fazenda para
  acompanhar o pet ativo. Em Batalha, a confirmação registra a tentativa
  diária compartilhada com Provas e inicia o combate. Provas continua
  com a tela de escalação.
- **Combate.** `battle_gym.h` prepara o motor com os níveis, genes e
  treino dos atletas. A CPU usa o trio de `gyms.h`, os atributos de
  `leaderAthlete` e nível igual a 12 mais a dificuldade, limitado a 100.
  Vínculo de pelo menos 80 ativa o bônus de suporte do jogador.
- **Resultado.** `gyms_battle.ino` mostra os dois times, os Pokémon
  derrotados e o total de turnos. Na Liga, uma vitória intermediária
  segue para o próximo membro com a mesma equipe, restaurada para o
  combate seguinte, sem consumir outra tentativa.
- **Progresso.** Após o último resultado, os dois modos passam pelo
  mesmo fechamento para insígnias, Liga e efeitos em energia e humor.
  Uma vitória final em Batalha rende 10 pontos mais metade da dificuldade
  (divisão inteira) e tem 10% de chance de dar um ovo raro, sujeito ao
  limite de 999 no inventário. O treino ignora tentativas e prêmios.
