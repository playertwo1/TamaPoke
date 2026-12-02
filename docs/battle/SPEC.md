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

- `BE_WEATHER` (41) e `BE_BLOCK` (42): ver [FASE6-EFEITOS.md](FASE6-EFEITOS.md).
- `BE_STATUS` (43), `BE_STATUS_SKIP` (44), `BE_STATUS_END` (45) e `BE_STATUS_DMG` (46): status, ver abaixo.

A tela da Fase 4 reproduz o log. Terrenos e golpes de poder variável ficam para depois.

## Status (Fase 6, passo 2)

Detalhes e contratos em [FASE6-STATUS.md](FASE6-STATUS.md). Cada Pokémon tem no máximo um status (`BattleMon.status`, `BS_*`: veneno 1, queimadura 2, paralisia 3, sono 4, congelamento 5), que acaba com a luta. Vêm dos suportes 24..28 (Envenenar, Queimar, Paralisar, Dormir, Congelar) e da passiva 29 (Contágio).

- Veneno: no fim do turno perde `max(1, HPmáx/8)`. Queimadura: perde `max(1, HPmáx/16)` e o ataque que usa Atq causa ×1/2. Os dois podem derrubar.
- Paralisia: Vel ×1/2 na ordenação e 25% de perder a ação. Sono: perde 1 ação (2 com 35%) e acorda agindo. Congelamento: a cada tentativa 25% de descongelar e agir; no máximo 3 ações perdidas; ataque de tipo Fogo que acerta o congelado o descongela.
- Imunidade por tipo (qualquer dos dois): veneno, Venenoso e Aço; queimadura, Fogo; paralisia, Elétrico; congelamento, Gelo. Sono não tem.
- Contágio: ao dono sobreviver a um ataque, 30% de o atacante receber um status pelo tipo do dono (Fogo queima, Elétrico paralisa, Gelo congela, Planta dorme, outro envenena).
- Ordem de uma ação: Susto, depois status (sono, congelamento, paralisia), depois o golpe. Só gasta `rng` quando há status.
- `BE_STATUS` carrega o status em `value` (origem no nibble baixo, alvo no alto); `BE_STATUS_SKIP` e `BE_STATUS_END`, o status e o slot; `BE_STATUS_DMG`, o HP restante em 0–255 (0 = caiu).
- IA: usa o suporte de status no inimigo elegível (vivo, sem status, não imune, com pelo menos 50% do HP): Envenenar o de maior HP máximo, Queimar o de maior Atq físico, Paralisar o de maior Vel, Dormir e Congelar o de maior ataque.
