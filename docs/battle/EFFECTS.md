# Efeitos de batalha

Cada efeito tem um id (`uint8_t`) usado em `battle_data.h` e no `switch` de `battle.h`.

## MVP (12)

| Id | Nome | Origem nos jogos | Slot | Efeito |
|---|---|---|---|---|
| 0 | Reforço | Helping Hand | Suporte | Prioridade +5; próximo ataque do aliado +50% |
| 1 | Treinar | Coaching | Suporte | +1 Atk e +1 Def nos aliados por 3 turnos |
| 2 | Cura | Heal Pulse | Suporte | +50% de HP máx num aliado |
| 3 | Orvalho | Life Dew | Suporte | +15% de HP máx em todo o time |
| 4 | Isca | Follow Me / Rage Powder | Suporte | Os ataques inimigos de alvo único miram nele por 2 turnos |
| 5 | Barreira | Reflect / Light Screen | Suporte | O time recebe 50% do dano por 3 turnos |
| 6 | Vento a favor | Tailwind | Suporte | Vel do time ×2 por 3 turnos |
| 7 | Sala inversa | Trick Room | Suporte | Inverte a ordem de Vel por 4 turnos |
| 8 | Susto | Fake Out | Suporte | Prioridade +3; o alvo perde a ação; só no 1º turno |
| 9 | Intimidar | Intimidate | Passiva | No início, −1 Atk em todos os inimigos |
| 10 | Resistente | Sturdy | Passiva | Com HP cheio, sobrevive com 1 HP a um golpe fatal |
| 11 | Embalo | Moxie | Passiva | +1 Atk a cada inimigo derrubado |

`0xFF` = sem efeito próprio, usa o padrão do tipo.

## Suporte padrão por tipo

| Tipos | Efeito |
|---|---|
| Normal, Água, Planta, Fada | Cura |
| Lutador, Fogo, Dragão | Reforço |
| Aço, Pedra, Terra | Barreira |
| Elétrico, Voador | Vento a favor |
| Psíquico | Sala inversa |
| Fantasma, Sombrio, Venenoso | Intimidar (usado como ativo: −1 Atk num inimigo) |
| Gelo, Inseto | Orvalho |

## Prioridade de mapeamento (gerador)

Se a espécie aprende vários golpes de suporte da lista, o gerador escolhe pela ordem:
Isca > Sala inversa > Vento a favor > Susto > Reforço > Treinar > Barreira > Cura > Orvalho.
Para as passivas: Intimidar > Resistente > Embalo.

Isso dá identidade aos especialistas: Clefairy fica com Isca, Bronzong com Sala inversa.

## Efeitos da Fase 6 (ids 12..23)

Proteger, Chuva, Sol, Neve, Afiar, Recuperar, Provocar, Encanto (suportes); Invocador, Força, Regenerar, Couraça (passivas). São apenas opções da tela de habilidades (e do disco); padrões por espécie e rivais não mudam. Detalhes em [FASE6-EFEITOS.md](FASE6-EFEITOS.md).

## Status da Fase 6 (ids 24..29)

Envenenar (24), Queimar (25), Paralisar (26), Dormir (27), Congelar (28) (suportes) e Contágio (29, passiva). Opções da tela de habilidades; o suporte padrão da espécie não muda. Só os rivais (`battleGymInit` com `rivalStatus`) trocam o suporte do tipo por um status quando a espécie aprende o golpe. Regras em [SPEC.md](SPEC.md) e [FASE6-STATUS.md](FASE6-STATUS.md).

## Banco de ideias (Fase 6+)

**Reforço**
- Plus/Minus: combo; dois no time ganham +50% AtkEsp.
- Battery / Power Spot: aura passiva de +30% de dano para os aliados.
- Flower Gift: com sol, aliados ganham Atk e DefEsp.
- Pollen Puff: no inimigo causa dano; no aliado, cura 50%.

**Cura e limpeza**
- Wish: cura 50% no fim do turno seguinte.
- Heal Bell / Aromatherapy: remove os status do time.
- Aqua Ring / Ingrain: cura 1/16 por turno.
- Healer: 30% de chance de curar o status de um aliado.
- Healing Wish: o usuário cai e o aliado recebe 100% de HP.

**Proteção**
- Friend Guard: aliados recebem −25% de dano.
- Wide Guard: bloqueia ataques em área por 1 turno.
- Lightning Rod / Storm Drain: absorve ataques Elétrico/Água e ganha +1 AtkEsp.

**Controle**
- Taunt: o alvo não usa suporte por 3 turnos.
- Encore: o alvo repete a última ação por 3 turnos.

**Combos e truques**
- Instruct: o aliado repete o último ataque.
- Baton Pass: transfere os estágios de buff para um aliado.
- Ally Switch: troca de posição; o ataque inimigo erra o alvo.
- Destiny Bond: se cair neste turno, derruba o atacante.
- Transform / Imposter: copia atributos e kit do alvo.
- Trace: copia a passiva de um inimigo.

**Campo**
- Drizzle / Drought / Sand Stream / Snow Warning: clima por 5 turnos; se o clima real for o mesmo, dura a luta toda.
- Terrenos: Grassy cura 1/16 por turno; Electric impede sono; Misty impede status; Psychic bloqueia prioridade.

**Fora da luta (idle)**
- Pickup / Honey Gather: item ou pontos extras depois da luta.
- Compound Eyes / Synchronize: mais chance de espécie nova nas rotas.

## Referências

- Bulbapedia — Status move, Abilities that affect allies, Double Battle
- PokeAPI — `/move/{id}`, `/ability/{id}`, `/pokemon/{id}`
