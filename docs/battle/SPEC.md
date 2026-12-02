# SPEC — Motor de batalha 3v3

Status: rascunho v0.1 · Vale para a Fase 2 do [ROADMAP](ROADMAP.md)

## Formato

- 3 contra 3, todos em campo ao mesmo tempo (formato triplo).
- Lado A: o jogador (pet ativo + 2 da fazenda). Lado B: a CPU (ginásio ou rota).
- Tudo automático: os dois lados usam a mesma IA.
- Fim: um lado sem nenhum Pokémon de pé, ou turno 30. No limite de turnos, vence quem tiver a maior soma de % de HP; se empatar, vence a CPU.

## Atributos

```
stat = base_especie × gene(0.90–1.10) × (1 + treino/200) × fator_nivel × (mega ? 1.15 : 1)
HP   = ((2·base_hp·gene)·N/100) + N + 10
```

- Bases (HP, Atk, Def, AtkEsp, DefEsp, Vel): `battle_data.h` ([DATA.md](DATA.md)).
- `gene` e `treino`: do `Athlete` (`sport.h`). Na Fase 2, Atk/AtkEsp usam `geneAtk`/`trAtk`, Def/DefEsp usam `geneDef`/`trDef`, Vel usa `geneSpe`/`trSpe`.
- `N` (nível): do pet (`pet.cpp`). Para a CPU, vem da dificuldade.

## Kit de cada Pokémon

| Slot | Origem | Regras |
|---|---|---|
| Ataque | Tipo principal | Poder 60; físico se Atk ≥ AtkEsp, senão especial |
| Suporte | Golpe de status real da espécie, se estiver implementado; senão, o padrão do tipo | Recarga de 3 turnos |
| Passiva | Habilidade real da espécie, se estiver implementada; senão, nenhuma | Sempre ativa |

## Turno

1. Cada Pokémon de pé escolhe uma ação (IA).
2. Ordem: prioridade (Fake Out +3, Helping Hand +5) → Vel (com Trick Room, a ordem se inverte) → empate decidido pela semente.
3. Executa as ações e grava cada evento no log.
4. Fim do turno: cura contínua, dano de status, contagem de buffs e barreiras, recargas −1.

## Dano

```
dano = ((2·N/5 + 2) · Poder · A/D / 50 + 2)
       × STAB(1.5)
       × eficácia (0, 0.25, 0.5, 1, 2, 4)
       × buffs (estágios: ×1.5 por +1, ×0.67 por −1, limite ±2)
       × barreira (0.5 se houver Reflect / Light Screen no lado defensor)
       × aleatório (0.85–1.00)
```
- `A`/`D` = Atk/Def ou AtkEsp/DefEsp, conforme a categoria.
- Mínimo de 1 de dano se a eficácia for maior que 0.

## IA (mesma para os dois lados)

Avalia na ordem e escolhe a primeira regra que se aplica:
1. Um aliado abaixo de 40% de HP e Cura/Orvalho disponível → cura o aliado mais ferido.
2. Turno 1 e efeito de controle disponível (Susto, Vento a favor, Sala inversa, Barreira) → usa.
3. Buff disponível e o aliado com maior Atk sem buff → aplica nele.
4. Isca disponível e o aliado mais frágil abaixo de 50% → usa.
5. Ataca: o alvo que pode derrubar tem preferência; senão, o de maior dano esperado (eficácia × dano estimado).

## Determinismo e replay

- PRNG: xorshift32 com `seed` fixa por luta.
- `battleRun(seed)` produz um `BattleLog` com eventos de 4 bytes (`turno`, `ator`, `tipo_evento`, `valor`).
- A tela (Fase 4) só reproduz o log, sem recalcular nada.
- Teste: a mesma semente e os mesmos times dão sempre o mesmo log.

## Interface (rascunho)

```cpp
struct BattleMon {
  int16_t dex; uint8_t lv;
  uint16_t hp, maxHp; uint16_t st[5];  // atk def spa spd spe
  uint8_t type1, type2, support, passive;
  int8_t stage[5]; uint8_t cooldown, flags;
};
struct BattleSide { BattleMon mon[3]; uint8_t reflectT, tailwindT, followIdx, followT; };
struct BattleState { BattleSide side[2]; uint8_t turn, trickRoomT; uint32_t rng; };

void battleInit(BattleState&, const Athlete team[2][3], const uint8_t lv[2][3], uint32_t seed);
bool battleStep(BattleState&, BattleLog&);   // false quando acaba
uint8_t battleRun(BattleState&, BattleLog&);  // 0 = vence A, 1 = vence B
```

## Fora do escopo do MVP

- Status (queimadura, veneno, paralisia, sono), clima, terrenos e golpes reais com poder variável. Entram na Fase 6.
