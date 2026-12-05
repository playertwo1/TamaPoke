# Equilíbrio da Fase 9.B — bônus de coleção

Ferramentas: `test/sim_region_adj.cpp` (modo `r REGIÃO 60 300`) e `test/econ_week.cpp`, ambas com a variável `SIM_COL=n` (décimas de %, aplicada aos 3 do jogador; 50 = 12 do mesmo tipo, o pior caso: os três do time recebem o +5%). Sem a variável tudo é igual à Fase 8 (provado também por `test_collection`: sem coleção, atributos idênticos).

## Degraus finais (F9-B.3)
3 / 6 / 9 / 12 do mesmo tipo (nível ≥ 10, tipo principal) → **+1 / +2 / +3,5 / +5 %** nos 6 atributos finais (arredondado para baixo, mínimo +1). Valores mantidos como desenhados (D19).

## Ginásios e Copa (60 sementes/equipe ginásio, 300 Copa)
| | sem coleção (SIM_COL=0) | com +5 % (SIM_COL=50) |
|---|---|---|
| Ginásios (Nv30/45/60/80, 9 regiões) | 38,1 – 52,1 % | 44,4 – 57,8 % (alvo ≤ ~65 % ✔) |
| Copa (Nv30/50/70 × treino 40/60) | 14,9 – 39,7 % | 20,4 – 54,8 % |

Sem coleção as faixas ficam onde estavam na Fase 8 (D4: ginásios 39–50, Copa 12–40; o 52,1 de Sinnoh-Nv45/Unova é ruído de amostra pequena do `r` com 60 sementes).
Com 12 do tipo a Copa chega a ~55 % só nas condições mais favoráveis (treino 60); é vantagem, não passeio.

## Rotas / economia (pontos/dia, `econ_week -1 {0,6,12}`)
| rota auto | sem coleção | com +5 % |
|---|---|---|
| 0 lutas/dia | 26,3 / 32,9 / 44,9 | 26,3 / 33,7 / 46,0 |
| 6 | 38,0 / 51,1 / 70,7 | 38,3 / 52,1 / 74,0 |
| 12 | 50,1 / 63,4 / 94,3 | 51,3 / 67,1 / 94,0 |
(Kanto / Johto / Sinnoh.) Sem coleção igual ao medido na Fase 8; com +5 % no máximo +3,6 pts/dia.

## Não medido
Taxa de vitória nas Rotas (`sim_trail`) com o bônus: a economia mostra efeito pequeno, mas a taxa exata não foi rodada.

## 9.C — capas (nota)
A Capa do tempo (+10% só no clima certo, no tipo do clima) vale metade de uma Placa (+20% sempre, equilibrada na 7.10) e depende do clima real. Não foi simulada com clima ligado (`sim_region_adj` e `econ_week` rodam sem clima); o limite superior é o efeito já medido do +5% de coleção em todos os atributos. **Não medido**: medir com `BW_*` ligado se a Copa/Rotas passarem das faixas na placa.
