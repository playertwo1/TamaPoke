# 8.21 Evolução manual com cena (estilo FireRed)

Escrito em 2026-12-05, a pedido do dono: a evolução não pode ser automática; um ícone ao lado do Pokémon avisa, e só o toque evolui, com uma animação à altura dos jogos clássicos.

## O que mudou

- **Parceiro:** o botão vermelho grande e a pergunta "Evoluir? / Manter forma" saíram. Quando ele pode evoluir, uma insignia vermelha com seta (arte `seta_subida` do XP) pulsa ao lado dele (`evoIconPos` em `render.ino`; à direita, ou à esquerda se estiver na borda). Tocar nela abre a cena. O botão EVOLUIR da ficha ("Growth") abre a mesma cena. Depois de uma luta que levou o parceiro ao nível, o jogo volta à tela principal e o ícone aparece (antes abria a pergunta).
- **Fazenda:** os dois Pokémon da fazenda que lutavam na Rota ou no ginásio **não evoluem mais sozinhos** (saiu `idleFarmEvolve` de `idle.ino` e de `gyms.ino`). Quem chegou ao nível de evolução (por nível, não por pedra) mostra o mesmo ícone, menor, ao lado dele na cena viva; tocar no ícone abre a cena. A evolução continua guardando XP, genes, treino e apelido, como antes.
- **Pedras** continuam evoluindo na hora de usar (a escolha de usar já é do dono).

## A cena (`evo_scene.ino`, tempo em `evo_scene.h`)

1. **Intro (2,4 s):** fundo escuro, "What? X is evolving!" e o Pokémon em cores (miniatura 40×40 ampliada 5×). Um toque cancela e nada muda (o ícone continua lá).
2. **Parpadeio (5,6 s):** silhuetas brancas da forma antiga e da nova alternando; o intervalo cai de 560 ms para 70 ms (acelera como no FireRed), com anéis e faíscas da arte do XP. Um toque ainda cancela.
3. **Fogonazo (1,4 s):** clarão branco que cresce; **aqui a evolução é gravada** (a partir daqui não cancela); a forma nova é revelada quando o clarão encolhe, com o clarão de arte do XP.
4. **Parabéns:** fundo azul, a forma nova pulando, confete, "Congratulations! X evolved into Y!" e "Tap to continue".

Textos novos EN e PT em `i18n` (`S_EVOS_*`). Sem SD (sem miniatura) a cena mostra só os textos e funciona igual.

## Provas

- `test/test_evo_scene.cpp`: fases, cancelamento só até o fogonazo, silhueta que acelera, raio do clarão. 866 testes.
- Capturas em `docs/battle/img/evolucao-8-21/` (script `sim/scripts/evolucao-8-21.txt`): ícone no parceiro e na fazenda, cena em cada fase, cancelamento.

## Não provado

- Na placa: o ritmo do parpadeio e o tempo de desenho por quadro (a cena redesenha a tela inteira).
- Sem a arte dedicada: o ícone usa a seta do XP; quando o Codex entregar um ícone próprio, troca-se `drawEvoIcon`.
- O código antigo do diálogo (`choiceKind == 1`) e as variáveis `gyEvoFrom/To` ficaram sem uso (nunca disparam).
