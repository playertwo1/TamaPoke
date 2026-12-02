# Registro de decisões

Formato: número · data · decisão · motivo. Uma decisão nova pode substituir uma antiga; nesse caso, a antiga é marcada como **substituída**.

## D1 · 2026-12-01 · Só contra a CPU, na placa
Não haverá PvP nem luta entre aparelhos (`link.cpp` fica de fora).
**Motivo:** escopo menor e foco no idle solo.

## D2 · 2026-12-01 · Formato triplo (3 em campo)
Os 3 de cada lado lutam ao mesmo tempo, em vez de um de cada vez com troca.
**Motivo:** é o que dá sentido às habilidades de suporte (curar, reforçar, proteger aliados).

## D3 · 2026-12-01 · Kit = ataque + suporte + passiva
Golpes e habilidades reais da espécie, mapeados para efeitos implementados; padrão por tipo quando não houver nenhum.
**Motivo:** cada espécie fica com uma identidade fiel aos jogos, sem precisar de uma tabela completa de golpes.

## D4 · 2026-12-01 · Perder não pune o pet
A derrota custa só energia.
**Motivo:** respeita a filosofia do fork, em que pular uma atividade nunca prejudica o pet.

## D5 · 2026-12-01 · Motor puro e determinístico
O `battle.h` não depende da tela, usa semente fixa e grava um log. A tela só reproduz o log.
**Motivo:** permite testar no PC (`test/`), simular o equilíbrio e reproduzir as lutas.

## D6 · 2026-12-02 · ~~Batalha convive com Provas nos ginásios~~ (substituída em 2026-12-02 pelo menu novo)
Antes: nos ginásios, o jogador alternava entre Provas e Batalha. **Substituída:** as Provas e os Amigos foram removidos na etapa 1 do menu novo; os ginásios são só batalha 3v3, e a Liga virou a Copa (5 lutas seguidas com PV mantido). Ver [MENU.md](MENU.md), [o questionário](../questionario/2026-12-02-menu-atividades.md) (D2, D10) e D15 abaixo (Copa).
**Motivo:** o menu novo (Fazenda, Rotas, Ginásios, Lazer, Torneio) não deixa espaço para dois modos de ginásio nem para Provas.

## D7 · 2026-12-02 · Lista fechada dos 12 efeitos do MVP
Os 12 efeitos da Fase 2 (Reforço, Treinar, Cura, Orvalho, Isca, Barreira, Vento a favor, Sala inversa, Susto, Intimidar, Resistente e Embalo) foram validados e implementados em `battle.h` ([EFFECTS.md](EFFECTS.md), [SPEC.md](SPEC.md)).
**Motivo:** entrega sinergia 3v3 completa com orçamento compacto de Flash/RAM; novos efeitos ficam para a Fase 6.

## D8 · 2026-12-02 · Suporte padrão por tipo validado
Espécies sem golpe de suporte mapeado usam o suporte padrão do tipo principal em `TYPE_DEFAULT_SUPPORT` ([DATA.md](DATA.md), [EFFECTS.md](EFFECTS.md)).
**Motivo:** garante papel tático para todas as 1025 espécies sem inflar `battle_data.h`.

## D9 · 2026-12-02 · Ataque padrão com poder fixo 60
Todo ataque básico usa poder fixo 60, tipo principal e STAB de 3/2 ([SPEC.md](SPEC.md)).
**Motivo:** mantém o equilíbrio previsível (validado em 10 mil lutas simuladas); golpes de poder variável ficam para a Fase 6.

## D10 · 2026-12-02 · Time inicial de 3 e recrutas da rota
Quem tem só o pet ganha, uma vez por save, 2 comuns de Kanto sorteados (nível do pet) até a fazenda ter 2; depois, vitórias na rota podem recrutar o derrotado (forma básica, nível do rival) para a fazenda, no máximo 3 por janela de 7 dias, cada um com uma animação de celebração ([TEAM.md](TEAM.md), [registro das decisões](../questionario/2026-12-02-time-inicial.md)).
**Motivo:** o jogador só tinha um Pokémon e não conseguia lutar (ginásios exigem 2 na fazenda).

## D11 · 2026-12-02 · A rota segue o nível do time
Rival da rota = média dos níveis do time + (`routeLv` − 3), 1–100; `routeLv` inicial 3 (saves da Fase 5 migram com `max(routeLv, 3)`). Os ginásios não mudam (`battleGymInit` ganhou um parâmetro opcional `foeLevel`, 0 = como antes). Pontos e genes/treino do rival continuam por `diff = região*8 + routeLv`.
**Motivo:** um time de nível 2 vence 75–80% das lutas da rota (simulação de 7 dias; D14) em vez de perder quase todas.

## D12 · 2026-12-02 · Recrutas: hora exata, chance 10% e exclusões
Teto de 3 em qualquer janela de 7×24 h guardando a hora exata (não o dia, que deixava passar 4); chance de 80‰ por vitória (calibrada em D14: média de 2,5 por semana em 4 semanas). Não recruta a espécie do pet nem quem já está na fazenda; sem SD ou com a fazenda mal lida (`farmLoadOk`), nada. O recruta também entra na Pokédex (o mesmo que `farmLoaded` faria no boot seguinte).
**Motivo:** nunca duplicar nem pisar numa ficha da fazenda; o teto vale de verdade.

## D13 · 2026-12-02 · Estado em NVS próprio e ordem de gravação
Namespace `tpteam` (44 bytes, entra no backup); o blob do `IdleState` não mudou. Ordem: ficha na SD, depois `tpidle`, depois `tpteam`, depois o pet — assim, depois de `idleSave`, uma queda nunca repete a luta que recrutou (pior caso: o recruta fica na fazenda sem celebração; antes de `idleSave`, a luta repete e pode render 1 recruta extra de outra espécie, janela de milissegundos). Restaurar um backup sem `tpteam` reabre o trio e o teto (aceito).
**Motivo:** mesma regra I8 da Fase 5 (nunca pagar duas vezes).

## D14 · 2026-12-02 · Rota fácil: rivais comuns e escada assimétrica
Na rota os rivais são treinadores comuns (genes 100, treino = média do treino do time), não atletas de líder; `routeLv` sobe com 3 vitórias e desce com 1 derrota; o nível do rival é média + (`routeLv` − 3) × degrau (degrau = 1 + média/10), no máximo média + 2 degraus. Resultado: 75–80% de vitória em times nv 2, 30 e 60, regiões 0–2 (antes 11–61%). Chance de recruta recalibrada para 80‰ (média 2,5 por semana). Os ginásios seguem difíceis.
**Motivo:** pedido do usuário: rotas são "batalhas mais simples, fácil"; os ginásios é que desafiam.

## Em aberto

- [ ] Definir a arquitetura e os limites da Fase 6 (status, mapa de rotas e clima) antes de implementar.

## D15 · 2026-12-02 · Copa com cura total e rivais de +6 a +9; ginásios acompanham o treino do time
A Copa (5 lutas seguidas) cura o time inteiro antes de cada luta (D21 do [questionário](../questionario/2026-12-02-menu-atividades.md)); os rivais ficam de +6 a +9 níveis acima da média do time, sem treino e com genes 90. Nos ginásios, os bônus de nível seguem +3 a +10, sem o piso por região, e o líder treina pelo menos como o time ([MENU.md](MENU.md)).
**Motivo:** a Copa sem cura e +12..+15 dava 0 % de campeão; os ginásios davam 65–91 % em Kanto e 0–3 % em regiões altas com time fraco. Números em [MENU.md](MENU.md#resultados-rodados-em-2026-12-02-make--c-test-10-times-finais-de-tipos-variados-genes-100).
