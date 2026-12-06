# Placa — Fase 10.E (golpes: fatias rumo a 500)

**Não grava na placa ainda** (D10): vai junto na gravação única F10-Z. Esta placa cobre a **fatia 1**; as fatias com efeito novo seguem a lista da E.1.

## E.1 — Lista de efeitos por frequência
Golpes de dano (Gen 1–9, aprendidos por nível por 2+ espécies) que **ainda não estão** no catálogo, por tipo de efeito (PokeAPI, `tools/curate_moves.py`):

| Efeito | Golpes | Mais comuns (espécies) | Custo no motor | Decisão |
|---|---|---|---|---|
| Dano puro (a fatia 1) | 109 | Rock Slide 75, Swift 71, Hyper Voice 44 | nenhum | **Feito (fatia 1)** |
| Recuo | 14 | Take Down 207, Double-Edge 197 | médio: dano ao atacante + evento | fatia 2 (maior frequência) |
| Multigolpe | 23 | Fury Swipes 79, Rock Blast 49 | médio: n acertos por golpe | fatia 3 |
| Autoajuste de atributo | 13 | Leaf Storm 46, Rapid Spin 38 | médio: usa os estágios que já existem | fatia 4 |
| Dois turnos | 12 | Solar Beam 38, Dig 47 | alto: estado de carga, esquiva | só se sobrar fôlego |
| Poder variável/fixo | 33 | Flail 87, Counter 46 | alto: cada um é uma regra | provavelmente não (D7) |
| Dreno | 5 | Leech Life 39 | baixo: cura por dano | fatia 5 |
| Condicional/outros | 60 | Explosion 48, Hex 45 | caso a caso | parado até a lista fechar |

Sem as fatias com efeito o catálogo passa de 162 para **271**. O alvo de 500 só se alcança com as fatias de efeito mais golpes de estado; cada uma tem que passar nos testes e no equilíbrio antes de entrar (D6, D7).

## E.2 — Fatia 1: 109 golpes de dano puro
- Regra (`curate_moves.py`, `FATIA1_*`): dano com poder numérico, alvo único ou todos os rivais, um golpe só, categorias dano/dano+condição/dano+baixa-atributo (efeito secundário por chance ignorado como já é no Flamethrower), sem recuo/dreno, 2+ espécies. Recusados à mão: Eruption, Water Spout, Feint, False Swipe, Hidden Power, Stored Power, Power Trip.
- Entram **no fim** de `BMOVES` (índices 162..270): os 162 de antes ficam idênticos (save, planos dos líderes).
- Nomes PT em `tools/moves_pt.json`.
- **Automático não muda**: `battleLearned` ignora os golpes ≥ `BMOVE_LEGACY` (162); rivais, líderes, Copa, Rotas e o conjunto automático do pet usam só os de antes. O gerador também mantém o relleno (espécies com poucos golpes de dano) contando só os 162, para que as listas antigas fiquem idênticas. Os novos só chegam ao **jogador**, no Escolher golpe (`battleEligibleMoves(..., all = true)` e validação do save).
- Por quê: ao deixar os golpes novos nos conjuntos automáticos, a Copa subiu para 42,8% (faixa 12–40) e o ginásio caiu para 32,7% (faixa 39–50). Mantendo o automático nos 162 o equilíbrio fica **idêntico**.

## Medido (PC)
- Testes: 927 passam (3 novos em `test_slice1.cpp`: catálogo cresce no fim e só com dano puro; o automático não usa golpe novo; o jogador vê, escolhe e o save restaura um golpe novo).
- Faixas de equilíbrio (ginásios 39–50%, Copa 12–40%, Rotas 56–82%): inalteradas, os testes de simulação passam.
- Firmware compila: flash 2.252.911 B (71%, +16.9 KB sobre a F10-D), RAM 91.932 B (28%, igual).

## Não provado
Na placa; equilíbrio com o jogador usando golpes novos (só o automático foi medido); efeitos novos (fatias 2+ não feitas).
