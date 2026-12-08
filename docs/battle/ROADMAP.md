# Roadmap — Batalhas 3v3

Idle game com **batalhas 3v3 automáticas contra a máquina**, dentro deste fork do TamaPoke (ESP32-S3, tela quadrada 480×480 da AMOLED-2.16, Arduino C++).

Documentos relacionados:
- [SPEC.md](SPEC.md): regras da batalha, fórmula de dano, IA e turno
- [EFFECTS.md](EFFECTS.md): efeitos do MVP, suporte padrão por tipo e banco de ideias
- [DATA.md](DATA.md): dados gerados, formato e orçamento de memória
- [DECISIONS.md](DECISIONS.md): registro de decisões
- [ROADMAP-FASE9.md](ROADMAP-FASE9.md): fazenda de 30, bônus de coleção por tipo e itens de campo (depende do aceite da Fase 8)
- [ROADMAP-FASE10.md](ROADMAP-FASE10.md): time e várias rotas, energia, até 500 golpes, repouso/botões, painel de estado e testes (depende do aceite da Fase 9)
- [ROADMAP-FASE11.md](ROADMAP-FASE11.md): efeitos de ataque estilo FireRed via SD, revanche por passos, surto/horários, Safari jogável, Tutor por marcos, chefes mais vivos e fazenda/noite, em duas ondas 11A e 11B (gravação depende do aceite da Fase 10)

## Visão

O cuidado com o pet vira força na luta, e montar o time (atacante + tanque + suporte) é a parte estratégica.

**Regras fixas**
- As batalhas acontecem só na placa, contra a CPU. Não há PvP.
- Formato triplo: os 3 de cada lado ficam em campo ao mesmo tempo.
- As lutas rodam sozinhas. O jogador decide o time, a ordem e quando lutar.
- Perder custa só energia, nunca doença ou descuido (respeita a regra do fork).
- O código novo fica em arquivos novos e mexe o mínimo nos existentes, para continuar puxando as atualizações do upstream.

## O que o fork já entrega

| Arquivo | O que tem | Como usar |
|---|---|---|
| `gym.h`, `gyms.ino` | Torneio 3v3 por provas, montagem e ordem do time | Reaproveitar as telas de time; a batalha vira um modo novo |
| `gyms.h` | 9 regiões × 8 ginásios + liga, com líderes e times reais | Adversários da campanha |
| `sport.h` | `Athlete` (genes, treino), `evoStage`, `typeOf`, 18 tipos `TY_*` | Base dos atributos de batalha |
| `dex.h` | 1025 espécies, 4 stats base, evolução, raridade, bioma | Ampliar para 6 stats e tipo duplo |
| `pet.cpp`, `farm.cpp` | Nível, natureza, vínculo, evolução, fazenda | Time = pet + 2 da fazenda; o vínculo dá bônus |
| `mega.h`, `weather.cpp` | Megaevolução, clima real | Bônus de mega e de clima na luta |
| `tools/*.py` | Geradores que puxam da PokeAPI | Mesmo caminho para os dados de batalha |
| `test/` | Testes no PC (`test_sport`, `test_gym`) | O motor nasce testado no PC |

## Fases

| Fase | Entrega | Pronto quando | Estimativa |
|---|---|---|---|
| 0. Base | Build, gravação e testes rodando | Compila e passa nos testes sem mudar nada | 1 sem |
| 1. Dados | `battle_data.h` gerado | Amostras batem com a PokeAPI | 1–2 sem |
| 2. Motor | `battle.h` + testes | Lutas determinísticas e testadas | 2–3 sem |
| 3. Integração | Modo Batalha nos ginásios | Kanto jogável em batalha | 1–2 sem |
| 4. Tela | Replay na tela quadrada (usando `layout.h`) | ~10 fps (limite do flush) sem estourar a RAM | 2 sem |
| 5. Idle | Lutas automáticas em rotas | 24 h parado dá progresso coerente | 1–2 sem |
| 6. Profundidade | Mais efeitos, mapa de rotas, status | Contínuo | — |
| 7. Profundidade da luta | Golpes por Pokémon, golpes de status, posição, itens e times dos líderes | Ver [ROADMAP-FASE7.md](ROADMAP-FASE7.md) | Sem data |

As estimativas consideram ritmo de hobby (algumas horas por semana).

### Fase 0: Base
- [x] Branch `battle` a partir de `mods`.
- [x] `arduino-cli` com o esp32 core 3.3.x; compilar e gravar na placa.
- [x] Rodar `test/run_tests.sh`.
- [x] Ler `sport.h`, `gym.h` e `gyms.ino` e anotar onde o modo Batalha vai encaixar ([INTEGRATION.md](INTEGRATION.md)).

### Fase 1: Dados ([DATA.md](DATA.md))
- [x] `tools/gen_battle.py` gera `battle_data.h` a partir da PokeAPI.
- [x] 6 stats, tipo 1 e tipo 2, tabela de eficácia 18×18.
- [x] Para cada espécie: o id do golpe de suporte e da passiva (dos efeitos implementados), ou `EFF_NONE` = padrão do tipo.
- [x] `test/test_tools.py`: Charizard = Fogo/Voador; Clefairy tem Follow Me; Gyarados tem Intimidate.
- [x] Flash < 16 KB (tabelas: 8.550 bytes).

### Fase 2: Motor ([SPEC.md](SPEC.md))
- [x] `battle.h`, lógica pura e sem depender da tela, como `sport.h`.
- [x] `BattleMon`, `BattleSide`, `BattleState`, `battleInit(seed)`, `battleStep()`, `battleRun()`.
- [x] Os 12 efeitos do MVP ([EFFECTS.md](EFFECTS.md)).
- [x] IA conforme a SPEC.
- [x] Log de eventos ≤ 2 KB por luta (511 eventos; o maior na simulação usou 134).
- [x] `test/test_battle.cpp`: vantagem de tipo, Trick Room, Sturdy, Follow Me, limite de 30 turnos, mesma semente = mesmo resultado.
- [x] Simular 10 mil lutas no PC para checar o equilíbrio (A vence 50,2%; média de 5,7 turnos; 1,6% chegam ao turno 30).

### Fase 3: Integração
- [x] Opção para escolher entre Provas e Batalha nos ginásios (só sem amigo; Provas é o padrão).
- [x] Time = pet ativo + 2 da fazenda (`gymTeamTap`; a Batalha pula a escalação).
- [x] Adversários de `gyms.h`, com nível 12 + `gymDifficulty` (máximo 100).
- [x] Recompensas: pontos (10 + dificuldade/2), medalha, 10% de chance de ovo raro. Derrota: só −energia.
- [x] Vínculo alto (≥ 80) dá +10% na força do suporte.
- [x] Textos em `i18n.cpp` (9 idiomas).
- [ ] Testar na placa: Kanto jogável em batalha.

### Fase 4: Tela
- [x] Rival em cima, você embaixo, 3 miniaturas de cada lado (3x), barra de HP sob cada uma (o arco na borda era da tela redonda).
- [x] Replay de ~12 s a partir do log (`battle_replay.h`), com uma linha de texto por ação.
- [x] Ícones de buff ou debuff (triângulos por stat) e rótulos de Reflect, Tailwind, Follow Me e Trick Room.
- [x] Textos em inglês e português; os outros idiomas mostram o inglês.
- [x] `GYMBATTLE r k` no console: luta de treino com replay, sem prêmios.
- [ ] Toque acelera (1x/3x), segurar 0,7 s pula: feito, falta testar na tela.
- [x] Medir fps e RAM na placa: 10,0 fps em 3 lutas (60–66 frames em 6–6,6 s, o teto do flush), 220 KB livres de heap interno e 6,3 MB de PSRAM.

### Fase 5: Idle
Plano e contratos: [IDLE.md](IDLE.md).
- [x] Rotas por região com treinadores gerados por bioma e dificuldade (`idle_trainer.h`; o botão AUTO mudou da lista de Ginásios para a tela Rotas, etapa 1 do menu).
- [x] Luta automática a cada 2 h, no máximo 12 por dia, só com energia (`idle_battle.h`; 10 de energia com a placa ligada).
- [x] Relatório ao abrir: lutas, vitórias, pontos, treino ganho (painel ao ligar e ao acordar a tela).
- [x] As vitórias sobem `trAtk/trDef/trSpe` (+1 em rodízio, no máximo +6 por dia local).
- [x] Lutas pendentes (aparelho desligado) calculadas pelo RTC ao ligar (só os 7 dias mais recentes, até 84 lutas).
- [ ] Testar na placa com um pet saudável: ligar a rota, deixar 2 h e ver o relatório ao acordar a tela.

### Etapa 5b: Time inicial de 3 e recrutas da rota
Plano e contratos: [TEAM.md](TEAM.md).
- [x] Lógica pura em `team.h` (trio, recrutas, teto de 7 dias, forma básica, ficha do recruta) com testes no PC.
- [x] Rota pelo nível do time (`idleFoeLevel`, `routeLv` inicial 3) e migração de saves da Fase 5.
- [x] Estado `tpteam` no NVS (e no backup) e gravação ordenada; `team.ino`.
- [x] Calibração no PC: média de 2,5 recrutas por semana, teto 3; rota fácil (75–80% de vitória em qualquer nível e região).
- [x] Animação de celebração nova (`team_ui.ino`, `TEAM CELEB` no console), antes do painel do relatório.
- [ ] Testar na placa: o 1º boot grava 2 Pokémon na fazenda do save real; ver a celebração; primeiro recruta de verdade.

### Etapa 1 do menu novo: Rotas, Ginásios, Torneio (Copa)
Plano, contratos e simulações: [MENU.md](MENU.md). Decisões: [questionário](../questionario/2026-12-02-menu-atividades.md).
- [x] Menu de 5 linhas: Fazenda, Rotas, Ginásios, Lazer, Torneio (`farm_ui.ino`).
- [x] Rotas: luta fácil na hora, com replay, 10 de energia, mesmas regras da rota automática (`routes.ino`, `idleFightRun`).
- [x] Ginásios só em batalha 3v3; nível do líder = média do time +3 … +10, nunca abaixo do nível de antes (`battle_menu.h`).
- [x] Copa: 5 lutas seguidas com PV mantido (`startHp` no motor), prêmio por vitória (`cup.h`, `Pet::winLeague`), 2 itens novos (disco de habilidade, ovo shiny).
- [x] Removidos: Amigos (link, correio, jogos com amigo, voz, fotos) e as Provas (`sports.ino`). `sport.h` fica.
- [ ] Testar na placa (salvar o save real: os itens novos mudam a mochila 44 -> 48 B) e conferir as capturas.
- [ ] Etapa 2: usar o disco de habilidade; xadrez no menu.

### Fase 6: Profundidade
- [x] Documentar spec da Fase 6 (passo 1: efeitos e clima em `FASE6-EFEITOS.md`; status e mapa de rotas ainda abertos).
- [x] Mais efeitos do banco de ideias (12 novos, ids 12..23).
- [x] Status: veneno, queimadura, paralisia, sono e congelamento (passo 2, [FASE6-STATUS.md](FASE6-STATUS.md)).
- [x] Mapa de rotas com nós: treinador, item, encontro selvagem e líder (passo 3, [FASE6-MAPA.md](FASE6-MAPA.md)). Teste na placa pendente. Com D8 e `IDLE_WINS_UP` 6 o líder leva ~34 a 63 lutas em média (seção 10 do plano).
- [x] A luta herda o clima real; Drizzle, Drought e afins (Invocador).

## Riscos

| Risco | Mitigação |
|---|---|
| RAM e flash do ESP32 | Dados em `PROGMEM`, log compacto, medir em toda fase |
| Desequilíbrio (lendários, megas, Trick Room) | Simulação de 10 mil lutas; limite de raridade por região |
| Conflito com o upstream | Arquivos novos; poucas mudanças nos existentes |
| Escopo crescer demais | MVP com 12 efeitos; o resto só na Fase 6 |
| Licença | Projeto de fã, sem uso comercial (sprites CC BY-NC; Pokémon é da Nintendo) |
