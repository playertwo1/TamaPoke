# Integração da Batalha com os ginásios

- **Entrada e modo.** `gyms.ino:gymListTap` seleciona o ginásio ou a Liga.
  O ponto para escolher Esportes ou Batalha é `gyms.ino:gymDetailTap`, depois
  das verificações de acesso e antes de abrir a seleção. Hoje
  `gyms.ino:toOrder` usa `gym.h:gymEvents` para escolher três provas por tipo
  e `gym.h:bestAssign` para distribuir os atletas entre elas. Essa escolha
  de provas fica no modo Esportes.
- **Time e ordem.** `gyms.ino:openTeam` prepara a lista da fazenda e
  `gyms.ino:gymTeamTap` escolhe os dois membros que acompanham o pet.
  `gyms.ino:toOrder` monta o trio. `gyms.ino:gymOrderTap` troca posições,
  registra a tentativa via `pet.startGym` ou `pet.startLeague` e chama
  `gyms.ino:startRound`. A Batalha pode reaproveitar a seleção, a troca de
  posições e o registro, com uma entrada própria para iniciar o combate.
- **Rivais.** `gyms.ino:foe` lê os três números da Pokédex do líder ou membro
  da Liga em `gyms.h`. `gyms.ino:foeAthlete` chama `gym.h:leaderAthlete`
  com a dificuldade que `gyms.ino:foeDifficulty` obtém de
  `gym.h:gymDifficulty` ou `gym.h:leagueDifficulty`. O combate pode usar
  essa mesma dificuldade como entrada para o nível da CPU.
- **Stats.** Em `sport.h:Athlete`, `dex` indexa os stats de espécie.
  Pelo [SPEC](SPEC.md), os pares `geneAtk`/`trAtk` e `geneDef`/`trDef`
  alimentam ataque e defesa físicos e especiais, respectivamente.
  `geneSpe`/`trSpe` alimentam velocidade e `mega` ativa o fator mega.
  `sports.ino:petAthlete` e `gyms.ino:farmAthlete` já montam esses dados.
- **Nível e vínculo.** Para o companheiro ativo, usar `pet.h:Pet::level`
  (que chama `pet.cpp:levelOf`) e `pet.bond`. Para a fazenda, usar
  `farm.h:farmLevel` com a idade atualizada e ler `PetRec::bond` do
  registro recuperado por `farmPeek`, como em `gyms.ino:farmAthlete`.
- **Resultado.** `gyms.ino:gymRoundDone` fecha a série esportiva, avança
  na Liga e aplica o resultado via `pet.cpp:Pet::winGym` (insígnia e item),
  `pet.cpp:Pet::winLeague` e `pet.cpp:Pet::sportsDone`. A Batalha pode
  reaproveitar o fechamento após decidir o vencedor. O treino preserva
  a regra atual de não conceder recompensas.
