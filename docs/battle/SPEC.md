# SPEC — Motor de batalha 3v3

Fase 2 do [ROADMAP](ROADMAP.md). Os três Pokémon de cada lado entram juntos. A é o jogador (pet ativo + 2 da fazenda, nível de cada um) e B é a CPU (ginásio ou rota, nível pela dificuldade). Ambos usam a mesma IA.

## Atributos e entrada

As bases e os efeitos vêm de `battle_data.h`. Nível N limitado a 1–100, genes em porcentagem de 90–110 e treino de 0–100. Dex fora de 1–1025 começa caído, sem consultar as tabelas.

```
stat = ((2 × base × gene / 100) × N / 100 + 5) × (200 + treino) / 200
HP   =  (2 × base × geneDef / 100) × N / 100 + N + 10
```

Mega multiplica o stat calculado por 115/100. HP ignora treino e mega. Atk e AtkEsp usam gene/treino de Atk, Def e DefEsp usam os de Def e Vel usa os de Vel. Todo atributo válido vale pelo menos 1. Toda divisão é inteira e trunca em direção a zero.

## Ataque

Alvo único, poder 60, tipo principal e STAB de 3/2. Usa Atk/Def se Atk base calculado ≥ AtkEsp base calculado. Caso contrário usa AtkEsp/DefEsp. Estágios efetivos vão de −2 a +2, com fatores 4/9, 2/3, 1, 3/2 e 9/4. Vel não tem estágio.

A base do dano é `(2 × N / 5 + 2) × 60 × A / (50 × D) + 2`. Os fatores de estágio entram no quociente A/D como frações exatas. Após calcular a base inteira, aplica STAB, eficácia, Reforço, Barreira e rolagem em um único quociente. A eficácia é o produto dos fatores dos tipos do defensor, representado em quartos (0, 1, 2, 4, 8 ou 16). A rolagem vai de 85 a 100 em porcentagem inteira. Dano mínimo de 1, exceto imunidade.

## Efeitos

O suporte da espécie tem preferência sobre o padrão do tipo principal. A passiva vem da espécie. Após usar suporte, ficam três turnos completos de recarga.

| ID | Efeito | Regra |
|---|---|---|
| 0 | Reforço | Prioridade +5. Próximo ataque do aliado escolhido ×3/2. Expira no fim do turno. |
| 1 | Treinar | +1 Atk e Def aos outros aliados vivos por três turnos, contando o de uso. Cada aplicação expira por conta própria. |
| 2 | Cura | Recupera 50% do HP máximo de um aliado, inclusive o usuário. |
| 3 | Orvalho | Recupera 15% do HP máximo de cada aliado vivo, inclusive o usuário. |
| 4 | Isca | Redireciona ataques inimigos ao usuário enquanto vivo por dois turnos, contando o de uso. |
| 5 | Barreira | Reduz à metade o dano físico e especial recebido pelo lado por três turnos, contando o de uso. |
| 6 | Vento a favor | Dobra a Vel do lado pelas três próximas ordenações. |
| 7 | Sala inversa | Inverte a ordem de Vel pelas quatro próximas ordenações. Outro uso encerra o efeito. |
| 8 | Susto | Prioridade +3, só no turno 1. Sem dano. O inimigo com maior valor entre Atk e AtkEsp perde a ação se ainda não agiu. |
| 9 | Intimidar | Passiva reduz em 1 o estágio de Atk dos inimigos vivos no início. Como suporte, reduz em 1 o Atk do inimigo de maior Atk elegível. |
| 10 | Resistente | Golpe letal com HP cheio deixa 1 HP. |
| 11 | Embalo | Cada KO aumenta em 1 o estágio de Atk do atacante. |

As curas param no HP máximo. Barreira, Vento e Isca renovam o contador quando usados novamente. As contribuições de Treinar são somadas ao estágio persistente antes de aplicar o limite.

Com vínculo de pelo menos 80, o usuário do suporte cura 55% com Cura e 16% com Orvalho, e seu Reforço multiplica o próximo ataque do aliado por 165/100.

## Turno e IA

O motor escolhe as ações dos vivos no início do turno. Ordena por prioridade, depois Vel efetiva decrescente (crescente com Sala inversa) e por desempate do xorshift32. A ordem fica fixa até o fim do turno. O motor pula quem caiu ou sofreu Susto e resolve o alvo de ataque na hora do golpe. No fim do turno reduz os contadores e limpa Reforço e Susto. A semente 0 vira `0x9e3779b9`.

A IA usa a primeira regra aplicável ao suporte disponível, considerando os atributos calculados antes de estágios:

1. Cura ou Orvalho se alguém do time estiver abaixo de 40% de HP. Cura mira o menor percentual.
2. No turno 1, usa Susto, Vento a favor, Sala inversa, Barreira ou Intimidar.
3. Usa Reforço ou Treinar quando o outro aliado vivo de maior Atk estiver sem Reforço e sem Treinar.
4. Usa Isca quando o membro vivo com menor percentual de HP for outro aliado abaixo de 50%.
5. Ataca. Prioriza KO estimado com a rolagem de 85%, depois o maior dano com essa mesma estimativa. Em empate escolhe o menor slot. Isca ativa tem preferência. Suporte em recarga ou sem alvo elegível vira ataque.

Os percentuais de seleção e pontuação são inteiros em milésimos. Empates na seleção de suporte usam o menor slot.

## Fim e replay

Sem combatentes de pé, o lado perde. Após o turno 30 vence a maior soma de HP em milésimos do máximo individual. B vence o empate, inclusive se ambos começarem vazios. `battleInit` aplica as passivas. `battleStep` retorna verdadeiro se executou um turno e falso quando não há turno para jogar. Após o fim nada é acrescentado. `battleRun` retorna o vencedor (0 ou 1).

Cada evento ocupa quatro bytes (`turn`, `actor`, `type`, `value`). Em `actor`, o nibble baixo é o autor e o alto é o alvo. O slot é lado × 3 + posição, com 15 para ausência de slot. Para eventos de lado usa o primeiro slot daquele lado.

- `BE_START` (0) abre o replay. `BE_INTIMIDATE` (1) identifica o autor da passiva, aplicada a todo o lado rival.
- `BE_ATTACK` (2) e `BE_FAINT` (19) somam ao código a eficácia em quartos. O golpe letal produz um único evento de KO. `BE_HEAL` (36) registra cura. O valor desses eventos é o HP restante em escala 0–255, com 0 reservado para KO e 255 para HP cheio.
- `BE_SUPPORT` (37) e `BE_TIMER_END` (39) carregam o ID do efeito. O segundo uso de Sala inversa aparece como suporte e encerra a sala.
- `BE_STAGE` (38) carrega índice do atributo × 8 + estágio efetivo + 2. Os índices começam em Atk e seguem a ordem de `BattleMon::st`.
- `BE_END` (40) carrega o vencedor. Ao lotar os 511 eventos, o log marca `overflow` e o motor segue a luta.

A tela da Fase 4 reproduz o log. Status, clima, terrenos e golpes de poder variável ficam para a Fase 6.
