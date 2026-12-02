# Dados de batalha

Vale para a Fase 1 do [ROADMAP](ROADMAP.md).

## Pipeline

```
PokeAPI ──(cache local de tools/)──> tools/gen_battle.py ──> battle_data.h (GERADO, não editar)
```

- Segue o padrão de `tools/gen_dex_modern.py`: busca uma vez, guarda em cache, gera o `.h` de forma determinística.
- O `battle_data.h` traz o cabeçalho `// GENERADO por tools/gen_battle.py - no editar`, como os outros.
- O `dex.h` não é alterado. A batalha lê `DEX_TBL` para nome e evolução, e o `battle_data.h` para o resto.

## Conteúdo

```cpp
struct BattleSpecies {            // 8 bytes × 1026 ≈ 8 KB
  uint8_t hp, atk, def, spa, spd, spe;
  uint8_t type1 : 5, type2 : 5;   // TY_* de sport.h; type2 = 31 se não tiver
  uint8_t support : 4, passive : 2; // id em EFFECTS.md; 0xF / 0x3 = nenhum
};
static const BattleSpecies BATTLE_TBL[DEX_COUNT + 1] PROGMEM = { ... };

static const uint8_t TYPE_CHART[18][18] PROGMEM;  // 0=0×, 1=0.5×, 2=1×, 3=2× · 324 bytes
static const uint8_t TYPE_DEFAULT_SUPPORT[18] PROGMEM; // tabela de EFFECTS.md
```

A empacotação exata dos bits fica para a implementação. A meta é ficar abaixo de 10 KB no total.

## Mapeamento de efeitos

- Golpes: a lista `/pokemon/{id}.moves` (qualquer método de aprendizado) é cruzada com os golpes do MVP.
- Passivas: `/pokemon/{id}.abilities` (incluindo as ocultas) é cruzada com Intimidate, Sturdy e Moxie.
- Quando há mais de um candidato, vale a ordem de prioridade de [EFFECTS.md](EFFECTS.md).
- Formas alternativas e megas usam a espécie base.

## Validação (`test/test_tools.py`)

| Caso | Esperado |
|---|---|
| #6 Charizard | Fogo / Voador |
| #35 Clefairy | suporte = Isca |
| #130 Gyarados | passiva = Intimidar |
| #74 Geodude | passiva = Resistente |
| #437 Bronzong | suporte = Sala inversa |
| Tamanho | `battle_data.h` < 16 KB compilado |

## Orçamento de memória

| Item | Flash | RAM |
|---|---|---|
| `BATTLE_TBL` | ~8 KB | 0 (PROGMEM) |
| `TYPE_CHART` + padrões | < 0,5 KB | 0 |
| `BattleState` | código | ~200 B |
| `BattleLog` (≤ 500 eventos) | — | ≤ 2 KB |
