# Placa — Fase 10.B (várias rotas por faixa de nível, piloto Kanto)

Capturas do simulador: `docs/battle/img/rotas-varias-10b/` (script `sim/scripts/rotas-varias-10b.txt`, EN e PT).
**Não grava na placa ainda** (D10): vai junto na gravação única F10-Z, depois do aceite da Fase 9.

## O que mudou
- `routes_cat.h` (lógica pura): catálogo com **ID estável**. IDs 0–8 = a trilha de sempre de cada região (a "legada": o progresso continua em `IdleState.trail[região]`, o mesmo da rota AUTO). IDs 16+ = rotas novas, com progresso próprio. Nenhum ID muda de sentido nem se reusa; o progresso nunca é por índice de lista.
- Kanto (piloto): **faixa 1 (Nv 1+)** = Trilha de Kanto (legada, terreno misto) + Trilha do Bosque + Caminho da Praia; **faixa 2 (Nv 20+)** = Passo da Montanha + Estrada do Vulcão + Campo Aberto.
- Cada rota é diferente de verdade: **terreno** (bioma dos rivais, forçado em `idleTrainer`; só entram biomas com ≥3 espécies em Kanto, por isso não há "neve"), **ordem dos nós** (a identidade da rota entra no layout e na semente), **recompensa** (nó de item e prêmio do líder dão o item de preferência da rota em metade das vezes) e **dificuldade** (`foeAdj`, níveis extra dos rivais, ajustado pela medição).
- Tela de Rotas: a linha de Kanto ganha o botão laranja `>` ao lado de AUTO (a linha continua lutando a trilha legada ao tocar). O `>` abre a lista de Kanto: duas faixas com 3 cartões (nome, progresso `n/10 volta v`, terreno e recompensa); tocar luta; deslizar volta. Faixa fechada mostra "Needs Lv 20 / Pede Nv 20" e a luta é recusada com aviso.
- Progresso das rotas novas: NVS `tpidle` chave `rp` (9 bytes, validado ao ler); `IdleState` não mudou (sem migração). Save antigo: a trilha de Kanto segue onde estava (a legada), as outras começam no nó 1.
- Sem duplicar bônus (spec #11): as rotas novas lutam sempre 3v3, **não dão o ovo garantido** das voltas 1–2 de Kanto e **não recrutam**. A rota AUTO e os chefes de trilha seguem como hoje (só a legada é automática).
- Custo e energia: iguais ao de hoje (10 por luta); a energia por modo é a F10-C.

## Medido (PC)
- Testes: 888 passando (6 novos em `test/test_routes_cat.cpp`: IDs, terreno, layouts distintos, progresso por rota sem tocar a legada, sem ovo/recruta duplicado, legada idêntica com ou sem ID).
- Equilíbrio (`test/sim_routes.sh`, 600 trilhas, equipe de 3 sem treino, até vencer o líder; faixa alvo 56–82%):

| rota | Nv 25 | Nv 40 |
|---|---|---|
| legada | 81,6% | 81,5% |
| Bosque (+9 nv) | 73,9% | 81,8% |
| Praia (+1) | 80,8% | 81,2% |
| Montanha (+0) | 66,9% | 78,6% |
| Vulcão (+1) | 79,9% | 81,1% |
| Campo (+6) | 67,2% | 80,5% |

  Sem ajuste, Bosque e Campo davam 84–87% (fora da faixa): por isso `foeAdj`.

## Roteiro na placa (depois de F10-Z)
1. Rotas → `>` em Kanto: ver as 2 faixas; tocar uma rota da faixa 1: luta com rivais do terreno dela.
2. Reiniciar a placa: o nó de cada rota continua (`n/10`), cada uma no seu.
3. Com time abaixo de Nv 20: a faixa 2 mostra "Pede Nv 20".
4. Save antigo (gravar por cima mantém o NVS): Kanto na trilha legada onde estava.

## Não provado
Na placa (toque, desenho, NVS). Economia (pts/dia) com as rotas novas não re-simulada: o prêmio por luta é igual ao da legada, e as rotas novas rendem a mesma coisa por luta (a medição de economia total fica para a F10-C, junto da energia). Rolagem da lista: não precisou (6 cartões cabem); as outras 8 regiões (F10-B.6) usam o mesmo desenho.
- Firmware compila (arduino-cli, FQBN do projeto): flash 2.199.511 B (69%), RAM 91.268 B (27%). Alerta de flash em 80%. Nao gravado na placa (aguarda F10-Z).
