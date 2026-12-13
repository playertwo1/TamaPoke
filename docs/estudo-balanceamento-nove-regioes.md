# Estudo de balanceamento: campanha, ginásios e Copa do TamaPoke

**Escopo desta PR:** especificação para um agente estudar três referências e medir o motor atual. Não implementa novas regras, não altera firmware, saves, energia, sprites nem publicação. Nenhuma medição de combate foi executada nesta PR.

## Início: mapear o jogo atual

1. Registre o SHA de `mods`. Confira no código as nove regiões, os oito ginásios de cada região, a Copa e a trava de nível. O README descreve batalhas automáticas 3×3 e uma Copa de cinco lutas com HP carregado entre elas; confirme o comportamento atual e a ordem real dos líderes, sem assumir que a documentação está atualizada.
2. Localize as tabelas de níveis, times, encontros e recompensas, a geração de IVs, a escolha dos quatro golpes, o cálculo de dano e a concessão de XP. Separe o que já funciona do que existe apenas como proposta nos PRs [#6](https://github.com/playertwo1/TamaPoke/pull/6), [#9](https://github.com/playertwo1/TamaPoke/pull/9), [#11](https://github.com/playertwo1/TamaPoke/pull/11) e [#12](https://github.com/playertwo1/TamaPoke/pull/12). Não reabra nem duplique esses trabalhos.
3. Escolha uma regra de referência explícita para comparação, inicialmente Gen III/Emerald, e liste as divergências intencionais do TamaPoke. Não confunda a geração de uma espécie com o conjunto de regras do combate.

## Meio: estudar e confrontar as três referências

| Projeto | O que investigar | O que não trazer automaticamente |
|---|---|---|
| [Pokémon Crystal Clear: documentação oficial do projeto](https://github.com/ShockSlayer/ccdocs/blob/master/docs/Documentation.md#scaling-gyms) | Como as insígnias mudam o time e o conjunto de golpes dos líderes; como revanches convivem com a campanha; quais ideias servem para manter a identidade de cada ginásio. | Escalonar todos os líderes de acordo com o jogador. A primeira visita segue a curva fixa; versões de time por progresso são hipótese para revanches. O link é de documentação, não do motor. |
| [Pokémon Showdown: simulador](https://github.com/smogon/pokemon-showdown), [CLI](https://github.com/smogon/pokemon-showdown/blob/master/COMMANDLINE.md) e [motor](https://github.com/smogon/pokemon-showdown/blob/master/sim/battle.ts) | Como descrever equipes, fixar sementes, repetir confrontos e registrar decisões. Projetar um executor local que use o motor do próprio TamaPoke sem interface. | Importar o simulador pro ESP32 ou tratar o 3×3 automático do TamaPoke como equivalente ao PvP por turnos do Showdown. |
| [Smogon Damage Calculator](https://github.com/smogon/damage-calc) | Montar casos de referência com nível, espécie, atributos, IVs, golpe e geração explícitos. Conferir faixas de dano e arredondamento; incluir resistência, imunidade, golpe físico/especial e golpes não danosos onde couber. | Tratar toda diferença como bug ou usar o cálculo como medida de taxa de vitória. Precisão, efeitos de status e escolha de ação precisam de testes próprios. |

Fixe versão/SHA e links dos arquivos consultados. Registre licenças caso algum reaproveitamento seja cogitado. Nesta etapa, use as referências para comparação, sem copiar código, ROM, sprites ou ativos.

### Curva inicial para colocar à prova

Cada célula indica o nível do Pokémon mais forte do líder, não do time inteiro. A sequência nominal deve subir dentro de cada região. A sobreposição entre regiões é intencional.

| Região | G1 | G2 | G3 | G4 | G5 | G6 | G7 | G8 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 10 | 12 | 14 | 16 | 18 | 20 | 22 | 24 |
| 2 | 20 | 22 | 24 | 26 | 28 | 30 | 32 | 34 |
| 3 | 28 | 30 | 32 | 34 | 36 | 38 | 40 | 42 |
| 4 | 36 | 38 | 40 | 42 | 44 | 46 | 48 | 50 |
| 5 | 44 | 46 | 48 | 50 | 52 | 54 | 56 | 58 |
| 6 | 52 | 54 | 56 | 58 | 61 | 63 | 65 | 68 |
| 7 | 62 | 64 | 66 | 68 | 71 | 73 | 75 | 78 |
| 8 | 74 | 76 | 78 | 80 | 83 | 85 | 87 | 90 |
| 9 | 86 | 88 | 90 | 92 | 94 | 96 | 98 | **100** |

**Requisitos do jogador:** nível máximo 100; o Pokémon principal do último líder está no 100 e o **time adversário inteiro das batalhas finais da campanha** está no 100. Se a Copa é reutilizada ao longo da campanha, não subir todas as Copas anteriores para 100. A campanha deve oferecer XP para chegar às finais no teto sem repetição obrigatória nem depender de recarga de energia. Não alterar as reservas de Rotas/Lazer; considerar o teto de 20 em Rotas na análise, conferindo o estado real antes de simular.

### Experimentos mínimos

- Faça uma primeira bateria em G1/R1, um ginásio intermediário e nas finais. Use time comum com IVs medianos, time com IVs baixos, time mal preparado e time otimizado. Use as mesmas sementes nos testes em pares, mudando só um golpe ou um integrante por vez.
- Registre vitórias, turnos, HP restante, causa das derrotas e requisitos de XP. Quando uma batalha fizer parte de uma série, meça a série com o HP transportado conforme o motor atual, não só as lutas isoladas.
- Para os 72 ginásios, audite faixas e ordem, acesso a espécies e golpes antes da luta e possíveis saltos de XP. Compare depois em lote no motor real; se só houver uma aproximação, identifique-a e não a use para dar PASS ao firmware.
- Em cada ginásio, procurar duas respostas alcançáveis antes da batalha: ajustar golpes ou trocar integrante. Mostrar ao menos um par em que a escolha do golpe altere uma decisão ou resultado. Não reduzir dificuldade automaticamente para maquiar falta de opção.

## Fim: entrega e auditoria

Entregue um relatório com SHAs, arquivos, matriz de 72 ginásios, comandos e sementes suficientes para repetir os testes, resultados de antes/depois em simulação e uma proposta priorizada de mudanças separada do firmware. Inclua níveis, composição, XP e, quando aplicável, efeitos dos golpes. Se o motor ainda não puder rodar fora da placa, entregue o menor plano de isolamento e deixe os cenários não executados como `NOT RUN`.

- **PASS:** matriz cobre as nove regiões; regras da geração estão identificadas; últimos adversários respeitam o teto; a simulação demonstra uma campanha sem farm obrigatório e mostra diferenças reais quando a escolha de golpes muda. Os confrontos que exigem revisão ficam identificados.
- **FAIL:** salto que exige farm/espera, final abaixo ou acima do nível definido, contramedidas inacessíveis, composição dominante tornando os desafios equivalentes ou golpes diferentes que não mudam nada no combate.
- **NOT RUN:** sem evidência executável; indicar qual teste, por que não foi rodado e o próximo passo. Esta PR inicial só registra o estudo: todos os testes de combate permanecem `NOT RUN`.

Qualquer implementação posterior deve vir em PR separada. Não mexer em arte nesta trilha; sprites, retratos e animações continuam reservados ao Codex.
