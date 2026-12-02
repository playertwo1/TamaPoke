# FASE6-EFEITOS — 12 efeitos novos e clima real nas lutas 3v3

Passo 1 da Fase 6 ([ROADMAP.md](ROADMAP.md)). Decisões: [questionário da Fase 6](../questionario/2026-12-02-fase6-profundidade.md) (valem D2, D3, D4 e as "decisões minhas" do clima). Status (D5) e trilha (D6–D9) são os passos 2 e 3 e **não** entram aqui.

**Estado: PLANO APROVADO pelo usuário em 2026-12-02 ("Aprovo, clima vale até 24 h"). Etapa B em andamento.**

## Objetivo e limites

1. 12 efeitos novos (8 suportes + 4 passivas), escolhidos pela contagem de espécies que aprendem o golpe/habilidade de origem, para a maioria das 1025 espécies ter 2+ opções de suporte na tela de habilidades.
2. O clima real (Open-Meteo, já baixado) vale em toda luta 3v3: ginásio, Copa, "Lutar agora" e rota automática (inclusive offline).
3. Fora de escopo: status (passo 2), trilha (passo 3), terrenos, Transform/Trace, areia (não existe `WX_SAND`), qualquer efeito além dos 12.
4. **Os padrões das espécies não mudam.** Os 12 novos só entram como *opções* na tela de habilidades (e no disco). Rivais (ginásio, Copa, rota) seguem com suporte/passiva padrão, então o equilíbrio contra eles só muda pelo clima e pelo que o jogador escolher.

## 1. Os 12 efeitos

### 1.1 Método da contagem

Fonte: CSVs da PokeAPI (`pokemon_moves.csv`, `pokemon_abilities.csv`, `moves.csv`, `abilities.csv`), qualquer geração/método, espécies 1..1025 — a mesma fonte e o mesmo critério de `tools/gen_battle.py` (`effect_sets`). `tools/dex_data.py` só tem nome/tipo/evolução (gen 1–3) e não tem golpes, então a contagem sai do cache de CSV do gerador. O script de contagem desta etapa reproduz o relatório da etapa 2 (582 espécies com 1 opção) antes de somar os novos, o que valida o método.

Critério de escolha: (a) cobertura, (b) o efeito existe no motor sem status (passo 2) e sem troca de Pokémon (o motor é 3v3 fixo), (c) diversidade de papéis, (d) clima (D4) precisa de quem o invoque. Cobertura sozinha daria "Proteger" + qualquer coisa (1 efeito já tira 1005 espécies de 1 opção), então a lista mistura cobertura alta (para a meta) com efeitos de papel claro.

### 1.2 Lista (ids 12..23; os ids 0..11 não mudam)

| Id | Nome (PT) | Origem | Espécies | Slot | Regra (valores iniciais, a calibrar na simulação) |
|---|---|---|---|---|---|
| 12 | Proteger | Protect, Detect, Spiky Shield, King's Shield, Baneful Bunker, Obstruct, Silk Trap, Burning Bulwark | 1005 | Suporte | Prioridade +4; o usuário não sofre dano de ataque neste turno. Recarga padrão (3). |
| 13 | Chuva | Rain Dance | 691 | Suporte | Clima chuva por 5 turnos (contando o de uso). |
| 14 | Sol | Sunny Day | 677 | Suporte | Clima sol por 5 turnos. |
| 15 | Neve | Snowscape, Hail | 191 | Suporte | Clima neve por 5 turnos. |
| 16 | Afiar | Swords Dance, Nasty Plot, Calm Mind, Bulk Up, Dragon Dance, Work Up, Hone Claws, Howl, Agility, Quiver Dance, Shell Smash, Coil, Growth, Tail Glow, Cosmic Power | 857 | Suporte | O usuário ganha +1 de estágio no ataque que ele usa (a mesma expressão de `battleDamage`: `st[0] >= st[2]` → Atq, senão AtqEsp); pode repetir após a recarga até o teto +2. (+2 de uma vez seria ×2,25 permanente: provável dominante; revisão sem histórico, M6.) |
| 17 | Recuperar | Recover, Roost, Synthesis, Moonlight, Morning Sun, Soft-Boiled, Slack Off, Milk Drink, Shore Up | 328 | Suporte | O usuário cura 50% do HP máx (55% com vínculo ≥ 80, como Cura). |
| 18 | Provocar | Taunt | 363 | Suporte | Escolhe o inimigo vivo com suporte disponível (menor slot em empate); ele não pode usar suporte por 3 turnos (ataca). |
| 19 | Encanto | Charm, Growl, Feather Dance, Baby-Doll Eyes, Tickle, Screech, Metal Sound, Fake Tears, Confide | 901 | Suporte | −1 de estágio de Atq no inimigo vivo de maior `max(st[0], st[2])` (piso −2); o estágio que cai é o do ataque que ele usa. |
| 20 | Invocador | Drizzle, Drought, Snow Warning | 12 | Passiva | No início, clima por 5 turnos (se for o mesmo do clima real, dura a luta toda). Qual clima: tabela gerada `BATTLE_WX_ABILITY` (dex→chuva/sol/neve), 12 entradas (`BATTLE_WX_DEX/KIND`). |
| 21 | Força | Technician, Adaptability, Hustle, Sheer Force, Iron Fist, Tough Claws, Strong Jaw, Reckless, Guts, Skill Link, Analytic | 149 | Passiva | Os ataques do dono causam ×11/10. |
| 22 | Regenerar | Regenerator, Natural Cure, Shed Skin, Rain Dish, Ice Body, Poison Heal, Hydration | 113 | Passiva | No fim de cada turno, o dono (vivo) cura 1/16 do HP máx (mín. 1). |
| 23 | Couraça | Shell Armor, Battle Armor, Multiscale, Filter, Solid Rock, Magic Guard, Unaware, Thick Fat, Heatproof, Bulletproof, Fur Coat, Ice Scales | 112 | Passiva | O dono sofre ×9/10 de dano de ataque. |

Excluídos de propósito: Wish (cura atrasada, o motor não tem), Heal Bell/Aromatherapy (os status só chegam no passo 2), Taunt-like sem cobertura, Baton Pass/Ally Switch/Encore (dependem de troca ou de memória de ação; ficam para depois), Instruct (1 espécie), Lightning Rod/Storm Drain (25 espécies e precisa de regra de imunidade de tipo), Sandstorm/Sand Stream (sem areia no clima real).

### 1.3 Antes/depois da contagem (medido nos CSVs; "antes" bate com o relatório da etapa 2 em STATUS.md)

Opções de suporte por espécie (n → espécies):

| n | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| antes | 582 | 257 | 132 | 38 | 14 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| depois | 14 | 19 | 23 | 62 | 138 | 226 | 240 | 166 | 82 | 35 | 14 | 5 | 1 |

- **Com 1 opção de suporte: 582 → 14.** Com 2+: 443 → 1011 de 1025 (99%). Com 3+: 992.
- Passivas: espécies com 0 opção de passiva 940 → 620; com 1: 77 → 333; com 2+: 8 → 72. Com alguma troca de passiva possível (≥ 1 id): 85 → 405.
- Meta de D3 ("a maioria com 2+ opções de suporte") **cumprida com folga**; as 14 que sobram em 1 são espécies sem nenhum golpe da lista (ficam como estão).
- Cobertura por efeito: ver a coluna "Espécies" acima (recontada por um revisor independente nos CSVs: bate). As passivas novas são pequenas (112–149; Invocador, 12) porque habilidade é mais rara que golpe; é o que os dados dão.
- **Gerador:** `skill_mask` hoje só põe o suporte padrão do tipo na máscara `if not learned`; ao somar os novos aprendidos, o padrão do tipo precisa entrar **sempre** (senão 209 das 222 espécies sem suporte antigo o perdem e a contagem 582→14 deixa de valer). `resumen()` e os accessors (`& 0x3FF`, `>> 10 & 7`) também são reescritos para o layout novo.
- A etapa B repete essa contagem dentro de `tools/gen_battle.py` (resumo impresso, como já faz) e registra os números finais em "Medidas".

### 1.4 IA

Os 12 usam a mesma IA do motor (SPEC.md). Como cada Pokémon tem um único suporte, o código novo são `case`s novos no `switch (support)` de `battleChoose`, não uma lista ordenada. Condições (só afetam quem tem o efeito, ou seja, o time do jogador; rivais nunca):

1. Proteger: se o ataque inimigo mais forte contra o usuário o derrubaria (estimativa a 85%) e o usuário não tem Isca ativa.
2. Recuperar: se o usuário está abaixo de 50% do HP.
3. Chuva/Sol/Neve: no turno 1–2, se o clima ainda não é aquele e (nº de aliados favorecidos − penalizados) > (inimigos favorecidos − penalizados), pelo tipo principal.
4. Provocar: turno ≤ 3, se algum inimigo tem suporte disponível.
5. Afiar: se HP > 60%, estágio de ataque < +2 e turno ≤ 4.
6. Encanto: se o inimigo de maior `max(st[0], st[2])` está em estágio de ataque > −2.

Empates: menor slot. Suporte em recarga ou sem alvo elegível vira ataque, como hoje.

## 2. Clima

### 2.1 Fonte e tradução

`Weather.kind` (`WX_*`, weather.h) + fase do dia → clima de luta `BW_*`:

| Clima real | Condição | `BW_*` |
|---|---|---|
| `WX_RAIN` | — | `BW_RAIN` |
| `WX_SNOW` | — | `BW_SNOW` |
| `WX_STORM` | — | `BW_STORM` |
| `WX_CLEAR` | só se `dayPhase(...) == PH_DAY` | `BW_SUN` |
| `WX_CLEAR` | amanhecer/anoitecer/noite | `BW_NONE` |
| `WX_CLOUDY`, `WX_FOG` | — | `BW_NONE` |
| `WX_UNKNOWN` / `!valid` | sem dados há > 4 h (`WX_STALE_MS`, já em `weatherNow()`) | `BW_NONE` |

### 2.2 Efeito no dano (tipo do golpe = `type1` do atacante, como no motor)

| Clima | Dano ×3/2 | Dano ×1/2 |
|---|---|---|
| Chuva | Água | Fogo |
| Sol | Fogo | Água |
| Neve | Gelo | — |
| Tempestade | Elétrico | — |

O fator entra no mesmo quociente único de dano (STAB × eficácia × Reforço × Barreira × rolagem), sem novo arredondamento intermediário. Não consome o `rng`, então mesma semente + mesmo clima = mesma luta.

### 2.3 Clima de dentro da luta

- `BattleState` ganha `wx` (clima atual), `wxBase` (o do mundo) e `wxT` (turnos restantes do temporário; 0 = vale a luta toda).
- Golpes Chuva/Sol/Neve e a passiva Invocador **trocam** `wx` por 5 turnos. Ao acabar, `wx` volta a `wxBase`. Se Invocador pede o mesmo clima que `wxBase`, `wxT` = 0 (a luta toda). Vários Invocadores: vale o de maior slot. Valer "só naquela luta" é automático: `wxBase` não é gravado em lugar nenhum.
- Mesmo clima já ativo: o golpe vira ataque na IA (não é elegível); se forçado, só renova `wxT`.

### 2.4 Quem fornece o clima a cada tipo de luta

| Luta | Clima | Observação |
|---|---|---|
| Ginásio, Copa, "Lutar agora" (Rotas), `GYMBATTLE` | o ao vivo: `weatherNow()` (inválido > 4 h → `BW_NONE`) | o console `WXSET` (`gWxForce`) também vale, para testar e capturar |
| Rota automática com a placa ligada | o mesmo snapshot de `idleBuildPet`: ao vivo se `weatherNow()` válido, senão o último conhecido (abaixo) | `idleLoop` só atualiza o guardado quando o ao vivo é válido |
| Rota automática recalculada no boot (RTC) | o último conhecido, e dia/noite pelo horário `t` de cada luta | sem staleness: é a regra de D4 ("usa o último clima conhecido") |

**Decisão do usuário (M1): o último clima conhecido vale no máximo 24 h.** O snapshot guarda o carimbo (epoch local, segundos) da última leitura válida; numa luta no horário `t`, se `t - carimbo > 86400` (ou `t < carimbo`, relógio para trás: vale, não é velho), a luta é sem clima. Isso vale para o catch-up de 84 lutas e para a rota ligada sem rede.

Isso resolve a assimetria de D4: a regra de 4 h vale ao vivo; a rota offline usa o que for sabido, porque a placa não pode saber o clima de horas em que esteve desligada.

### 2.5 Último clima conhecido: onde fica e quanto custa

- **Onde:** NVS, namespace `tpidle` (o da rota), **chave nova `wx`**, `uint64_t` (`putULong64`; uma entrada de 8 B). O blob `st` (`IdleState`, 24 B) **não muda**: sem bump de `IDLE_VER`, firmware antigo ignora a chave, firmware novo sem a chave lê "desconhecido".
- **Formato:** parte baixa (32 bits): `bit0..2` = `WX_*` (0..6); `bit3` = válido; `bit4..13` = nascer do sol em minutos/5 (0x3FF = desconhecido); `bit14..23` = pôr do sol em minutos/5. Quantizar em 5 min faz o valor mudar quase só quando o clima muda; sem horário do sol, vale o padrão de `dayPhase` (6:30 e 19:30). Parte alta (32 bits): carimbo, epoch local em segundos da última leitura válida; é regravado só quando o clima muda ou quando o gravado tem mais de 6 h (no máximo ~4 gravações/dia a mais).
- **Custo em NVS:** 1 entrada (4 B de dado, 1 slot de 32 B na página). O NVS é "casi lleno" em alguns saves, então o boot já imprime `nvs=`: a etapa B mede a linha `nvs=` antes/depois.
- **Custo em desgaste de flash:** só grava quando o valor empacotado muda (clima ou, a cada poucos dias, 5 min de sol), no mesmo momento em que o blob `idle` já grava (`screenOff || dimStage >= 1 || pet.sleeping`, para não congelar a tela). Estimativa: de 2 a 8 gravações/dia.
- **Backup:** `backup.cpp` copia todas as chaves de `tpidle` (`nvs_entry_find` por namespace), então `wx` entra sozinho; a etapa B confere lendo o código, sem mudar `NS[]`.
- **Cuidados (revisão):** `idleLoad` retorna cedo se o namespace `tpidle` não existe; só se grava `wx` com a rota ligada (`region != IDLE_OFF`), para quem nunca ligou não criar o namespace. `wxDirty` separado de `idleDirty` (não regravar o blob `st` de 24 B à toa). `backup.cpp` tem `ENT_CAP = 256` e `DATA_CAP = 8192`: a etapa B confere a folga com mais uma entrada. Restaurar cópia antiga sem `wx` = "desconhecido".
- **Quem atualiza:** `idle.ino` (`idleLoop`, a cada 60 s) lê `weatherNow()`; se válido e diferente do guardado, atualiza `gIdleWx` e marca sujo.

## 3. Contratos

### 3.1 Efeitos e ids

```cpp
// battle_data.h (gerado) — EFF_* ganham: 
EFF_PROTECT = 12, EFF_RAIN, EFF_SUN, EFF_SNOW, EFF_SHARPEN, EFF_RECOVER, EFF_TAUNT, EFF_CHARM,   // suportes 12..19
EFF_WEATHER_ABILITY = 20, EFF_POWER, EFF_REGEN, EFF_ARMOR;                                       // passivas 20..23
```
Suportes válidos: ids 0..9 e 12..19. Passivas válidas: 9..11 e 20..23. `sel` continua `id + 1` (máx. 24, cabe em `uint8_t`); os valores salvos no NVS (`sksup`, `skpas`) e na ficha (`PetRec v6`) **não mudam de significado** → sem migração, sem bump de versão (`sel` antigo 1..12 segue válido).

### 3.2 Tabela gerada (`tools/gen_battle.py` → `battle_data.h`)

```cpp
// bits 0..9   : suporte, ids 0..9           (bit = id)
// bits 10..17 : suporte, ids 12..19         (bit = id - 2)
// bits 18..20 : passiva, ids 9..11          (bit = id + 9)
// bits 21..24 : passiva, ids 20..23         (bit = id + 1)
static const uint32_t BATTLE_SKILL_MASK[BATTLE_COUNT + 1] PROGMEM;   // 4104 B (era 2052: +2052 B de flash)
static const uint16_t BATTLE_WX_DEX[12];  static const uint8_t BATTLE_WX_KIND[12];   // kind = BW_RAIN/SUN/SNOW; 36 B, sem padding
static inline uint32_t battleSupportMask(uint16_t dex);   // retorna o bitfield de suporte já em "bit por opção" (18 bits)
static inline uint8_t  battlePassiveMask(uint16_t dex);   // idem passiva (7 bits)
```
`battleSupport()/battlePassive()` (padrões empacotados em `BATTLE_TBL`, 4+2 bits) **não mudam**: nenhum padrão vira efeito novo. As máscaras continuam a incluir sempre o padrão efetivo. `skills.h` troca `uint16_t`/`uint8_t` das máscaras e separa três coisas hoje misturadas em `SKILL_SUPPORT_N`: tamanho do buffer (suporte 18; passiva 1 + 7 = 8, padrão/"nenhuma" mais as opções; `skillNextSel` e `status_ui.ino` usam um buffer só, de 18), contagem de bits (o disco vira `(1u<<18)-1` e `(1u<<7)-1`) e faixa de ids e ganha `skillBitOfSupport(id)`, `skillIdOfSupportBit(bit)` (idem passiva) para não espalhar os deslocamentos. Com o disco: todos os 18 suportes e 7 passivas.

### 3.3 Motor (`battle.h`, mudança mínima) e arquivo novo `battle_wx.h`

```cpp
// battle_wx.h (novo, puro, testado no PC)
enum : uint8_t { BW_NONE = 0, BW_RAIN, BW_SUN, BW_SNOW, BW_STORM };
struct WxSnap { uint8_t kind; bool valid; int16_t sunriseMin, sunsetMin; };   // o que se sabe do mundo
uint8_t battleWxOf(const WxSnap& w, int minuteOfDay);                        // tabela 2.1
void    wxPack(const WxSnap&) -> uint32_t;  WxSnap wxUnpack(uint32_t);       // formato 2.5
void battleWxMul(uint8_t wx, uint8_t moveType, int& num, int& den);          // tabela 2.2
```
`battle.h`:
- `BattleState` ganha `uint8_t wx, wxBase, wxT;` (nenhum campo se move; `s = {}` zera).
- `BattleMon` ganha `uint8_t protectT, tauntT;` (`protectT` > 0 só no turno em que Proteger foi usado).
- **Proteger:** bloqueia todo ataque (o único dano do motor). Suportes inimigos de alvo (Provocar, Encanto, Intimidar ativo, Susto) **não** são bloqueados (só ataques). Com Isca (`followIdx`) mirando o protegido, o ataque é bloqueado igual. A IA estima o "ataque inimigo mais forte" com `battleAttackTarget`, que passa a receber o clima.
- `battleInit(..., const uint16_t* startHp = nullptr, uint8_t wx = BW_NONE)` (parâmetro novo **no fim**, com padrão: todos os chamadores atuais e testes seguem compilando). `battleGymInit(..., const uint16_t* startHp = nullptr, uint8_t wx = BW_NONE)` repassa. `battleInit` aplica `a.supportSel` só se o id (sel−1) for suporte válido (0..9 ou 12..19) e `a.passiveSel` só se for passiva válida (9..11 ou 20..23); sel 11/12 não vale como suporte nem 13..20 como passiva (teste de rejeição), depois aplica Invocadores, emite `BE_WEATHER` se `wx != BW_NONE`.
- `battleDamage` recebe o fator do clima no mesmo quociente. Assinatura: o `battleDamage` e o `battleAttackTarget` (que o chama para estimar) recebem o fator do clima; decisão exata na etapa B, mas os dois mudam juntos e os testes de dano existentes não mudam com `BW_NONE`.
- Fim de turno: contadores de `protectT`, `tauntT`, `wxT`; passiva Regenerar cura `max(1, maxHp/16)` (função própria: `battleHeal` só aceita percentual inteiro); clima volta a `wxBase` ao zerar `wxT` e emite `BE_TIMER_END` com o id do efeito que o criou (13/14/15; 20 se foi Invocador).

### 3.4 Eventos novos do log de 4 bytes (`turn, actor, type, value`; tipos 0..40 já usados)

| Tipo | Valor | `actor` | `value` |
|---|---|---|---|
| `BE_WEATHER` (41) | clima passou a `value` | slot de quem invocou (golpe/Invocador); `BATTLE_NO_SLOT` nos dois nibbles (0xFF) = clima do mundo no início | `BW_*` (0..4) |
| `BE_BLOCK` (42) | o ataque de `actor` (nibble baixo) em `target` (alto) foi bloqueado | atacante\|alvo<<4 | id do efeito (12 = Proteger) |

Reaproveitados sem mudar o formato: `BE_SUPPORT` (id do efeito 12..19, vale para todos), `BE_STAGE` (Afiar, Encanto), `BE_HEAL` (Recuperar, Regenerar), `BE_TIMER_END` (fim de Provocar, id 18; fim do clima temporário, `value` = 13/14/15 conforme Chuva/Sol/Neve; Proteger acaba no turno e não emite). Ids dos efeitos sempre cabem em `uint8_t` (≤ 23). Acréscimos de eventos por luta: no pior caso +1 por turno de clima + 1 por bloqueio; o pior caso simulado de hoje é 134 de 511, com folga. O replay (`battle_replay.h`) e a descrição de efeito (`S_SK_FX0 + id`) ganham os casos novos; `overflow` segue como hoje.

### 3.5 Rota automática

- **Um só caminho:** `IdlePet` ganha `WxSnap wx = {}` (`valid = false` por padrão: `IdlePet p;` sem `{}` existe em `idle.ino` e nos testes), preenchido por `idleBuildPet` (`idle.ino`) para a rota automática **e** para "Lutar agora" (`routes.ino`). `idleFightRun` lê `p.wx`; não recebe `BW_*` por parâmetro. `idleFightRun` calcula `battleWxOf(p.wx, minuteOfDay(t))` por luta e passa a `battleGymInit`. Em `idleAdvance` (catch-up) cada horário `t` usa o mesmo snapshot e **o seu** dia/noite.
- `IdleState` e `IDLE_VER` não mudam. Para `routes.ino` ("Lutar agora") e `gyms_battle.ino` (ginásio/Copa): `idleFightRun`/`battleGymInit` recebem o clima ao vivo (função nova `battleWxLive()` em aba `.ino` nova, que usa `weatherNow()`, `gWxForce` e `dayPhase`).

### 3.6 Arquivos

| Arquivo | Mudança |
|---|---|
| `tools/gen_battle.py` | 12 efeitos, máscara `uint32_t`, `BATTLE_WX_ABILITY`, resumo antes/depois |
| `battle_data.h` | regenerado (diff revisado: só enum, máscara, tabela pequena, 2 accessors) |
| `battle_wx.h` (novo) | clima puro (3.3) |
| `battle.h` | campos de estado, `battleInit`/dano/fim de turno, 8+4 efeitos, IA nova, 2 eventos |
| `skills.h`, `sport.h` | máscaras largas, helpers de bit, validação dos novos `sel` |
| `battle_gym.h` | parâmetro `wx` |
| `idle_battle.h`, `idle.ino` | `IdlePet.wx`, `gIdleWx` (NVS `tpidle/wx`), fornecimento do clima |
| `routes.ino`, `gyms_battle.ino` | passam `battleWxLive()` |
| `battle_wx_ui.ino` (novo; fica antes de `console`, `gyms_battle`, `idle`, `routes` na concatenação alfabética) | `battleWxLive()` (usa `weatherNow()`, `gWxForce` **e `gPhaseForce`**) e o desenho do clima. Qualquer variável que ele use (por exemplo `gIdleWx`) é definida nele ou em `TamaPoke.ino`, nunca em `idle.ino` (aba posterior). No simulador `weatherNow()` é stub inválido (`sim/stubs.cpp`): as capturas usam `WXSET` + `PHASE`. |
| `battle_replay.h`, `status_ui.ino` | eventos novos; tela de habilidades com as opções novas (lista maior: toque avança; planejar toque longo para voltar se a roda de ~7–9 opções incomodar) |
| `i18n.h`, `i18n.cpp` | textos novos só EN e PT-BR, demais `nullptr`, mesma contagem (nomes dos 12, em sequência logo após `S_REPLAY_MOXIE`; linha de efeito dos 12, em sequência logo após `S_SK_FX11` (`S_SK_FX0 + id`); 4 nomes de clima; linhas de replay de clima/bloqueio). `S_REPLAY_HELPING_HAND + id` continua valendo se os 12 nomes entrarem em sequência logo após `S_REPLAY_MOXIE` (conferido por teste). Args de formato novos declarados em `ARGS_S`. |
| `test/test_battle_wx.cpp` (novo), `test_battle.cpp`, `test_skills.cpp`, `test_battle_data.cpp`, `test_idle.cpp`, `test_i18n.cpp`, `test/Makefile` (lista explícita de `SOURCES`: incluir `test_battle_wx.cpp`; `sim_battle.cpp` fica fora do `make` padrão) | testes (4) |
| `test/sim_battle.cpp` (novo) | 10 mil lutas; equilíbrio (4) |
| `docs/battle/EFFECTS.md`, `SPEC.md`, `IDLE.md`, `STATUS.md`, `ROADMAP.md` | tabelas e regras atualizadas; Medidas e Registro aqui |

Cada arquivo **existente** recebe edição mínima; a lógica nova mora em arquivo novo ou em blocos curtos.

## 4. Checkpoints (cada um com resultado observável e validação)

| # | Resultado | Validação |
|---|---|---|
| C0 | Plano aprovado | o usuário diz "sim" à lista e às regras de clima (este doc) |
| C1 | Gerador: 12 efeitos, máscara `uint32_t`, `BATTLE_WX_ABILITY`; `battle_data.h` regenerado | rodar `python tools/gen_battle.py`; resumo impresso = números da seção 1.3; `git diff battle_data.h` só com as partes previstas; `test_battle_data` |
| C2 | `battle_wx.h` + testes | `wsl -d Ubuntu -- make -C test FILTER=wx`: tabela 2.1 (cada `WX_*` × dia/noite/crepúsculo, sem dados), tabela 2.2, pack/unpack ida e volta |
| C3 | Motor: clima, 12 efeitos, 2 eventos, IA | testes: cada efeito isolado (estágios, cura, prioridade, bloqueio, Provocar, Regenerar, Couraça, Força); clima: chuva muda Água/Fogo, sol/neve/tempestade, temporário volta ao base, Invocador igual ao do mundo dura tudo; mesma semente+clima = mesmo log; luta sem clima e sem sel novo **idêntica** à de antes (golden: vitória e nº de eventos de N sementes fixas, medidos antes de mexer) |
| C4 | `skills.h`/tela de habilidades com as opções novas | `test_skills`: máscaras, listas de opções, `skillNextSel` circular com 18/7; sel antigo (1..12) continua válido; disco libera 18/7 |
| C5 | Rota offline com último clima | `test_idle`: catch-up com snapshot CLEAR dá `BW_SUN` de dia e `BW_NONE` de noite no mesmo lote; sem snapshot, sem clima; `IdleState` continua 24 B; pack/unpack da chave `wx`; leitura sem a chave |
| C6 | Textos EN/PT-BR | `python tools/test_i18n_formats.py`, `test/test_tools.py`, `test_i18n` (mesma contagem por idioma; CP437; escapes octais) |
| C7 | Simulação de 10 mil lutas registrada em "Medidas" | ver abaixo |
| C8 | Firmware compila | `arduino-cli` no WSL com `--warnings=all`, sem aviso novo; flash e RAM medidos antes/depois (esperado +≈2,1 KB da máscara, +código) e linha `nvs=` não aplicável sem placa (declarado "não provado") |
| C9 | Capturas no simulador | `sim/build/tamapoke_sim.exe --headless --shots DIR --cmd "WAIT 1500;DEMO;LANG 6;WXSET ...;...;SHOT x;QUIT"`: tela de habilidades com opções novas; uma luta com clima (replay) |
| C10 | Revisão sem histórico do código; commit | revisor novo recebe só os caminhos e os contratos; correções; commit no branch `claude/fase6-efeitos-clima-ac0f04` (sem merge, sem push) |

### Simulação (C7)

`test/sim_battle.cpp` (PC), semente fixa, 10 000 lutas por cenário:
1. **Linha de base** sem clima e sem efeito novo: reproduzir ~50% de A vs B do roadmap (A vence 50,2%; 5,7 turnos; 1,6% no turno 30) como sanidade.
2. **Cada efeito novo** (12 cenários): um time de 3 com o efeito escolhido nos 3 (ou no 1 + 2 padrão) contra um time-controle; a taxa de vitória do efeito vs. a linha de base. **Critério "dominante":** > 58% de vitória contra o controle, ou +8 pontos sobre o controle sem efeito. Falhou → recalibrar o valor (1.2) e repetir.
3. **Clima:** 4 climas × times Água/Fogo/Gelo/Elétrico contra neutros: o favorecido ganha mais que o neutro mas não > 70%.
4. **Ginásio de time bem montado:** o cenário do MENU.md (3 tipos variados, forma final/intermediária, genes 100, treino 60, níveis 30 e 60, contra os 8 ginásios de Kanto e Johto com `menuGymFoeLevel`), **sem clima** e com cada um dos 5 climas; vitória entre 30% e 60% em cada. Fora disso = alerta no doc (não se esconde).
5. **Economia (M5):** rodar `test/econ_week.cpp` com e sem clima e registrar pontos/dia (limites do questionário: ≤ ~103 e ≥ ~30), já que o clima muda a taxa de vitória da rota.
6. Nº máximo de eventos por luta e nº de lutas que passam do turno 30.

## 5. Riscos

| Risco | Tratamento |
|---|---|
| Proteger/Afiar/Encanto quase universais (1005/857/901 espécies) viram a "escolha obrigatória" | simulação por efeito (critério de dominante); valores iniciais conservadores; só afetam o time do jogador |
| Máscara 16→32 bits muda `battle_data.h` (+2 KB flash) e a assinatura de accessors | `test_battle_data`, `test_skills`; flash medido; sem mudança em NVS/SD |
| Nova passiva/suporte com `sel` já salvo | ids antigos não mudam; `skillResolve*` já devolve ao padrão se o `sel` não vale |
| Clima muda o equilíbrio de todas as lutas | cenário 4 da simulação por clima; critério 30–60% |
| NVS cheio | 1 chave de 4 B; medir `nvs=` na placa (declarado não provado sem a placa) |
| Clima mexe na economia | item 5 da simulação |
| Log estourar 511 | pior caso medido na simulação |
| Roda de 7–9 opções fica lenta na tela | decidir na etapa B se entra toque longo para voltar; senão fica como está e é registrado |
| Duas sessões mexendo no repositório (acabamento) | só arquivos listados; nada de revert alheio; `git status` antes de commitar |

## 6. Pronto quando

Plano aprovado; testes de PC, i18n e compilação passam; simulação registrada neste doc em "Medidas"; capturas no simulador da tela de habilidades e de uma luta com clima. Entrega final separa feito/provado, não provado (placa), não feito e bloqueios.

## Revisão independente (antes de codar)

Revisor `general-purpose` novo, só com o caminho do doc e critérios (modelo padrão do host). A paráfrase bateu com o plano. As contagens da seção 1.3 foram recontadas nos CSVs: batem (menos Recuperar, ver A2). Achados e destino:

- **A1 (alto)** buffers e contagem de bits de `skills.h` misturados em `SKILL_SUPPORT_N` → corrigido em 3.2.
- **A2 (alto)** Wish contado em Recuperar mas excluído → Wish saiu; Recuperar 365→328; histograma 6/7/9/10/11 corrigido (totais de topo iguais).
- **A3 (alto)** `skill_mask` só punha o padrão do tipo sem aprendidos → nota na seção 1.3.
- **M1** clima offline sem idade → um só caminho (`IdlePet.wx`) e **decisão pendente com o usuário**.
- **M2** ordem das abas e `gPhaseForce`/stub do simulador → seção 3.6.
- **M3** namespace `tpidle` só com rota ligada, `wxDirty`, limites do backup → seção 2.5.
- **M4** `S_SK_FX0 + id` contíguo → seção 3.6.
- **M5** economia → item 5 da simulação.
- **M6** Afiar +2 provável dominante e Encanto por `max(st0, st2)` → Afiar +1 por uso, Encanto −1, mesma expressão de `battleDamage`.
- **B1** tabela de clima 36 B sem padding; **B2** rejeição de `sel` fora da faixa; **B3** IA como `case`s; **B4** `IdlePet.wx = {}`; **B5** `startHp = nullptr` em `idleFightRun` e `SOURCES` do Makefile: incorporados (B5 no texto de 3.3/3.5; o Makefile lista `test_battle_wx.cpp`).
- Faltou/ambíguo: a fonte do clima (resolvida: `IdlePet.wx`), Proteger × suportes com alvo (resolvido em 3.3), `BE_WEATHER` com 0xFF (resolvido em 3.4).

## Medidas (etapa B)

Fonte: `test/sim_battle.sh` (WSL) → `test/build/sim_fase6.txt`; 10 000 lutas por cenário, semente fixa. Constantes finais = as do plano (nenhuma recalibração ficou): `BATTLE_WX_MARGIN=1`, `BATTLE_COOLDOWN=4`, `BATTLE_PROTECT_COOLDOWN=4`, `BATTLE_RECOVER_PCT=50`, `BATTLE_WX_TURNS=5`.

**Regressão (golden).** 3000 lutas com `sel=0` e `BW_NONE`: vitória e log idênticos entre o motor do HEAD e o novo (`cmp`: idêntico).

**1. Base.** A vence 49,8% (sem clima, sem efeito novo).

**2. Efeitos** (suporte: contra "só ataca"; passiva: contra a padrão da espécie). Nenhum passa do critério de dominante (> +8 pts):

| Efeito | Δ pts | | Efeito | Δ pts |
|---|---|---|---|---|
| Proteger | +1,9 | | Invocador | +3,7 |
| Chuva | −0,9 | | Força | +2,6 |
| Sol | −0,4 | | Regenerar | +4,9 |
| Neve | −0,8 | | Couraça | +5,2 |
| Afiar | −12,2 | | | |
| Recuperar | +3,1 | | | |
| Provocar | −12,7 | | | |
| Encanto | −6,8 | | | |

**Achado honesto:** contra "só ataca" (suporte desligado), todos os suportes **antigos** já são negativos (−3 a −26; Treinar é +4,0). Contra o suporte padrão da espécie, os novos ganham +1,7 a +19,1. Ou seja: os novos não são dominantes, mas também não superam "não usar suporte" (exceto Recuperar e Proteger, por pouco). Não foi recalibrado para não mexer nas lutas existentes; fica registrado como dívida de balanceamento dos suportes antigos.

**3. Clima** (time do tipo favorecido contra neutros): Chuva/Água 64,0% (+17,2), Sol/Fogo 69,1% (+23,6), Neve/Gelo 69,5% (+18,2), Tempestade/Elétrico 60,9% (+14,0); penalizados: Chuva/Fogo 20,9% (−24,8), Sol/Água 19,9% (−25,9). Todos os favorecidos ≤ 70% (Neve 69,5% e Sol 69,1% rente ao teto).

**4. Ginásios de Kanto** (10 times × 8 ginásios × 125 sementes): sem clima 37,5% (Nv30) / 46,3% (Nv60); os 4 climas 37,3–43,0% / 47,0–49,9%. Todos dentro de 30–60%.

**5. Rota (`idleFightRun`, Nv30):** vitória r0 76,9–81,9%, r3 68,4–78,7%, r6 57,3–67,7% (pior caso: sol na região 6, 64,6→57,3). Os pontos por vitória não dependem do clima; `test/econ_week.cpp` **não foi rodado com clima** (não provado): a economia só muda pela taxa de vitória, dentro da faixa acima.

**6. Log:** máximo 217 eventos (limite 511); 1,03% das lutas (9432 de 920 000) chegam ao turno 30.

## Decisões da etapa B

- Clima do último conhecimento vale até 24 h (aprovado pelo usuário), chave `wx` (uint64) no namespace `tpidle`; `IdleState` e `IDLE_VER` não mudaram.
- Espécies e rivais não ganham os efeitos novos; só opções da tela de habilidades.
- Texto de Recuperar: "cura metade do HP total" (50%).
- Capturas finais em `docs/battle/img/fase6/`.

## Revisão independente do código (etapa B)

Revisor `general-purpose` novo, sem histórico, só leitura (sem compilador no ambiente dele: `NOT_RUN` para testes; os testes rodaram aqui). Conferiu bits da máscara, ids de i18n, pack `uint64`, ordem das abas, buffers, determinismo e NVS: sem divergência. Achados e destino:

- **Provocar durava 2 turnos, não 3** → `tauntT = 4` (o tick do turno de uso resta 1); teste ajustado; simulação rodada de novo.
- **`battleWxNote` com carimbo gravado no futuro** (RTC voltou) marcava "mudou" → comparação `now < salvo || now - salvo > 6 h`.
- **Clima ao vivo vale para todas as lutas de um catch-up** (carimbo 0 = sem limite): aceito e registrado; só dia/noite variam por `t`. `IdlePet.wxFixed` (clima fixo de "Lutar agora") existe e fica documentado aqui.
- **`wxDirty` marca `idleDirty` e regrava o blob `st` de 24 B**: aceito (só com rota ligada e quando o clima muda ou o carimbo passa de 6 h).
- **Encanto** ignora inimigos já em −2 e escolhe o maior ataque entre os demais (mais sensato que o texto do plano; registrado).

## Registro / Conferido

- **Testes de PC:** `make -C test` = 546 testes, 546 passam (inclui `test_battle_wx` e o de replay com `BE_WEATHER`/`BE_BLOCK`); golden de 3000 lutas sem clima/sel novo idêntico ao HEAD.
- **i18n:** `tools/test_i18n_formats.py` OK (684 ids, 9 idiomas). `test/test_tools.py`: 36 de 40 passam; as 4 falhas (`gen_dex`, `gyms.h` e `megas.ts` por CRLF, shebang de `dex_data.py`) são de arquivos que esta tarefa não tocou (não conferidas no HEAD limpo: "não provado" que sejam pré-existentes).
- **Firmware** (arduino-cli, WSL, `--warnings=all`, esp32s3 16M/OPI): HEAD 2 200 439 B de flash (69%), RAM 79 788 B; novo 2 207 743 B (70%), RAM 79 844 B → **+7 304 B de flash, +56 B de RAM**; os 34 avisos distintos são os mesmos nos dois (diff vazio). O build novo foi feito antes de duas correções de uma linha (Provocar `tauntT=4`, comparação do carimbo em `battleWxNote`); elas passaram nos testes de PC, mas **não foram recompiladas no firmware**. Placa/NVS (`nvs=`): não provado, sem placa; nada foi gravado.
- **Simulação:** Provocar após a correção: mesma taxa (56,0%); demais números inalterados.
- **Conferido:** `tools/gen_battle.py`, `battle_data.h` e `skills.h` (bits da máscara: suporte id 0..9→bit id, 12..19→id−2; passiva 9..11→18..20, 20..23→21..24); `battle_wx.h`, `idle.ino` e `battle_wx_ui.ino` (chave `tpidle/wx`, uint64 = 32 bits empacotados + carimbo de 32); `i18n.h`, `i18n.cpp`, `status_ui.ino` e `gyms_battle.ino` (ids contíguos `S_SK_FX12..23`, `S_REPLAY_PROTECT..ARMOR`); `battle.h`, `battle_replay.h` e `gyms_battle.ino` (`BE_WEATHER`=41, `BE_BLOCK`=42, `wx` = `BW_*`).
