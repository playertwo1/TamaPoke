// Fase 8.14 (D10): fase 2 de los 9 campeones. El AS del equipo del campeon (mayor suma de stats base) entra en la fase 2 cuando su vida
// baja del 50 % por primera vez (una vez por lucha): golpe unico, etapas, cura, clima o terreno, con evento BE_PHASE en el replay.
// Las luchas sin campeon dan EXACTAMENTE lo de antes (las huellas de test_terrain.cpp siguen valiendo) y en las del campeon el log es
// identico hasta el BE_PHASE (la fase no gasta rng). docs/battle/CAMPEOES-8-14.md.
#include "framework.h"
#include "../battle_menu.h"
#include "battle_moves_en.h"
#include "../gyms.h"
#include "../battle_replay.h"
#include <cstdio>
#include <cstring>
#include <string>

namespace {

constexpr int CH = 9;  // campeones

BMoveId idxDe(const char* nombre) {  // indice en BMOVES de un golpe por su nombre en ingles
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (!strcmp(BMOVE_NAME_EN[i], nombre)) return (BMoveId)i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + nombre);
  return BATTLE_MOVE_STD;
}

bool lleva(const BattleMon& m, BMoveId move) {
  for (BMoveId k : m.moves)
    if (k == move) return true;
  return false;
}

Athlete trained(int16_t dex, uint8_t tr) {
  Athlete a = athleteOf(dex);
  a.trAtk = a.trDef = a.trSpe = tr;
  return a;
}

// La lucha del campeon `region` como la monta el juego (gyms_battle.ino) con un equipo de referencia al nivel lv; champion = -1: sin fase.
void montaCampeon(BattleState& s, int region, uint32_t seed, int champion, int lv = 50, uint8_t tr = 40) {
  const int16_t dex[3] = {9, 3, 6};
  Athlete a[3];
  for (int i = 0; i < 3; ++i) a[i] = trained(dex[i], tr);
  const uint16_t lvs[3] = {(uint16_t)lv, (uint16_t)lv, (uint16_t)lv};
  const uint8_t bonds[3] = {0, 0, 0};
  const uint8_t avg = menuTeamLevel(lvs, dex);
  const uint8_t fl = menuCupFoeLevel(avg, 4, region);
  Athlete rivals[3];
  for (int i = 0; i < 3; ++i) rivals[i] = menuCupRivalAt(region, 4, i, LEAGUE[region][4].team[i], fl);
  battleGymInit(s, a, lvs, bonds, LEAGUE[region][4].team, leagueDifficulty(region, 4), seed, fl, rivals, nullptr, BW_NONE, true, true, champion);
}

int aceDe(int region) {  // el as: la mayor suma de stats base; a igual suma el que sale antes
  int best = 0, bestSum = -1;
  for (int i = 0; i < 3; ++i) {
    int sum = 0;
    for (int st = 0; st < 6; ++st) sum += battleBase(LEAGUE[region][4].team[i], st);
    if (sum > bestSum) bestSum = sum, best = i;
  }
  return best;
}

int countEv(const BattleLog& log, uint8_t type) {
  int n = 0;
  for (uint16_t i = 0; i < log.n; ++i) n += log.ev[i].type == type;
  return n;
}

int firstEv(const BattleLog& log, uint8_t type) {
  for (uint16_t i = 0; i < log.n; ++i)
    if (log.ev[i].type == type) return i;
  return -1;
}

// Un campeon listo para un golpe controlado: el as sin objeto, baya ni pasiva (cuentas exactas), a vida hp0.
struct Duelo {
  BattleState s;
  BattleLog log;
  int ace;   // puesto del as (3..5)
  int hurt;  // dano medido del golpe estandar del jugador 0 sobre el as
};

Duelo preparaDuelo(int region, int champion, int lv = 100) {
  Duelo d = {};
  montaCampeon(d.s, region, 12345u + region, champion, lv, 60);
  d.ace = 3 + aceDe(region);
  for (BattleMon& m : d.s.side[1].mon) {
    m.held = HELD_NONE;
    m.item = 0;
    m.passive = EFF_NONE;
    for (int8_t& st : m.stage) st = 0;
  }
  for (BattleMon& m : d.s.side[0].mon) {
    m.passive = EFF_NONE;
    m.held = HELD_NONE;
    m.item = 0;
    m.move = BATTLE_MOVE_STD;
    for (int8_t& st : m.stage) st = 0;
    for (uint16_t& st : m.st) st = 40;  // golpes flojos: el as puede quedar en cualquier punto sin pasarse de su vida maxima
  }
  // el dano del golpe: en una copia (misma semilla); el as con la vida llena de nada: da igual, el dano no depende de ella
  BattleState copy = d.s;
  BattleLog scratch = {};
  const int before = battleSlot(copy, d.ace).hp;
  battleAttackAt(copy, scratch, 0, d.ace);
  d.hurt = before - battleSlot(copy, d.ace).hp;
  return d;
}

// Pone la vida del as de forma que el golpe controlado lo deje en `after` PS (0 = lo derriba)
void golpe(Duelo& d, int after) {
  BattleMon& ace = battleSlot(d.s, d.ace);
  CHECK(d.hurt > 0 && d.hurt < ace.maxHp);
  ace.hp = (uint16_t)(after ? after + d.hurt : d.hurt);
  CHECK(ace.hp <= ace.maxHp);
  battleAttackAt(d.s, d.log, 0, d.ace);
}

const char* const NOMBRE[CH] = {"Blue", "Lance", "Steven", "Cynthia", "Alder", "Diantha", "Kukui", "Leon", "Geeta"};

}  // namespace

TEST(phase, tabla_y_tamanos) {
  CHECK_EQ((int)CHAMPION_PHASE_COUNT, CH);
  CHECK_EQ((int)sizeof(ChampionPhase), 11);
  CHECK_EQ((int)sizeof(CHAMPION_PHASES), 9 * 11);
  CHECK_EQ((int)BE_PHASE, (int)BE_TERRAIN + 1);  // el evento nuevo va al final del enum
  CHECK_EQ((int)BE_TERRAIN, (int)BE_RECHARGE + 1);
  CHECK_EQ((int)sizeof(BattleEvent), 4);
  CHECK_EQ((int)sizeof(BattleState), 340);
  CHECK_EQ((int)sizeof(BattleMon), 52);
  CHECK(sizeof(BattleLog) <= 2048);
  CHECK_EQ((int)sizeof(RIVAL_PLANS), 2457);  // el formato de RivalMon no cambia: la fase vive en su tabla
  for (int r = 0; r < CH; ++r) {
    const ChampionPhase& p = CHAMPION_PHASES[r];
    CHECK_MSG(p.slot < 3, NOMBRE[r]);
    CHECK_MSG(p.slot == aceDe(r), std::string(NOMBRE[r]) + ": el as de la tabla no es el de mayor suma de stats base");
    CHECK_MSG(p.from <= BMOVE_COUNT && p.to <= BMOVE_COUNT, NOMBRE[r]);
    if (p.to) {  // el golpe unico: de dano, sin recarga, mas fuerte que el que cambia
      const BMove& n = BMOVES[p.to - 1];
      CHECK_MSG(n.cat != 2 && n.power > 0 && !(n.fl & BMF_RECHARGE), NOMBRE[r]);
      if (p.from) CHECK_MSG(n.power > BMOVES[p.from - 1].power, NOMBRE[r]);
    } else {
      CHECK_MSG(!p.from, NOMBRE[r]);
    }
    CHECK_MSG(p.wx < BW_COUNT && p.terrain < BT_COUNT && p.wx != BW_STORM, NOMBRE[r]);
    CHECK_MSG(p.heal <= 50, NOMBRE[r]);
    for (uint8_t st : p.stage) CHECK_MSG(st <= 2, NOMBRE[r]);
    // cada campeon gana algo
    int gana = p.to + p.heal + p.wx + p.terrain;
    for (uint8_t st : p.stage) gana += st;
    CHECK_MSG(gana > 0, NOMBRE[r]);
  }
}

TEST(phase, sin_armar_no_hace_nada) {
  for (int champion : {-1, -2, 9, 100}) {
    BattleState s;
    montaCampeon(s, 0, 7, champion);
    CHECK_EQ((int)s.phase, 0);
    CHECK_EQ((int)s.phaseSlot, 0);
    CHECK_EQ((int)s.phaseDone, 0);
  }
  BattleState s;
  montaCampeon(s, 3, 7, 3);
  CHECK_EQ((int)s.phase, 4);
  CHECK_EQ((int)s.phaseSlot, 3 + aceDe(3));
  BattleLog log = {};
  battleSlot(s, s.phaseSlot).hp = 1;  // sin estar armada la comprobacion no hace nada; armada, un puesto de otro lado tampoco
  battlePhaseCheck(s, log, 0);
  CHECK_EQ((int)log.n, 0);
  CHECK_EQ((int)s.phaseDone, 0);
  BattleState u;
  montaCampeon(u, 3, 7, -1);
  battleSlot(u, 3 + aceDe(3)).hp = 1;
  battlePhaseCheck(u, log, 3 + aceDe(3));
  CHECK_EQ((int)log.n, 0);
}

TEST(phase, dispara_al_cruzar_el_50_por_ciento_una_sola_vez_en_los_9) {
  for (int r = 0; r < CH; ++r) {
    // por encima del 50 % no dispara
    Duelo arriba = preparaDuelo(r, r);
    const int maxHp = battleSlot(arriba.s, arriba.ace).maxHp;
    golpe(arriba, maxHp / 2 + 5);
    CHECK_MSG(countEv(arriba.log, BE_PHASE) == 0 && !arriba.s.phaseDone, NOMBRE[r]);
    // justo en el 50 % (hp * 2 == maxHp) tampoco: es "por debajo"
    if (maxHp % 2 == 0) {
      Duelo justo = preparaDuelo(r, r);
      golpe(justo, maxHp / 2);
      CHECK_MSG(countEv(justo.log, BE_PHASE) == 0, NOMBRE[r]);
    }
    // por debajo: dispara una vez, el evento sigue al golpe que lo bajo
    Duelo d = preparaDuelo(r, r);
    golpe(d, maxHp / 2 - 5);
    CHECK_MSG(countEv(d.log, BE_PHASE) == 1 && d.s.phaseDone == 1, NOMBRE[r]);
    const int at = firstEv(d.log, BE_PHASE);
    CHECK_MSG(at > 0 && (d.log.ev[at].actor & 15) == d.ace && (d.log.ev[at].actor >> 4) == BATTLE_NO_SLOT &&
              d.log.ev[at].value == r, NOMBRE[r]);
    CHECK_MSG(d.log.ev[0].type >= BE_ATTACK && d.log.ev[0].type < BE_HEAL, NOMBRE[r]);  // el golpe va antes
    CHECK_EQ((int)d.s.phaseTurn, (int)d.s.turn);
    // un segundo golpe (mas abajo) y hasta curado por encima del 50 % y vuelto a bajar: no repite
    BattleMon& ace = battleSlot(d.s, d.ace);
    const int n1 = d.log.n;
    ace.hp = (uint16_t)(d.hurt + 10);
    battleAttackAt(d.s, d.log, 0, d.ace);
    ace.hp = ace.maxHp;
    ace.hp = (uint16_t)(maxHp / 2 + d.hurt - 3);
    battleAttackAt(d.s, d.log, 0, d.ace);
    CHECK_MSG(countEv(d.log, BE_PHASE) == 1 && d.log.n > n1, NOMBRE[r]);
    // si el campeon cae de una vez no hay fase
    Duelo ko = preparaDuelo(r, r);
    golpe(ko, 0);
    CHECK_MSG(!battleSlot(ko.s, ko.ace).hp && countEv(ko.log, BE_PHASE) == 0 && !ko.s.phaseDone, NOMBRE[r]);
    // sin armar el mismo golpe no emite fase aunque cruce el 50 %
    Duelo off = preparaDuelo(r, -1);
    golpe(off, maxHp / 2 - 5);
    CHECK_MSG(countEv(off.log, BE_PHASE) == 0, NOMBRE[r]);
    // los otros dos puestos del campeon no la disparan
    Duelo otro = preparaDuelo(r, r);
    const int other = 3 + (aceDe(r) + 1) % 3;
    BattleMon& om = battleSlot(otro.s, other);
    om.hp = 1;
    battlePhaseCheck(otro.s, otro.log, other);
    CHECK_MSG(countEv(otro.log, BE_PHASE) == 0 && !otro.s.phaseDone, NOMBRE[r]);
  }
}

TEST(phase, tambien_dispara_con_el_dano_de_veneno_o_quemadura) {
  Duelo d = preparaDuelo(0, 0);
  BattleMon& ace = battleSlot(d.s, d.ace);
  ace.status = BS_POISON;
  ace.hp = (uint16_t)(ace.maxHp / 2 + 1);  // el veneno (1/8) lo baja del 50 %
  battleStatusTick(d.s, d.log, d.ace);
  CHECK(ace.hp > 0 && ace.hp * 2 < ace.maxHp);
  battlePhaseCheck(d.s, d.log, d.ace);
  CHECK_EQ(countEv(d.log, BE_PHASE), 1);
  CHECK(d.log.ev[0].type == BE_STATUS_DMG && d.log.ev[1].type == BE_PHASE);
  battlePhaseCheck(d.s, d.log, d.ace);  // no repite
  CHECK_EQ(countEv(d.log, BE_PHASE), 1);
}

TEST(phase, efecto_de_cada_uno_de_los_9) {
  const uint8_t dragonRush = idxDe("Dragon Rush"), dragonAscent = idxDe("Dragon Ascent"), dragonClaw = idxDe("Dragon Claw"),
                earthquake = idxDe("Earthquake"), nightSlash = idxDe("Night Slash"), foulPlay = idxDe("Foul Play");
  for (int r = 0; r < CH; ++r) {
    Duelo d = preparaDuelo(r, r);
    BattleMon& ace = battleSlot(d.s, d.ace);
    const int maxHp = ace.maxHp;
    const BattleMon antes = ace;
    const int after = maxHp / 2 - 5;
    const uint8_t wx0 = d.s.wx, terrain0 = d.s.terrain;  // el equipo del campeon puede traer su propio clima (Invocador)
    golpe(d, after);
    CHECK_MSG(d.s.phaseDone, NOMBRE[r]);
    const ChampionPhase& p = CHAMPION_PHASES[r];
    // cura: una vez, % del maximo
    const int healed = std::min(maxHp, after + maxHp * p.heal / 100);
    CHECK_MSG((int)ace.hp == (p.heal ? healed : after), NOMBRE[r]);
    for (int st = 0; st < 5; ++st) CHECK_MSG(ace.stage[st] == std::min<int>(2, p.stage[st]), NOMBRE[r]);
    CHECK_MSG(ace.dex == LEAGUE[r][4].team[aceDe(r)], NOMBRE[r]);
    CHECK_MSG(!p.wx || (d.s.wx == p.wx && d.s.wxT == BATTLE_WX_TURNS), NOMBRE[r]);
    CHECK_MSG(!p.terrain || (d.s.terrain == p.terrain && d.s.terrainT == BATTLE_TERRAIN_TURNS && d.s.terrainBy == d.ace + 1), NOMBRE[r]);
    CHECK_MSG(p.wx || d.s.wx == wx0, NOMBRE[r]);
    CHECK_MSG(p.terrain || d.s.terrain == terrain0, NOMBRE[r]);
    // el evento de cada cosa que gana va despues del BE_PHASE
    const int at = firstEv(d.log, BE_PHASE);
    CHECK_MSG(at >= 0, NOMBRE[r]);
    int stages = 0;
    for (uint16_t i = at + 1; i < d.log.n; ++i) stages += d.log.ev[i].type == BE_STAGE;
    int quiere = 0;
    for (uint8_t st : p.stage) quiere += st > 0;
    CHECK_MSG(stages == quiere, NOMBRE[r]);
    CHECK_MSG(countEv(d.log, BE_HEAL) == (p.heal ? 1 : 0), NOMBRE[r]);
    CHECK_MSG(countEv(d.log, BE_WEATHER) == (p.wx ? 1 : 0), NOMBRE[r]);
    CHECK_MSG(countEv(d.log, BE_TERRAIN) == (p.terrain ? 1 : 0), NOMBRE[r]);
    // golpes: el nuevo entra, el viejo sale, y el resto sigue
    int cambios = 0;
    for (int k = 0; k < 4; ++k) cambios += ace.moves[k] != antes.moves[k];
    CHECK_MSG(cambios == (p.to ? 1 : 0), NOMBRE[r]);
    if (p.to) CHECK_MSG(lleva(ace, p.to - 1), NOMBRE[r]);
    if (p.to && p.from && lleva(antes, p.from - 1)) CHECK_MSG(!lleva(ace, p.from - 1), NOMBRE[r]);
    // el resto de la lucha no cambia: ni el otro lado ni la vida de los demas
    for (int slot = 0; slot < 6; ++slot) {
      if (slot == d.ace || slot == 0) continue;
      CHECK_MSG(battleSlot(d.s, slot).hp == battleSlot(preparaDuelo(r, r).s, slot).hp, NOMBRE[r]);
    }
  }
  // los detalles por campeon (lo que el texto de CAMPEOES-8-14.md promete)
  {  // Blue (Arcanine): +1 Atq y +1 Vel
    Duelo d = preparaDuelo(0, 0);
    golpe(d, battleSlot(d.s, d.ace).maxHp / 2 - 5);
    const BattleMon& a = battleSlot(d.s, d.ace);
    CHECK_EQ((int)a.dex, 59);
    CHECK(a.stage[0] == 1 && a.stage[4] == 1 && a.stage[1] == 0 && a.stage[2] == 0);
  }
  {  // Lance (Dragonite): Investida do Dragao -> Ascensao do Dragao (Dragon Rush -> Dragon Ascent)
    Duelo d = preparaDuelo(1, 1);
    CHECK_EQ((int)battleSlot(d.s, d.ace).dex, 149);
    CHECK(lleva(battleSlot(d.s, d.ace), dragonRush) && !lleva(battleSlot(d.s, d.ace), dragonAscent));
    golpe(d, battleSlot(d.s, d.ace).maxHp / 2 - 5);
    CHECK(lleva(battleSlot(d.s, d.ace), dragonAscent) && !lleva(battleSlot(d.s, d.ace), dragonRush));
  }
  {  // Steven (Metagross, "mega"): cura del 15 % y +1 Atq, +1 Def y +1 DefEsp
    Duelo d = preparaDuelo(2, 2);
    const int hp = battleSlot(d.s, d.ace).maxHp / 2 - 5;
    golpe(d, hp);
    const BattleMon& a = battleSlot(d.s, d.ace);
    CHECK_EQ((int)a.dex, 376);
    CHECK(a.hp == hp + a.maxHp * 15 / 100);
    CHECK(a.stage[0] == 1 && a.stage[1] == 1 && a.stage[3] == 1 && a.stage[2] == 0 && a.stage[4] == 0);
  }
  {  // Cynthia (Garchomp): Garra de Dragao -> Terremoto y +1 Vel
    Duelo d = preparaDuelo(3, 3);
    CHECK_EQ((int)battleSlot(d.s, d.ace).dex, 445);
    CHECK(lleva(battleSlot(d.s, d.ace), dragonClaw));
    golpe(d, battleSlot(d.s, d.ace).maxHp / 2 - 5);
    const BattleMon& a = battleSlot(d.s, d.ace);
    CHECK(lleva(a, earthquake) && !lleva(a, dragonClaw) && a.stage[4] == 1);
  }
  {  // Alder (Volcarona, Danza de las Mariposas): +1 AtqEsp, +1 DefEsp y +1 Vel
    Duelo d = preparaDuelo(4, 4);
    golpe(d, battleSlot(d.s, d.ace).maxHp / 2 - 5);
    const BattleMon& a = battleSlot(d.s, d.ace);
    CHECK_EQ((int)a.dex, 637);
    CHECK(a.stage[2] == 1 && a.stage[3] == 1 && a.stage[4] == 1 && a.stage[0] == 0 && a.stage[1] == 0);
  }
  {  // Diantha (Goodra): terreno psiquico y cura del 20 %
    Duelo d = preparaDuelo(5, 5);
    const int hp = battleSlot(d.s, d.ace).maxHp / 2 - 5;
    golpe(d, hp);
    const BattleMon& a = battleSlot(d.s, d.ace);
    CHECK_EQ((int)a.dex, 706);
    CHECK(d.s.terrain == BT_PSYCHIC && a.hp == hp + a.maxHp * 20 / 100);
  }
  {  // Kukui (Empoleon): +1 AtqEsp
    Duelo d = preparaDuelo(6, 6);
    golpe(d, battleSlot(d.s, d.ace).maxHp / 2 - 5);
    const BattleMon& a = battleSlot(d.s, d.ace);
    CHECK_EQ((int)a.dex, 395);
    CHECK(a.stage[2] == 1 && a.stage[0] == 0);
  }
  {  // Leon (Dragapult, el puesto de atras): cura del 30 % y +1 Atq
    Duelo d = preparaDuelo(7, 7);
    const int hp = battleSlot(d.s, d.ace).maxHp / 2 - 5;
    golpe(d, hp);
    const BattleMon& a = battleSlot(d.s, d.ace);
    CHECK_EQ((int)a.dex, 887);
    CHECK_EQ(d.ace, 5);
    CHECK(a.hp == hp + a.maxHp * 30 / 100 && a.stage[0] == 1);
  }
  {  // Geeta (Kingambit): Corte Noturno -> Jogo Sujo (Night Slash -> Foul Play) y +1 Atq
    Duelo d = preparaDuelo(8, 8);
    CHECK_EQ((int)battleSlot(d.s, d.ace).dex, 983);
    CHECK(lleva(battleSlot(d.s, d.ace), nightSlash));
    golpe(d, battleSlot(d.s, d.ace).maxHp / 2 - 5);
    const BattleMon& a = battleSlot(d.s, d.ace);
    CHECK(lleva(a, foulPlay) && !lleva(a, nightSlash) && a.stage[0] == 1);
  }
}

TEST(phase, el_golpe_unico_sustituye_al_mas_flojo_si_el_nivel_aun_no_trae_el_del_plan) {
  // Lance a nivel bajo: Dragonite aun no sabe Dragon Rush -> cambia el golpe de dano mas flojo, sin duplicar y sin tocar los de estado
  const uint8_t dragonAscent = idxDe("Dragon Ascent"), dragonRush = idxDe("Dragon Rush");
  for (int lv : {10, 15, 20}) {  // el rival lucha ~5 niveles mas arriba: Dragonite aun no sabe Dragon Rush (Nv ~36)
    Duelo d = preparaDuelo(1, 1, lv);
    BattleMon& ace = battleSlot(d.s, d.ace);
    CHECK_EQ((int)ace.dex, 149);
    CHECK_MSG(!lleva(ace, dragonAscent) && !lleva(ace, dragonRush), "ya llevaba Dragon Ascent o Dragon Rush");
    const BattleMon antes = ace;
    int mas_flojo = -1;
    for (int k = 0; k < 4; ++k)
      if (antes.moves[k] < BMOVE_COUNT && BMOVES[antes.moves[k]].cat != 2 &&
          (mas_flojo < 0 || BMOVES[antes.moves[k]].power < BMOVES[antes.moves[mas_flojo]].power)) mas_flojo = k;
    CHECK(mas_flojo >= 0);
    golpe(d, ace.maxHp / 2 - 5);
    CHECK_MSG(lleva(ace, dragonAscent), "Dragon Ascent no entro");
    for (int k = 0; k < 4; ++k) CHECK(k == mas_flojo ? ace.moves[k] == dragonAscent : ace.moves[k] == antes.moves[k]);
  }
}

TEST(phase, replay_el_evento_cuelga_de_la_accion_y_no_crea_una_nueva) {
  Duelo d = preparaDuelo(0, 0);
  golpe(d, battleSlot(d.s, d.ace).maxHp / 2 - 5);
  const int at = firstEv(d.log, BE_PHASE);
  CHECK(at > 0);
  CHECK_EQ((int)replayActionEnd(d.log, 0), (int)d.log.n);  // golpe + fase + etapas: una sola accion
  CHECK_EQ((int)replayCountActions(d.log), 1);
  bool present[6];
  for (int slot = 0; slot < 6; ++slot) present[slot] = battleSlot(d.s, slot).maxHp > 0;
  Replay r;
  replayInit(r, d.log, present);
  uint16_t head = 0;
  CHECK(replayNext(r, head));
  CHECK_EQ((int)r.view.stage[d.ace][0], 1);  // Blue: +1 Atq y +1 Vel en la vista del replay
  CHECK_EQ((int)r.view.stage[d.ace][4], 1);
  CHECK_EQ((int)r.view.hp[d.ace], (int)d.log.ev[0].value);
  CHECK(!replayNext(r, head));
  // un BE_PHASE suelto entre dos acciones no abre accion nueva: se pega a la anterior
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {1, 0x30, BE_ATTACK + 4, 120},
    {1, uint8_t(0xf0 | 3), BE_PHASE, 4},
    {1, 0x33, BE_STAGE, 2 * 8 + 3},
    {1, 0xf3, BE_WEATHER, BW_SUN},
    {2, 0x03, BE_ATTACK + 4, 60},
    {2, 0xff, BE_END, 0},
  }, 7, false};
  CHECK_EQ((int)replayCountActions(log), 4);  // start, golpe (+fase +etapa +clima), golpe, end
  CHECK_EQ((int)replayActionEnd(log, 1), 5);
  Replay q;
  const bool pres[6] = {true, false, false, true, false, false};
  replayInit(q, log, pres);
  CHECK(replayNext(q, head));
  CHECK(replayNext(q, head));
  CHECK_EQ((int)q.view.wx, (int)BW_SUN);
  CHECK_EQ((int)q.view.stage[3][2], 3 - 2);
}

TEST(phase, el_terreno_de_la_fase_dura_5_turnos_y_acaba_con_su_evento) {
  // Diantha abre el terreno psiquico: mismo camino que un golpe de terreno (BE_TERRAIN, 5 turnos, BE_TIMER_END con el EFF_* del terreno).
  // Ningun campeon de la tabla usa clima (la rama existe, igual que el de Invocador; ver CAMPEOES-8-14.md).
  Duelo d = preparaDuelo(5, 5);
  golpe(d, battleSlot(d.s, d.ace).maxHp / 2 - 5);
  CHECK_EQ((int)d.s.terrain, (int)BT_PSYCHIC);
  CHECK_EQ((int)d.s.terrainSrc, (int)EFF_PSYCHIC_TERRAIN);
  CHECK_EQ((int)d.s.terrainT, (int)BATTLE_TERRAIN_TURNS);
  CHECK_EQ(countEv(d.log, BE_TERRAIN), 1);
  d.s.winner = BATTLE_ONGOING;
  int turnos = 0;
  while (d.s.terrain == BT_PSYCHIC && d.s.winner == BATTLE_ONGOING && turnos < 20) {
    battleStep(d.s, d.log);
    ++turnos;
  }
  if (d.s.winner == BATTLE_ONGOING) {  // si la lucha no acabo antes, el terreno duro lo que dura un terreno
    CHECK_EQ((int)d.s.terrain, (int)BT_NONE);
    CHECK_EQ(turnos, (int)BATTLE_TERRAIN_TURNS);
    bool fin = false;
    for (uint16_t i = 0; i < d.log.n; ++i) fin |= d.log.ev[i].type == BE_TIMER_END && d.log.ev[i].value == EFF_PSYCHIC_TERRAIN;
    CHECK(fin);
  }
}

TEST(phase, determinismo_la_fase_no_gasta_rng_y_el_log_es_igual_hasta_el_evento) {
  int disparos[CH] = {}, total[CH] = {}, maxLog = 0;
  for (int r = 0; r < CH; ++r) {
    for (int lv : {30, 50, 70}) {
      for (uint32_t k = 0; k < 40; ++k) {
        const uint32_t seed = 7000 + k * 7919 + r;
        BattleState a, b;
        montaCampeon(a, r, seed, -1, lv, k % 2 ? 40 : 60);
        montaCampeon(b, r, seed, r, lv, k % 2 ? 40 : 60);
        static BattleLog la, lb;
        la = {};
        lb = {};
        battleRun(a, la);
        battleRun(b, lb);
        ++total[r];
        CHECK_MSG(countEv(la, BE_PHASE) == 0 && !a.phase, NOMBRE[r]);
        CHECK_MSG(countEv(lb, BE_PHASE) <= 1 && !lb.overflow, NOMBRE[r]);
        maxLog = std::max<int>(maxLog, lb.n);
        const int at = firstEv(lb, BE_PHASE);
        if (at < 0) {  // la fase no llego a entrar: la lucha es la de siempre, bit a bit
          CHECK_MSG(la.n == lb.n && !memcmp(la.ev, lb.ev, la.n * sizeof(BattleEvent)), NOMBRE[r]);
          CHECK_MSG(a.winner == b.winner && a.turn == b.turn && a.rng == b.rng, NOMBRE[r]);
          CHECK_MSG(!b.phaseDone, NOMBRE[r]);
        } else {
          ++disparos[r];
          CHECK_MSG(b.phaseDone == 1 && (la.n >= (uint16_t)at), NOMBRE[r]);
          CHECK_MSG(!memcmp(la.ev, lb.ev, at * sizeof(BattleEvent)), NOMBRE[r]);  // identico hasta el golpe que lo bajo
        }
        // y la misma semilla da siempre lo mismo
        BattleState c;
        montaCampeon(c, r, seed, r, lv, k % 2 ? 40 : 60);
        static BattleLog lc;
        lc = {};
        battleRun(c, lc);
        CHECK_MSG(lc.n == lb.n && !memcmp(lc.ev, lb.ev, lb.n * sizeof(BattleEvent)) && c.rng == b.rng && c.winner == b.winner, NOMBRE[r]);
      }
    }
  }
  int suma = 0;
  std::printf("\n  fase 2 (3 niveles x 40 semillas = 120 luchas por campeon):");
  for (int r = 0; r < CH; ++r) {
    std::printf(" %s %d", NOMBRE[r], disparos[r]);
    suma += disparos[r];
  }
  std::printf("\n  log maximo del campeon con fase: %d / %d\n", maxLog, BATTLE_LOG_MAX);
  CHECK(suma > 0);       // la fase entra de verdad en luchas completas
  CHECK(maxLog <= BATTLE_LOG_MAX);
}

TEST(phase, las_luchas_sin_campeon_no_cambian_aunque_el_motor_vigile) {
  // gimnasios, Elite (miembros 0..3) y luchas a campeon sin armar: ninguna lleva fase y sus logs no traen BE_PHASE
  for (int r = 0; r < CH; ++r) {
    for (int m = 0; m < 4; ++m) {
      const int16_t dex[3] = {9, 3, 6};
      Athlete a[3];
      for (int i = 0; i < 3; ++i) a[i] = trained(dex[i], 40);
      const uint16_t lvs[3] = {50, 50, 50};
      const uint8_t bonds[3] = {0, 0, 0};
      const uint8_t fl = menuCupFoeLevel(menuTeamLevel(lvs, dex), m, r);
      Athlete rv[3];
      for (int i = 0; i < 3; ++i) rv[i] = menuCupRivalAt(r, m, i, LEAGUE[r][m].team[i], fl);
      BattleState s;
      battleGymInit(s, a, lvs, bonds, LEAGUE[r][m].team, leagueDifficulty(r, m), 9 + r, fl, rv, nullptr, BW_NONE, true, true);
      BattleLog log = {};
      battleRun(s, log);
      CHECK_MSG(s.phase == 0 && s.phaseSlot == 0 && s.phaseDone == 0 && countEv(log, BE_PHASE) == 0, NOMBRE[r]);
    }
  }
}

TEST(phase, textos_en_ingles_y_portugues_en_ascii) {
  for (Lang lang : {LANG_EN, LANG_PT}) {
    gLang = lang;
    const char* title = T(S_REPLAY_PHASE);
    CHECK(strstr(title, "{1}") != nullptr);
    CHECK(strstr(title, "2") != nullptr);
    for (const char* p = title; *p; ++p) CHECK((unsigned char)*p < 128);
    std::string vistas;
    for (int r = 0; r < CH; ++r) {
      const char* frase = T(static_cast<StrId>(S_PHASE_KANTO + r));
      CHECK_MSG(frase && *frase, NOMBRE[r]);
      for (const char* p = frase; *p; ++p) CHECK_MSG((unsigned char)*p < 128, NOMBRE[r]);
      CHECK_MSG(strlen(frase) <= 40, NOMBRE[r]);  // cabe en una pastilla de 240 px a tamano 1
      CHECK_MSG(vistas.find(std::string("|") + frase + "|") == std::string::npos, NOMBRE[r]);  // una frase por campeon
      vistas += std::string("|") + frase + "|";
    }
  }
  gLang = LANG_EN;
  CHECK_EQ(std::string(T(S_REPLAY_PHASE)), std::string("{1} enters phase 2!"));
  gLang = LANG_PT;
  CHECK_EQ(std::string(T(S_REPLAY_PHASE)), std::string("{1} entrou na fase 2!"));
  gLang = LANG_DEFAULT;
  CHECK_EQ((int)S_PHASE_PALDEA - (int)S_PHASE_KANTO, CH - 1);
}
