# Time inicial de 3 para lutar desde o primeiro dia
Status: concluído · Início: 2026-12-02 · Sessões: 2026-12-02
Objetivo: quem começa o jogo, ou já tem um save com só o pet, ganha 2 Pokémon e consegue lutar nos ginásios e na rota desde o primeiro dia; depois a fazenda também cresce com recrutas da rota, celebrados com uma animação nova.
Por quê: "o problema é só tenho um pokemon então não consigo lutar, temos que mudar isso, vir 3 pokemons no primeiro dia e depois seguir o fluxo normal pois não consigo lutar assim". Os "3 no primeiro dia" foram uma sugestão: "foi uma opção que eu dei, se tiver outra ideia me fale".
Fora de escopo: a Fase 6 (status, mapa de rotas, clima, efeitos novos) fica parqueada até o time inicial resolver o bloqueio.
Combinado: umas 6 a 8 perguntas · ritmo normal

## Contexto
- Ginásio (Provas e Batalha) exige 2 Pokémon na fazenda; sem eles aparece "Necesitas 2 en granja" — fonte: gyms.ino:206-220 (`gymBlocked`, `S_NEED_FARM2`).
- A fazenda só recebe Pokémon quando o pet se despede no fim do ciclo ou é "recolhido"; um por espécie — fonte: farm_ui.ino:71-91 (`farewellToFarm`, `collectCurrent`).
- A fazenda vive no cartão SD (`farmReady() = sdReady`) — fonte: farm.cpp:105.
- A placa do usuário tem SD (`sd=1`), pet Squirtle nível 2, fazenda sem os 2 exigidos — fonte: comando `STATS` na COM7, 2026-12-02.
- A rota idle sem fazenda luta só com o pet (vagas 2 e 3 vazias) — fonte: idle.ino:43.
- O `GYMBATTLE` de treino já preenche as vagas com o próprio pet quando falta fazenda — fonte: gymsPracticeBattle em gyms_battle.ino.
- Com um amigo conectado, o ginásio pede só 1 na fazenda — fonte: gyms.ino:207.
- O nível de um da fazenda sai da idade (`levelOf`), e a fazenda cresce 10× mais devagar — fonte: pet.h:205-217.
- Os rivais da rota e dos ginásios têm nível 12 + dificuldade (rota de Kanto começa no 12) — fonte: battle_gym.h:5-8, IDLE.md:37. Estimativa (conta da fórmula, não simulada): um time de nível 2 tem ~40% do HP e dos atributos de um de nível 12 e perde quase sempre.

## Decisões
### D1 - Caminho: trio inicial + recrutar na rota
- Pergunta: qual caminho para destravar as lutas de quem só tem um Pokémon (trio inicial + recrutar, só trio inicial, empréstimo até ter os seus, empréstimo + recrutar)?
- Decisão: trio inicial (ganha 2 iniciais uma vez por save, inclusive no save atual) e, depois, recrutar Pokémon derrotados nas vitórias da rota para a fazenda.
- Por quê: destrava as lutas na hora e dá um jeito de a fazenda crescer lutando, não só pela despedida do pet.
- Descartado: só o trio (fazenda segue crescendo devagar); empréstimo (não são seus, continua com um só); empréstimo + recrutar (demora dias até ter 2 seus).

### D2 - Quais 2 vêm no trio inicial: sorteio do bioma
- Pergunta: quais 2 Pokémon o jogador ganha (iniciais de Kanto, escolher entre os iniciais das 9 regiões, sorteio do bioma)?
- Decisão: 2 comuns sorteados no bioma de Kanto, como os treinadores da rota.
- Por quê: cada save fica diferente.
- Descartado: iniciais de Kanto (todo mundo com quase o mesmo trio); escolher entre iniciais (tela nova, mais trabalho).

### D3 - Regras do sorteio
- Pergunta: não feita
- Decisão: 2 espécies diferentes entre si e da espécie do pet, só raridade comum (`R_COMUN`, que sai de ovo), da faixa de Kanto; semente fixa por save (não muda ao reiniciar). Reaproveita o sorteio por bioma de `idle_trainer.h`.
- Por quê: decorre de D2 e da regra de um por espécie na fazenda (farm_ui.ino:75).
- Descartado: nenhuma alternativa sensata
- Decidido por: Claude, padrão (vete se errado)

### D4 - Nível dos 2 sorteados: o do pet
- Pergunta: com que nível os 2 sorteados chegam (mesmo nível do pet, nível 5 fixo, acompanham o pet)?
- Decisão: chegam no nível do pet daquele momento; depois crescem como qualquer um da fazenda (10× mais devagar, `FARM_GROWTH_DIV`).
- Por quê: o time começa equilibrado.
- Descartado: nível 5 fixo (inútil com pet alto); acompanhar o pet (muda a regra da fazenda, mais trabalho).

### D5 - Rota segue o nível do time
- Pergunta: o que fazer para um time de nível baixo vencer na rota, se os rivais de Kanto começam no 12 (rota segue o nível do time, rota começa no 2, deixar como está)?
- Decisão: na rota, o nível dos rivais parte da média do time do jogador e sobe ou desce com as sequências de vitórias e derrotas (`routeLv`), como hoje. Os ginásios não mudam.
- Por quê: a rota vira treino para qualquer nível.
- Descartado: base 2 fixa (time alto passa dias contra rivais fracos); deixar como está (continua sem lutar por dias).

### D6 - Fórmula do nível na rota
- Pergunta: não feita
- Decisão: nível do rival = média dos níveis do time + (`routeLv` − 3), limitado a 1–100; `routeLv` de um save novo ou ao ligar a rota pela primeira vez começa em 3 (rival = média). A região continua escolhendo bioma, espécies e pontos (`3 + diff/8`, com `diff = region*8 + routeLv`). Ajustar os números pela simulação de 7 dias no PC.
- Por quê: decorre de D5; mantém a regra de subir com 3 vitórias e descer com 2 derrotas (IDLE.md:38).
- Descartado: nenhuma alternativa sensata
- Decidido por: Claude, padrão (vete se errado)

### D7 - Frequência do recrutamento e celebração
- Pergunta: com que frequência um derrotado na rota pede para entrar na fazenda (no máximo 1 por dia, uns 2 por semana, toda vitória pode)?
- Decisão: "até 3 por semana"; e "uma grande celebração, fazer animação nova para isso".
- Por quê: cada recruta vira um evento.
- Descartado: 1 por dia (enche demais); 2 por semana; sem teto (perde o valor).

### D8 - Como contar a semana e a chance
- Pergunta: não feita
- Decisão: teto de 3 recrutas em qualquer janela de 7 dias (guardar o dia local dos 3 últimos no estado idle); chance por vitória calibrada na simulação para a média ficar perto de 2 a 3 por semana com 12 lutas por dia. Também vale para as lutas recuperadas com a placa desligada.
- Por quê: decorre de D7; a janela móvel evita juntar 6 na virada da semana.
- Descartado: semana de calendário (permite 3 no domingo e 3 na segunda)
- Decidido por: Claude, padrão (vete se errado)

### D9 - O recruta entra sozinho e a celebração vem depois
- Pergunta: quando um Pokémon pede para entrar (inclusive com a placa desligada), ele entra sozinho ou o jogador decide?
- Decisão: entra direto na fazenda; a celebração aparece na próxima vez que o jogador olhar a tela; dá para soltar depois pela fazenda.
- Por quê: nunca se perde um recruta por estar longe.
- Descartado: esperar o "aceitar" (precisa de fila, e recusar gastaria uma das 3 da semana).

### D10 - Recruta repetido, sem SD e fila de celebração
- Pergunta: não feita
- Decisão: só entra espécie que ainda não está na fazenda (um por espécie, farm_ui.ino:75); se os 3 rivais já estão lá, não há recruta e a vez não conta no teto. Sem SD não há recrutamento. Várias celebrações pendentes (placa desligada) aparecem uma depois da outra, antes do painel do relatório.
- Por quê: decorre de D9 e da regra de um por espécie.
- Descartado: nenhuma alternativa sensata
- Decidido por: Claude, padrão (vete se errado)

### D11 - Recruta evoluído entra na forma básica
- Pergunta: quando um rival evoluído (um Pidgeot) é recrutado, o que entra (a forma básica, como estava na luta, só rivais básicos recrutam)?
- Decisão: entra a forma básica da linha evolutiva (Pidgeot → Pidgey), no nível do rival; o jogador evolui criando.
- Por quê: mantém a graça de evoluir.
- Descartado: como estava (formas finais sem esforço); só básicos (menos candidatos, recrutas mais raros).

### D12 - Quando o trio inicial chega
- Pergunta: não feita
- Decisão: uma vez por save, quando há pet (não ovo), SD e menos de 2 na fazenda: completa a fazenda até 2 com os sorteados. Save novo: logo que o primeiro ovo choca. Save que já existe (como o do usuário): no primeiro boot com o firmware novo. Usa a mesma celebração do recruta. Uma marca no NVS impede que se repita.
- Por quê: decorre de D1 ("vir 3 pokemons no primeiro dia") e D9; quem já tem 2 na fazenda não está travado.
- Descartado: dar sempre 2 a mais (inútil para quem já luta)
- Decidido por: Claude, padrão (vete se errado)

## Suposições (confirmar)
- O primeiro boot do firmware novo vai gravar 2 Pokémon na fazenda do seu save real (cartão SD) — se estiver errado: testar antes num cartão ou save de teste e só depois gravar no real.
- Textos novos só em EN e PT-BR, código novo em arquivos novos e lógica pura testável no PC, como na Fase 5 — se estiver errado: nada muda no comportamento, só no custo.

## Riscos
- Os ginásios seguem com rivais no nível 12 + dificuldade: com o trio no nível 2, dá para lutar no ginásio, mas a derrota é quase certa — sinal de alerta: o usuário achar que "lutar" incluía vencer o 1º ginásio cedo.
- A chance de recruta mal calibrada vira 0 ou 3 toda semana — sinal de alerta: simulação de 4 semanas no PC fora de 1,5 a 3 por semana.

## Decidir vendo
- A animação de celebração do recruta — aprovado quando: o usuário ver na placa (captura `SHOT` ou ao vivo) e achar que está à altura de "uma grande celebração".

## Em aberto
- Spec da Fase 6 (status, mapa de rotas, clima, efeitos) · bloqueia: não · decidir quando: o time inicial estiver jogável · depende de: usuário

## Próximos passos
- Escrever o plano em `docs/battle/TEAM.md` (contratos: estado do trio e dos recrutas no NVS, fórmula da rota, sorteio) e pedir revisão independente antes de codar.
- Implementar numa sessão nova, numa branch a partir de `idle`: trio inicial, rota pelo nível do time, recrutas com teto semanal, celebração animada; testes no PC e simulação de 4 semanas.
- Adicionar a etapa ao `docs/battle/ROADMAP.md` antes da Fase 6.
