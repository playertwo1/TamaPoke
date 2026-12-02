# STATUS — tela de status e habilidades (etapa 2 do menu novo)

Etapa 2 de [`docs/questionario/2026-12-02-menu-atividades.md`](../questionario/2026-12-02-menu-atividades.md) (valem D5, D16, D17, D18, D20 e os Riscos). Parte de `square` com a etapa 1 pronta ([MENU.md](MENU.md)). Não mexe em `fun.ino` nem no xadrez (etapa 3).

## Objetivo

1. A página 1 "Batalha" da ficha do pet (`renderCardStats`) vira a tela de status e habilidades; tocar num Pokémon da Fazenda abre a **mesma** tela para ele.
2. Mostra nível, tipos, os 6 atributos de luta (fórmula de [SPEC.md](SPEC.md)), genes, treino, vínculo, o suporte e a passiva em uso (uma linha de efeito cada) e deixa trocar.
3. Troca só entre o que a espécie aprende nos jogos e está mapeado para os 12 efeitos ([EFFECTS.md](EFFECTS.md)). O **disco de habilidade rara** (já existe como item, etapa 1) libera, para aquele Pokémon, qualquer suporte ou passiva do MVP. O ataque segue fixo.
4. A escolha vale em toda luta: ginásio, Copa, rota na hora e rota automática.

## Contratos

### C1. Codificação da escolha (`sel`)
Um byte por slot. `0` = padrão da espécie (nunca escolheu). `n >= 1` = efeito de id `n - 1`. `skillSelOf(id) = id + 1`.
Dois slots: `supportSel` (efeito 0..9; o 9 Intimidar vale como suporte ativo, como no padrão por tipo de Fantasma/Sombrio/Venenoso) e `passiveSel` (efeito 9..11). Fora disso o motor ignora e usa o padrão.

### C2. Tabela gerada (`battle_data.h`, `tools/gen_battle.py`)
```cpp
// bits 0..9  : suporte (efeito de id 0..9) que a espécie pode usar
// bits 10..12: passiva (efeito de id 9 + (bit-10))
static const uint16_t BATTLE_SKILL_MASK[BATTLE_COUNT + 1] PROGMEM;   // 2052 B
static inline uint16_t battleSupportMask(uint16_t dex);   // bits 0..9
static inline uint8_t  battlePassiveMask(uint16_t dex);   // bit k = efeito 9+k, k 0..2
```
- Fonte: `pokemon_moves.csv` e `pokemon_abilities.csv` da PokeAPI (qualquer grupo de versão / método, ocultas incluídas), cruzados com as mesmas listas `SUPPORT` e `PASSIVE` que o gerador já usa. Formas alternativas usam a espécie base (dex 1..1025).
- A máscara **sempre inclui o padrão efetivo** da espécie (suporte: o de `battleSupport`, ou o do tipo se a espécie não aprende nenhum; passiva: a de `battlePassive` se houver). Assim o padrão é sempre uma das opções.
- Dex fora de 1..1025: máscara 0.
- `PROGMEM`: no ESP32 é vazio; o cabeçalho ganha `#ifndef PROGMEM / #define PROGMEM` para o PC. As leituras são diretas, como em `BATTLE_TBL`.
- O gerador imprime: bytes da tabela, nº de espécies com 1 opção de suporte, com 0/1 opção de passiva e com as duas "vazias" (Riscos do questionário). Os números vão para este arquivo (seção Medidas).

### C3. Lógica pura (`skills.h`, testada no PC)
```cpp
uint8_t skillSupportDefault(uint16_t dex);          // suporte padrão efetivo (battleSupport ou do tipo); EFF_NONE se dex inválido
uint8_t skillPassiveDefault(uint16_t dex);          // EFF_NONE se não tem
uint16_t skillSupportMask(uint16_t dex, bool disc); // disc: todos os bits 0..9
uint8_t  skillPassiveMask(uint16_t dex, bool disc); // disc: 0b111
uint8_t  skillSupportOptions(uint16_t dex, bool disc, uint8_t out[10]); // n; padrão primeiro, depois ids crescentes
uint8_t  skillPassiveOptions(uint16_t dex, bool disc, uint8_t out[3]);  // n; padrão (se houver) primeiro
uint8_t  skillResolveSupport(uint16_t dex, uint8_t sel, bool disc); // efeito em uso: sel se válido (na máscara), senão o padrão
uint8_t  skillResolvePassive(uint16_t dex, uint8_t sel, bool disc); // idem; EFF_NONE se sem padrão e sel inválido
uint8_t  skillNextSel(uint16_t dex, uint8_t sel, bool disc, bool passive); // próximo da lista circular, como sel (0 se cai no padrão)
uint8_t  skillAthleteSel(uint16_t dex, uint8_t sel, bool disc, bool passive); // sel já validado para pôr no Athlete (0 se igual ao padrão ou inválido)
struct SkillStats { uint16_t hp, atk, def, spa, spd, spe; };
SkillStats skillStats(const Athlete& a, uint16_t level);  // a MESMA conta de battleInit (ver C4)
```
Validação é preguiçosa: nada é apagado quando a espécie muda (evolução); uma escolha que deixou de valer volta ao padrão só na leitura. O disco, uma vez usado, não se perde.

### C4. Motor
- `Athlete` (sport.h) ganha `uint8_t supportSel, passiveSel;` no fim (os inicializadores `{dex,100,100,100,0,0,0,false}` deixam `0` = padrão; nenhum código muda de comportamento).
- `battle.h`: a conta de atributos sai de `battleInit` para `battleStatsOf(const Athlete&, uint8_t lv, uint16_t& hp, uint16_t st[5])` (mesma aritmética, mesmos truncamentos); `battleInit` e `skillStats` usam ela. Depois dos padrões, `battleInit` aplica `a.supportSel` se `1 <= sel <= 10` e `a.passiveSel` se `10 <= sel <= 12` (ids 9..11). O motor **não** conhece o disco nem a máscara: quem monta o `Athlete` (petAthlete, farmAthlete) passa o `sel` já validado por `skillAthleteSel`. Rivais (ginásio, Copa, rota) ficam sem escolha.
- Efeito: ids `0..9` suporte, `9..11` passiva — o mesmo `battleSupport`/`battlePassive` de hoje, só trocados por slot.

### C5. Persistência
**Pet (NVS "tamapoke")**: `sksup` (uchar), `skpas` (uchar), `skdsc` (bool, disco usado). Campos `Pet::supportSel, passiveSel, skillDisc`. Ausentes = 0 (save antigo lê normal). `hatch()` zera os três (indivíduo novo). `exportRec`/`importRec` levam os três. `backup.cpp` ganha as 3 chaves em `backupPetRec` (restaurar do backup dentro da fazenda).

**PetRec v6** (`PET_REC_VER 6`): campos novos no **fim**, depois de `megaUntil`:
```cpp
uint8_t supportSel, passiveSel;  // v6: C1
uint8_t skillDisc;               // v6: 1 = usou o disco de habilidade nele
uint8_t skillRsv;                // v6: reservado (0); tapa o preenchimento, para sizeof = V5 + 4
#define PET_REC_V5_SIZE offsetof(PetRec, supportSel)
static_assert(sizeof(PetRec) == PET_REC_V5_SIZE + 4, ...)
```
Os tamanhos de arquivo v1..v6 são todos distintos (`static_assert` no teste). `readRec` (farm.cpp) ganha `n == PET_REC_V5_SIZE ? 5`; lê só `n` bytes, o resto fica 0 pelo `memset`. `farmLoad` já reescreve fichas `ver < PET_REC_VER` pela versão atual: continua valendo (v5→v6 com os campos 0). `r.ver >= 6` guarda toda leitura dos campos novos. `writeRec` segue escrevendo `sizeof(PetRec)` pelo FARM_TMP + rename; `farmRecoverTmp` lê pelo mesmo `readRec`, então uma v6 meio-gravada se recupera.
- Limitação conhecida: firmware **antigo** não lê ficha v6 (o tamanho não bate) e a ignora na fazenda; os arquivos não se perdem. Não se grava nada na placa aqui.
- Fichas novas (`teamMakeRec`, `exportRec`, `backupPetRec`) saem com `ver = PET_REC_VER` e os campos 0 ou preenchidos.
- A migração é testada no PC com os tamanhos reais: arquivo v5 (64 B) → leitura em `PetRec` → v6 com campos 0, v1..v4 igual, tamanho inválido recusado. Como `readRec` está em `farm.cpp` (precisa de SD), a decisão pura do tamanho vai para `petRecVersionOfSize(size_t)` em `pet.h`, usada por `readRec`.

### C6. Quem monta o Athlete
`petAthlete()` e `farmAthlete()` (gyms*.ino): `a.supportSel = skillAthleteSel(dex, sel, disc, false)`, idem passiva. É o único ponto: ginásio, Copa, rota na hora e `idleBuildPet` passam por eles. `recruta` (`teamMakeRec`) e rivais ficam 0.

### C7. Tela
- **Ficha do pet, página 1** (`renderCardStats` sai de `screens.ino`, vai para `status_ui.ino`, que desenha com um `StatusView` {dex, nível, genes, treino, vínculo, mega, sels, disco, apelido} preenchido do `pet` ou do `farmRec`).
- **Fazenda**: tocar na grade abre a tela de status do Pokémon (agora o primeiro nível do detalhe); o botão "Cuidar" abre o detalhe de hoje (frutas, favorito, trazer). Tocar fora do detalhe volta ao status; tocar fora do status volta à grade.
- Tocar na linha do suporte ou da passiva passa à próxima opção (C3 `skillNextSel`), grava (pet: `pet.markDirty()`; fazenda: `farmPeek` → alterar → `farmPut`). Botão "Disco" aparece só com `bag[ITEM_ABILITY_DISC] > 0` e sem disco usado: gasta 1 disco e marca `skillDisc`.
- Na mochila/loja, usar o disco avisa "Use na tela de status" (`S_DISC_SOON` muda de texto; sem nova chave).
- Atributos: HP, Atq, Def, AtqEsp, DefEsp, Vel de `skillStats`; se `mega`, mostra com o ×115/100, como a luta.
- Textos novos só em EN e PT-BR (CP437, escapes octais); os outros 7 idiomas `nullptr`, mesmo número de entradas. Nomes de efeito reutilizam `S_REPLAY_HELPING_HAND..S_REPLAY_MOXIE` (ids 0..11 em ordem, conferido por teste).

## Revisão independente (subagente sem histórico, antes de codar) e o que mudou no plano

A paráfrase do revisor bateu com o plano. Achados aceitos:
- **A1 (alto)**: `writeRec` gravava `sizeof(PetRec)` com o `ver` do registro; uma ficha lida como v5 e regravada (fruta, troca de habilidade) sairia com 68 B e `ver=5`, e `readRec` a recusaria. Correção: `writeRec` grava uma cópia com `ver = PET_REC_VER`. Teste: ficha v5 lida → `farmWriteImage` → relida como v6.
- **A2 (alto)**: o `farmLoad` não regrava mais toda a fazenda no boot. Só regrava as `ver < 5` (como já fazia para as antigas); v5 fica como está e sobe para v6 quando for gravada. O rollback para firmware antigo só perde o que foi tocado. O `skillRsv` não é obrigatório (3 campos já dão 68 B); fica só para não haver padding sem nome.
- **A3**: `readRec` passa a usar duas funções puras em `pet.h`, testadas byte a byte: `petRecVersionOfSize(size_t)` e `petRecFromBytes(const uint8_t*, size_t, PetRec&)` (zera, copia `n` bytes, confere `ver`, `speciesId`). Offsets v1..v6 conferidos pelo revisor: 48, 52, 56, 60, 64, 68.
- **A5**: `hatch()` zera os três campos; `evolve()` os mantém; `becomeVacant`/soltar não importa (o próximo indivíduo vem de `hatch`/`importRec`). `load()` usa 0 se a chave não existe. `backupPetRec` ganha `sksup`, `skpas`, `skdsc`.
- **A6**: o padrão efetivo de suporte (`battleSupport` → senão `battleDefaultSupport(type1)`) vira `battleSupportOf(dex)` em `battle.h`, usada por `battleInit` e por `skills.h`.
- **A7**: formas alternativas: o gerador ignora ids > 1025, como hoje (não há dex de forma). `PROGMEM` fica com `#ifndef` por pedido do usuário.
- **A8**: os membros novos de `Athlete` levam `= 0` (sem `-Wmissing-field-initializers`).
- **A9**: gasto do disco: grava primeiro a ficha com `skillDisc`, depois baixa a mochila (o pior caso é perder um disco, não ganhar um).
- Falta definida: lista circular da passiva = `[padrão ou nenhuma (sel 0), demais ids]`; a lista do suporte = `[padrão (sel 0), demais]`. `skillStats` repete o clamp de nível 1..100.
- Estados: ovo/vazio abrem a ficha como hoje (a ficha não abre com ovo); SD ausente (`farmRecOk` falso) mostra a tela sem trocas. O conteúdo antigo da página 1 (aguante, vitalidade, resistência, peso, passos): o treino fica como linha "Treino", peso e passos passam para a página de progresso (`renderCardProgress`) se couberem; as strings `S_FX_*_FMT` ficam (outros usos) e `S_STEPS_FMT` segue em uso.
- Registrar `test_skills.cpp` no `test/Makefile` e (se houver lista) no simulador.

## Divisão de trabalho e modelos

| Parte | Quem | Verificação do coordenador |
|---|---|---|
| Gerador (C2) | subagente haiku | rodar o script, comparar com os casos de DATA.md, contar tamanhos, ler o diff do `.h` |
| Textos EN/PT (inserção em `i18n.h/.cpp`) | subagente haiku | `test_i18n_formats.py`, `test_i18n`, contagem de entradas por idioma, ler os escapes |
| Testes (`test_skills.cpp`, migração de PetRec) | subagente haiku, contra os contratos acima | rodar, e conferir que falham se a lógica quebrar (mutação manual) |
| `skills.h`, motor, `Pet`, `PetRec`, `farm.cpp`, telas, simulador | coordenador | — |

Modelos usados: ver a seção Registro, ao fim.

## Riscos e testes

| Risco | Cobertura |
|---|---|
| Migração do `PetRec` num cartão com fazenda antiga (o maior) | `petRecVersionOfSize` + teste byte a byte com um v5 sintético de 64 B; `static_assert` de tamanhos distintos; `farmLoad` regrava a v6 por tmp+rename (caminho já existente) |
| Ficha v6 em firmware antigo | documentado (acima); sem como evitar sem não subir a versão, que o questionário (D18) pede |
| Escolha inválida após evoluir | `skillResolve*` volta ao padrão; testado |
| Motor mudar por efeito colateral | `battleStatsOf` extraída sem mudar a conta: todos os testes de `battle`, `battle_gym`, `menu` e `idle` passam sem alteração; teste novo compara `skillStats` com `BattleMon` de `battleInit` para muitas espécies/níveis |
| Escolha não chegar a toda luta | teste: `Athlete.supportSel/passiveSel` mudam `BattleMon.support/passive`; leitura de código dos 4 pontos (gyms_battle, idle, rotas, Copa) |
| Texto novo com formato errado | `tools/test_i18n_formats.py`, `test_i18n` |
| Mais de 1 opção só em parte das espécies (Riscos do questionário) | número medido e registrado em Medidas |

## Medidas

Saída do gerador (`python tools/gen_battle.py`, PokeAPI, 1025 espécies; conferida rodando de novo):

- `BATTLE_SKILL_MASK`: 2052 bytes (2 × 1026), em flash.
- **582 de 1025 espécies (57%) têm só 1 opção de suporte**; 578 delas também têm 0 ou 1 passiva ("troca vazia" nos dois slots sem o disco). Passivas possíveis: 0 em 940 espécies, 1 em 77, 2 ou mais em 8, ou seja, a troca de **passiva** só existe de fato para 8 espécies sem disco; a passiva é, na prática, o que o disco libera.
- Opções de suporte (n → espécies): 1 → 582, 2 → 257, 3 → 132, 4 → 38, 5 → 14, 6 → 1, 7 → 1.
- Sinal de alerta dos Riscos do questionário ("muitas espécies com 1 ou 2 opções") confirmado: 839 de 1025 têm no máximo 2 opções de suporte. Mais opções só chegam com os efeitos novos da Fase 6.
- A tela mostra a seta de troca só onde há mais de uma opção; sem opção, a linha fica sem seta.

## Registro

Modelos: o coordenador (Claude Sonnet 5.5) fez `skills.h`, o motor, `Pet`/`PetRec`/`farm.cpp`, as telas e o simulador; a revisão do plano foi de um subagente `general-purpose` novo, sem histórico (modelo padrão do host). Delegados ao **haiku**: o gerador (`tools/gen_battle.py`), os textos EN/PT-BR (`i18n.h/.cpp`) e `test/test_skills.cpp`. Conferido pelo coordenador: o diff do gerador e do `battle_data.h` (só entram o bloco novo e 2 accessors; rodou de novo e deu os mesmos números), os testes (rodados, e a mutação de `skillSelOf` do agente derruba 7), e os textos. Correção do coordenador sobre o que o agente de textos fez: ele abriu uma exceção nos testes de i18n para textos com `%` literal; revertida e os 3 textos reescritos sem `%`.

Desvios do plano: o botão "Cuidar" da fazenda abre o detalhe de antes; a página 1 da ficha perdeu as barras de aguante/vitalidade/resistência com a linha de efeito (as chaves `S_FX_*_FMT` e `S_BATTLE` ficam sem uso na tela, mas seguem nas 9 tabelas); peso e passos foram para a página de perfil. Flash do firmware: +7480 B (2 202 239 → 2 209 719).

## Fase 6, passo 1 (efeitos e clima)

12 efeitos novos (ids 12..23) e clima real nas lutas 3v3. Plano, medidas (10 mil lutas por cenário) e registro em [FASE6-EFEITOS.md](FASE6-EFEITOS.md); capturas em `img/fase6/`.
