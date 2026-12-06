# Placa — Fase 10.E (golpes: fatias rumo a 500)

**Não grava na placa ainda** (D10): vai junto na gravação única F10-Z. Esta placa cobre a **fatia 1**; as fatias com efeito novo seguem a lista da E.1.

## E.1 — Lista de efeitos por frequência
Golpes de dano (Gen 1–9, aprendidos por nível por 2+ espécies) que **ainda não estão** no catálogo, por tipo de efeito (PokeAPI, `tools/curate_moves.py`):

| Efeito | Golpes | Mais comuns (espécies) | Custo no motor | Decisão |
|---|---|---|---|---|
| Dano puro (a fatia 1) | 109 | Rock Slide 75, Swift 71, Hyper Voice 44 | nenhum | **Feito (fatia 1)** |
| Recuo | 14 (10 entram) | Take Down 207, Double-Edge 197 | médio: dano ao atacante + evento | **Feito (fatia 2)** |
| Multigolpe | 23 (21 entram) | Fury Swipes 79, Rock Blast 49 | médio: n acertos por golpe | **Feito (fatia 3)** |
| Autoajuste de atributo | 13 (6 entram) | Leaf Storm 46, Rapid Spin 38 | médio: usa os estágios que já existem | **Feito (fatia 4)** |
| Dois turnos | 12 | Solar Beam 38, Dig 47 | alto: estado de carga, esquiva | só se sobrar fôlego |
| Poder variável/fixo | 33 | Flail 87, Counter 46 | alto: cada um é uma regra | provavelmente não (D7) |
| Dreno | 5 (4 entram) | Leech Life 39 | baixo: cura por dano | **Feito (fatia 5)** |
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

## Fatia 2 — Recuo (10 golpes, catálogo 281)
- Take Down, Double-Edge, Submission, Volt Tackle, Flare Blitz, Brave Bird, Wood Hammer, Head Smash, Wild Charge, Wave Crash (índices 271..280). Percentuais do PokeAPI (25/33/50% do dano causado); Wave Crash sem o dado no CSV, 33% (valor oficial).
- Motor (`battle.h`): bits `BMF_RECOIL_25/33/50` no `fl` do golpe; após o golpe que entra e causa dano, o atacante perde `dano causado × %` (mínimo 1) e emite `BE_RECOIL` (valor = HP restante, 0 = caiu). Não gasta rng. Pode derrubar o atacante; se os dois lados caem na mesma ação, vale a regra de sempre do fim de luta (empate = derrota do lado 0).
- Replay: `BE_RECOIL` vai colado à ação do golpe; a vista atualiza o HP do atacante; o texto "X sofre o recuo" / "X is hurt by recoil" aparece na pastilha (a mesma dos objetos).
- O automático continua só nos 162 antigos: nenhum rival usa recuo; o equilíbrio das fases 7–9 não muda.
- Testes (`test_recoil.cpp`, 5): percentuais, dano de recuo exato, sem recuo nos demais e rng igual, recuo que derruba (replay), automático nunca escolhe recuo. Suíte 932/932. Firmware: flash 2.257.359 B (71%, +4,4 KB), RAM 91.932 B (28%, igual).

## Fatia 3 — Multigolpe (21 golpes, catálogo 302)
- Fixos em 2 acertos: Double Kick, Twineedle, Bonemerang, Double Hit, Dual Chop, Gear Grind, Dual Wingbeat. De 2 a 5: Double Slap, Comet Punch, Fury Attack, Pin Missile, Spike Cannon, Barrage, Fury Swipes, Bone Rush, Arm Thrust, Bullet Seed, Icicle Spear, Rock Blast, Tail Slap, Water Shuriken (índices 281..301). Ficam de fora Triple Kick/Axel (poder cresce por acerto), Beat Up e os com efeito extra.
- Motor: bits `BMF_HITS_2`/`BMF_HITS_2_5`; o golpe faz o dano por acerto × nº de acertos (uma só checagem de precisão, crítico e posição para todos). 2–5 acertos: 35% 2, 35% 3, 15% 4, 15% 5 (como o original), com **uma** tirada de rng extra só nesses golpes; os fixos e os demais golpes não gastam rng novo. Evento `BE_HITS` (valor = acertos), colado à ação no replay; "Acertou N vezes!" / "Hit N times!" na pastilha do replay.
- Escolher golpe: o cartão agora diz "Acerta 2 vezes" / "Acerta 2 a 5 vezes" e, para os de recuo, "Recuo 1/4, 1/3 ou 1/2 do dano" (faltava na fatia 2).
- Faixa/Faixa Focal e Sturdy valem sobre o dano total do golpe (não acerto a acerto).
- Testes (`test_multihit.cpp`, 4): lista com acertos, fixo = 2 acertos sem rng extra e dano na faixa, 2–5 com uma tirada e distribuição (2 e 3 mais comuns que 4 e 5), replay e automático sem multigolpe. Suíte 936/936. Firmware: flash 2.260.991 B (71%, +3,6 KB), RAM 91.932 B (28%, igual).

## Fatia 4 — Autoajuste de atributo (6 golpes, catálogo 308)
- Overheat e Leaf Storm (AtqEsp −2), Hammer Arm e Ice Hammer (Vel −1), Power-Up Punch (Atq +1), Rapid Spin (Vel +1) (índices 302..307). Só os de 100% de chance: os de chance (Steel Wing, Charge Beam, Ominous Wind...) e Fell Stinger/Skull Bash ficam de fora; Close Combat e Superpower já estavam no catálogo antigo sem o custo e não se mexe neles.
- Motor: bit `BMF_SELF` + tabela `BSELF` (golpe → variação por atributo). Depois de causar dano, quem lança muda o estágio (limite −2..+2) e emite `BE_STAGE`; no teto não muda nem emite. Sem rng. O Rapid Spin não remove prisão/Spikes (o motor não os tem).
- Cartão do Escolher golpe: "AtqEsp −2 ao acertar", "Vel −1 ao acertar" etc.
- Testes (`test_selfstage.cpp`, 3): tabela, golpe que entra muda sem gastar rng e respeita o teto, golpe bloqueado não muda e o automático não usa. Suíte 939/939. Firmware: flash 2.262.815 B (71%, +1,8 KB), RAM 91.932 B (28%, igual).

## Fatia 5 — Dreno (4 golpes, catálogo 312)
- Leech Life, Horn Leech, Drain Punch, Parabolic Charge (índices 308..311). Dream Eater fica fora (só age em alvo dormindo). Giga Drain, Mega Drain e Absorb do catálogo antigo seguem como dano puro.
- Motor: bit `BMF_DRAIN`; depois de causar dano, quem lança cura metade (mínimo 1, sem passar do máximo) e emite `BE_HEAL` de si mesmo; com a vida cheia não cura nem emite. Sem rng.
- Testes (`test_drain.cpp`, 3): marcação, cura exata e rng igual, replay, golpe bloqueado não cura, automático não usa. Suíte 942/942. Firmware: flash 2.263.547 B (71%, +0,7 KB), RAM 91.932 B (28%, igual).

## Fechamento da F10-E (D7)
- Catálogo: **162 → 312** golpes (150 novos) em 5 fatias, sem mexer em nenhum índice antigo.
- Ficam de fora, por custo/valor (D7): dois turnos (12), poder variável/fixo (33), condicionais (60), Triple Kick/Axel, golpes de chance. Entram na F10-I, se o dono decidir.
- E.4: o aprendizado vem do PokeAPI por nível (último grupo de versões da espécie), o buffer de 40 não estoura (máximo 18 por espécie). E.5: o equilíbrio (ginásios, Copa, Rotas) não mudou porque o automático usa só os 162 antigos; o jogador usa os novos no Escolher golpe.
- Pendência (não provada): equilíbrio com o jogador usando os golpes novos; capturas dos cartões novos do Escolher golpe; teste na placa.
