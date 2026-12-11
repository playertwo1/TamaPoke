# Plano: F11-C - Surto raro, clima regional e encontros por horario (Onda 11A)

**Fonte:** [F11-C](../battle/fase11/F11-C-SURTO-HORARIOS.md), D8 do [questionario](../questionario/2026-12-08-fase11.md).
**Abordagem:** logica pura em `daypart.h` e `outbreak.h`; `idle_battle.h`/`team.h` so leem campos novos de `IdlePet` (nos valores padrao, o comportamento e identico ao de hoje); `outbreak.ino` guarda o estado em NVS `"tpidle"/"ob"` (namespace ja coberto por `backup.cpp`).

## Regras globais
- `.ino` sao concatenados (TamaPoke.ino primeiro, depois alfabetico). Funcao nao-`static` em `.ino` sem parametros default. Tipos usados em assinatura precisam estar incluidos em `TamaPoke.ino`.
- Textos so PT-BR, CP437 de 1 byte com escape octal (sem til: "Manha", "amanha"); toda string com `%` entra em `EXPECTED[]` de `test/test_i18n.cpp`.
- 0 B de arte nova; flash < 80%; nenhum aviso novo. Nada de gravar na placa, commit ou push pelos workers.
- `rg` sempre com uma pasta/arquivo no fim (sem caminho ele trava lendo stdin).
- `dagon/` e uma worktree de outra pessoa: nao ler nem editar.

## Decisoes de implementacao
1. **Faixa do dia:** Manha 6-11h, Dia 12-17h, Tarde 18-20h, Noite 21-5h; sem relogio = Dia. **Dia = pool de hoje, sem mudanca.** Nas outras, cada um dos 3 rivais do no SELVAGEM tem 60% de virar uma especie da regiao com tipo 1 da faixa (mesmo bioma da rota quando ela tem bioma). Sem candidato, fica o original. Treinadores e lider nao mudam.
2. **Clima regional:** vale nas Rotas so quando o clima real da luta daria `BW_NONE` (chuva/sol/neve/tempestade reais mandam). Deterministico por (regiao, dia).
3. **Surto:** 1 por bloco de 7 dias (`block = dia / 7`); comeca no dia 2..5 do bloco, dura 1..2 dias, avisado 1..2 dias antes. Regiao sorteada entre as desbloqueadas e especie `R_RARO` basica da regiao, de preferencia fora da fazenda; sorteados e gravados uma vez por bloco.
4. **Encontro:** surto ativo na regiao: 60% de trocar `foes[0]` do no selvagem pela especie do surto (tambem nas rotas novas).
5. **Vaga bonus:** vencer no selvagem com a especie do surto entre os lutadores, com vaga livre, SD ok, fazenda com espaco e especie fora da fazenda/pet -> recruta SEM `teamStampRecruit`, 0 pts. 1 por surto, gasta so depois que a ficha foi gravada. Relogio que volta ate 4 blocos nao devolve a vaga.
6. **Individuo do surto:** 6 genes em 100..110 e shiny 1/16 (recrutas normais: 90..110, nunca shiny).

## Contrato A - `daypart.h` (puro)
```cpp
enum : uint8_t { DP_MORNING = 0, DP_DAY, DP_DUSK, DP_NIGHT, DP_COUNT };
constexpr uint8_t DP_SWAP_PCT = 60;
static inline uint8_t dpOf(uint32_t localEpoch);              // 0 = sem relogio -> DP_DAY
static inline bool dpTypeFits(uint8_t dp, uint8_t type);      // DP_DAY: sempre true
// MORNING: GRASS BUG FLYING NORMAL FAIRY; DUSK: FIRE GROUND ROCK FIGHTING; NIGHT: DARK GHOST POISON PSYCHIC ICE
static inline void dpApply(uint8_t dp, uint8_t region, int8_t biome, uint32_t seed, int16_t foes[3]);
// so troca foes[i] != 0; os 3 continuam distintos; DP_DAY nao toca em nada; usa battleType1() e idleCandidate()
static inline uint8_t dpRegionWx(uint8_t region, uint32_t day);  // BW_NONE 60%, SUN 20%, RAIN 15%, SNOW 5%; day==0 -> BW_NONE
```
## Contrato B - `outbreak.h` (puro)
```cpp
constexpr uint8_t OB_VER = 1, OB_BLOCK_DAYS = 7, OB_ENC_PCT = 60, OB_SHINY_DEN = 16, OB_GENE_MIN = 100;
enum : uint8_t { OB_NONE = 0, OB_WARN, OB_ACTIVE };
struct ObState { uint8_t ver, region /*0xFF = nenhum*/, start /*2..5*/, len /*1..2*/, warn /*1..2*/, seen /*bit0 aviso, bit1 ativo*/;
                 int16_t dex; uint32_t seed, block, bonusBlock; };   // static_assert(sizeof == 20)
obDefaults(ObState&, uint32_t seed); bool obValid(const ObState&);
bool obLoadBlob(ObState&, const void*, size_t, bool* migrated); size_t obSaveBlob(const ObState&, void*, size_t);
bool obRoll(ObState&, uint32_t epoch, uint8_t unlocked, const uint8_t* farmReg /*pode ser nullptr*/, int16_t petDex);
     // so sorteia se epoch != 0, unlocked >= 1 e o bloco mudou; zera seen; true = mudou (gravar)
uint8_t obPhase(const ObState&, uint32_t epoch);              // epoch de outro bloco ou 0 -> OB_NONE
uint8_t obDays(const ObState&, uint32_t epoch);               // WARN: dias ate comecar (1..2); ACTIVE: dias que restam contando hoje (1..2); senao 0
bool obBonusFree(const ObState&, uint32_t epoch);             // so com OB_ACTIVE
void obMarkBonus(ObState&);                                   // bonusBlock = block
```
## Contrato C - `idle_battle.h` / `team.h`
- `IdlePet` ganha (com default): `uint8_t daypart = DP_DAY; uint32_t wxDay = 0; uint8_t obRegion = 0xFF; int16_t obDex = 0; bool obBonus = false;` (`obDex` so e != 0 com surto ATIVO; `obBonus` ja considera vaga livre + fazenda com espaco).
- `TeamRec` ganha `uint8_t special = 0` (bit0 `TEAM_SP_OUTBREAK`, bit1 `TEAM_SP_BONUS`). `IdleFight` ganha no fim `bool obBonus = false`.
- `team.h`: `teamMakeSpecial(PetRec& r, uint32_t seed)` (6 genes 100..110, `r.shiny = hash % OB_SHINY_DEN == 0`).
- Testes antigos (golden de rotas/trilha/energia) continuam identicos.
## Contrato D - `outbreak.ino` (sem defaults)
`ObState gOb` e `int8_t gDpForce = -1` em `TamaPoke.ino`. `bool obSave(); void obBoot(); uint32_t obNow() /* gEnergyClockOk ? energyClockNow() : 0 */; void obLoop() /* 60 s */; void obFillPet(IdlePet &p); void obBonusTaken(); uint8_t obDaypart(); void obNotice() /* toast unico por fase na tela principal */; bool obBanner(char *buf, size_t cap) /* texto para a UI, false = sem surto */; void obConsole(const String &line);`
