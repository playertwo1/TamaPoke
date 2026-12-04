# Prêmio de líder (fatia 7.14)

A primeira vitória contra cada um dos **117 líderes** (72 ginásios + 36 da Elite dos Quatro + 9 campeões) entrega **1 item** do catálogo da 7.10 (itens segurados), uma única vez. O item aparece no aviso ao ganhar ("Prêmio: ..."), na lista de ginásios (nome curto sob o líder, cinza = a ganhar, verde = recebido), na ficha do ginásio ("Prêmio: Placa de Fogo" / "... - recebido") e nas linhas da Copa. Sem item novo no motor.

## Regra (`reward.h`, pura e determinística)

| Líder | Item |
|---|---|
| Ginásio de Fogo / Água / Planta / Elétrico | Placa do tipo (+20% a esse tipo) |
| Ginásio físico (Lutador, Pedra, Terra, Aço, Inseto, Voador) | Colete Sólido (-20% dano físico) |
| Ginásio especial (Psíquico, Fantasma, Dragão, Gelo, Fada, Veneno, Sombrio) | Colete Especial (-20% dano especial) |
| Ginásio Normal (ou sem tipo) | Sobras |
| Elite dos Quatro, posição 1 e 3 | Faixa Focal |
| Elite dos Quatro, posição 2 e 4 | Sobras |
| Campeão | Faixa de Poder |

As bagas de resistência (7.11) ficam de fora de propósito: gastam-se numa luta e não são um prêmio "raro". Cada região dá pelo menos 5 itens distintos entre seus 13 líderes e os 9 itens do catálogo saem em alguma região (testado).

## Entrega e marca

- Gancho (`rewardOnGymWin`, `rewardOnLeagueWin`): ginásio, na **mesma condição** em que `Pet::winGym` devolve `true` (medalha nova); Copa, a cada **luta vencida** contra um membro (4 da Elite + campeão), na primeira vez. Derrota, revanche e prática da consola (`GYM`, `GYMBATTLE`) nunca entregam.
- `Pet::claimReward(idx, item)`: marca o bit e faz `bag[item]++` (1 unidade, sem o teto de 999). Índices: ginásio `região*8 + k` (0..71); liga `72 + região*5 + membro` (4 = campeão; 72..116).
- Marca: 117 bits = **15 bytes** (`PET_REWARD_BYTES`), NVS chave `"rwd"` no espaço `tamapoke`. `backup.cpp` copia o espaço inteiro, então a chave entra na cópia da SD sem mudança.

## Migração (decisão: sem prêmio retroativo)

Um save sem `"rwd"` (ou com a chave de tamanho errado) é reconstruído em `Pet::load()` a partir do que já existe: cada medalha ganha conta como prêmio entregue, e cada região em que já é campeão marca seus 5 membros. Quem já tem insígnias antigas **não** recebe itens por elas; só pelo que ganhar daí em diante. Um save sem nenhuma insígnia começa com tudo "não entregue".

## Provas

`test/test_reward.cpp` (12 testes: regra válida para os 117, variedade por região, entrega única, derrota/revanche/prática, liga, persistência e chave de 15 bytes, migração, chave rota, strings EN/PT). Capturas em `docs/battle/img/premio-7-14/` (scripts `sim/scripts/premio-7-14.txt`, `premio-7-14-pt.txt`, `premio-7-14-copa.txt`; a consola `BADGES r` dá as 8 medalhas da região sem prêmio, só para testar a Copa).
