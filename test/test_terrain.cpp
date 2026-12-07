// Fase 8.13 (D9): terrenos de campo (Electrico, Relvado, Nevoa, Psiquico): los 4 golpes de apoyo al final de BMOVES, el estado
// de la lucha, cada efecto, duracion, sustitucion, interaccion con el clima, regla de la IA, evento BE_TERRAIN en el replay, i18n
// y determinismo (las luchas sin terreno dan EXACTAMENTE lo de antes).
#include "framework.h"
#include "terrain_golden.h"
#include "battle_moves_en.h"
#include <cstdio>
#include <cstring>

namespace {

BMoveId idxDe(const char* nombre) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (!strcmp(BMOVE_NAME_EN[i], nombre)) return (BMoveId)i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + nombre);
  return BATTLE_MOVE_STD;
}

bool aprendio(uint16_t dex, uint16_t level, BMoveId move) {
  BMoveId out[40];
  const int n = battleLearned(dex, level, out);
  for (int i = 0; i < n; ++i)
    if (out[i] == move) return true;
  return false;
}

const BMoveId T_ELEC = 158, T_GRASS = 159, T_MIST = 160, T_PSY = 161;  // indices en BMOVES (el fin de la lista)

BattleMon mon(uint8_t type1, uint8_t type2 = BATTLE_TYPE_NONE) {
  BattleMon m = {};
  m.dex = 6;
  m.lv = 50;
  m.hp = m.maxHp = 320;
  for (uint16_t& st : m.st) st = 120;
  m.type1 = type1;
  m.type2 = type2;
  m.support = m.passive = EFF_NONE;
  return m;
}

BattleState duelo(uint32_t seed = 17) {
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = seed;
  battleSlot(s, 0) = mon(TY_NORMAL);
  battleSlot(s, 3) = mon(TY_GHOST);  // Normal contra Fantasma y Fantasma contra Normal: ninguno se hace dano (cuentas exactas)
  return s;
}

int countEv(const BattleLog& log, uint8_t type, int slot = -1) {
  int n = 0;
  for (uint16_t i = 0; i < log.n; ++i)
    if (log.ev[i].type == type && (slot < 0 || (log.ev[i].actor & 15) == slot)) ++n;
  return n;
}

// primer golpe de dano normal (sin recarga, sin efecto, sin prioridad) del tipo type
BMoveId danoDe(uint8_t type, int skip = 0) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (BMOVES[i].type == type && BMOVES[i].cat != 2 && BMOVES[i].power > 0 && BMOVES[i].eff == EFF_NONE &&
        !battleIsRechargeMove(i) && BMOVES[i].prio == 0 && skip-- == 0) return (BMoveId)i;
  CHECK_MSG(false, "sin golpe de ese tipo");
  return BATTLE_MOVE_STD;
}

BMoveId conPrioridad() {  // un golpe de dano con prioridad > 0 y sin efecto de apoyo
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (BMOVES[i].cat != 2 && BMOVES[i].power > 0 && BMOVES[i].prio > 0 && BMOVES[i].eff == EFF_NONE) return (BMoveId)i;
  CHECK_MSG(false, "sin golpe con prioridad");
  return BATTLE_MOVE_STD;
}

BattleAction accion(int actor, int target, int effect, BMoveId move = BATTLE_MOVE_STD) {
  return {actor, target, effect, 0, 100, 0, move};
}

void formatReplay(char* out, size_t cap, StrId id, const char* first) {
  const char* fmt = T(id);
  size_t u = 0;
  while (*fmt && u + 1 < cap) {
    if (fmt[0] == '{' && fmt[1] == '1' && fmt[2] == '}') {
      for (const char* p = first; *p && u + 1 < cap; ++p) out[u++] = *p;
      fmt += 3;
    } else {
      out[u++] = *fmt++;
    }
  }
  out[u] = 0;
}

}  // namespace

TEST(terrain, cuatro_golpes_al_final_de_bmoves_sin_mover_los_indices_antiguos) {
  CHECK(BMOVE_COUNT >= 162);  // 10.E: o catalogo cresce no FIM; os 162 primeiros nao se movem
  CHECK_EQ(std::string(BMOVE_NAME_EN[157]), std::string("Prismatic Laser"));  // el ultimo de la 8.12 no se mueve
  CHECK(battleIsRechargeMove(150) && battleIsRechargeMove(157));
  for (int i = 0; i < 158; ++i) CHECK(!battleIsTerrainEffect(BMOVES[i].eff));
  static const char* const EN[4] = {"Electric Terrain", "Grassy Terrain", "Misty Terrain", "Psychic Terrain"};
  static const uint8_t TIPO[4] = {TY_ELECTRIC, TY_GRASS, TY_FAIRY, TY_PSYCHIC};
  for (int k = 0; k < 4; ++k) {
    const BMove& m = BMOVES[158 + k];
    CHECK_EQ(std::string(BMOVE_NAME_EN[158 + k]), std::string(EN[k]));
    CHECK_EQ((int)m.cat, 2);
    CHECK_EQ((int)m.power, 0);
    CHECK_EQ((int)m.type, (int)TIPO[k]);
    CHECK_EQ((int)m.eff, EFF_ELECTRIC_TERRAIN + k);
    CHECK_EQ((int)m.fl, 0);
    CHECK(battleIsSupportId(m.eff));
    CHECK(!battleIsPassiveId(m.eff));
    CHECK_EQ((int)battleTerrainOfEffect(m.eff), BT_ELECTRIC + k);
    CHECK_EQ(battleStatusMoveOfEffect(m.eff), 158 + k);
    for (const char* p = BMOVE_NAME_PT[158 + k]; *p; ++p) CHECK((unsigned char)*p < 128);
  }
  CHECK_EQ(std::string(BMOVE_NAME_PT[158]), std::string("Terreno Eletrico"));
  CHECK_EQ(std::string(BMOVE_NAME_PT[159]), std::string("Terreno Relvado"));
  CHECK_EQ(std::string(BMOVE_NAME_PT[160]), std::string("Terreno de Nevoa"));
  CHECK_EQ(std::string(BMOVE_NAME_PT[161]), std::string("Terreno Psiquico"));
  CHECK(!battleIsSupportId(30) && !battleIsTerrainEffect(30) && !battleIsTerrainEffect(35) && !battleIsTerrainEffect(EFF_NONE));
  // quien los aprende por nivel (ultima generacion en que la especie los tuvo por nivel)
  CHECK(aprendio(785, 75, T_ELEC) && !aprendio(785, 74, T_ELEC));      // Tapu Koko
  CHECK(aprendio(812, 1, T_GRASS));                                    // Rillaboom
  CHECK(aprendio(700, 35, T_MIST) && !aprendio(700, 34, T_MIST));      // Sylveon
  CHECK(aprendio(876, 50, T_PSY) && !aprendio(876, 49, T_PSY));        // Indeedee
}

TEST(terrain, lutas_sin_terreno_dan_exactamente_lo_de_antes_huella_del_motor_de_la_8_12) {
  // Valor medido con test/golden_terrain.cpp compilado contra el arbol de la 8.12 (HEAD antes de esta fatia): 1500 lutas.
  const TerrainGolden g = terrainGoldenRun(1500);
  CHECK_EQ(g.fights, 1500);
  CHECK_EQ(g.hash, 0x4006152644868f91ull);
  CHECK_EQ((int)g.winners[0], 775);
  CHECK_EQ((int)g.winners[1], 725);
  CHECK_EQ(g.maxLog, 99);
  // y un estado sin terreno lleva sus 4 bytes en cero tras una lucha entera
  Athlete team[2][3];
  uint8_t lv[2][3];
  for (int i = 0; i < 6; ++i) {
    team[i / 3][i % 3] = athleteOf(1 + i * 40);
    lv[i / 3][i % 3] = 50;
  }
  BattleState s;
  BattleLog log = {};
  battleInit(s, team, lv, 9, nullptr, BW_RAIN, true);
  battleRun(s, log);
  CHECK_EQ((int)s.terrain, 0);
  CHECK_EQ((int)s.terrainT, 0);
  CHECK_EQ((int)s.terrainSrc, 0);
  CHECK_EQ((int)s.terrainBy, 0);
  CHECK_EQ(countEv(log, BE_TERRAIN), 0);
}

TEST(terrain, tamanos_del_estado_y_del_log_y_evento_al_final_del_enum) {
  CHECK_EQ(sizeof(BattleState), 340u);  // 296 + 4 B de terreno (8.13) + 4 B de la fase del campeon (8.14) + 36 B de golpes en 16 bits (10.D1)
  CHECK_EQ(sizeof(BattleMon), 52u);
  CHECK_EQ(sizeof(BattleEvent), 4u);
  CHECK(sizeof(BattleLog) <= 2048);
  CHECK_EQ(BATTLE_LOG_MAX, 511);
  CHECK_EQ((int)BE_TERRAIN, (int)BE_RECHARGE + 1);
}

TEST(terrain, dano_electrico_relvado_y_psiquico_mas_30_nevoa_dragon_menos_50) {
  struct Caso { uint8_t terrain, type; int num, den; };
  const Caso casos[] = {{BT_ELECTRIC, TY_ELECTRIC, 13, 10}, {BT_GRASSY, TY_GRASS, 13, 10}, {BT_PSYCHIC, TY_PSYCHIC, 13, 10},
                        {BT_MISTY, TY_DRAGON, 1, 2}};
  for (const Caso& c : casos) {
    BattleState s = duelo();
    BattleMon& a = battleSlot(s, 0);
    a.type1 = TY_NORMAL;
    a.move = danoDe(c.type);
    battleSlot(s, 3).type1 = TY_NORMAL;
    const int base = battleEstimateDamage(s, a, 3);
    s.terrain = c.terrain;
    s.terrainT = 3;
    const int con = battleEstimateDamage(s, a, 3);
    // el factor exacto sale de battleFx
    int num, den;
    battleFx(s, a, battleSlot(s, 3), num, den);
    CHECK_EQ(num * c.den, den * c.num);
    CHECK(con * c.den >= base * c.num - c.den && con * c.den <= base * c.num + c.den);  // dentro del redondeo
    // un golpe de otro tipo no cambia ni un punto
    a.move = danoDe(c.type == TY_NORMAL ? TY_FIRE : TY_NORMAL);
    const int otro = battleEstimateDamage(s, a, 3);
    s.terrain = BT_NONE;
    CHECK_EQ(otro, battleEstimateDamage(s, a, 3));
  }
  // los otros terrenos no tocan tipos ajenos: Electrico no refuerza Planta, Relvado no refuerza Electrico
  int n = 1, d = 1;
  battleTerrainMul(BT_ELECTRIC, TY_GRASS, n, d);
  battleTerrainMul(BT_GRASSY, TY_ELECTRIC, n, d);
  battleTerrainMul(BT_PSYCHIC, TY_DRAGON, n, d);
  battleTerrainMul(BT_MISTY, TY_PSYCHIC, n, d);
  battleTerrainMul(BT_NONE, TY_ELECTRIC, n, d);
  CHECK(n == 1 && d == 1);
}

TEST(terrain, electrico_nadie_se_duerme_pero_si_se_envenena_y_la_nevoa_corta_todos_los_status) {
  const uint8_t status[] = {BS_POISON, BS_BURN, BS_PARALYSIS, BS_SLEEP, BS_FREEZE};
  BattleState s = duelo();
  const BattleMon& d = battleSlot(s, 3);
  for (uint8_t st : status) {
    CHECK(battleCanInflict(d, st, BT_NONE) || battleStatusImmune(d.type1, d.type2, st));
    CHECK_EQ(battleCanInflict(d, st, BT_ELECTRIC), st != BS_SLEEP && battleCanInflict(d, st, BT_NONE));
    CHECK(!battleCanInflict(d, st, BT_MISTY));
    CHECK_EQ(battleCanInflict(d, st, BT_GRASSY), battleCanInflict(d, st, BT_NONE));
    CHECK_EQ(battleCanInflict(d, st, BT_PSYCHIC), battleCanInflict(d, st, BT_NONE));
  }
  // el golpe de sueno: sin terreno duerme; con Electrico no pasa y el golpe se vuelve ataque (sin evento de status); con Relvado si
  const uint8_t sleepMove = (uint8_t)battleStatusMoveOfEffect(EFF_SLEEP);
  const uint8_t poisonMove = (uint8_t)battleStatusMoveOfEffect(EFF_POISON);
  for (uint8_t terrain : {BT_NONE, BT_ELECTRIC, BT_MISTY, BT_GRASSY, BT_PSYCHIC}) {
    BattleState a = duelo(23);
    battleSlot(a, 3).type1 = TY_NORMAL;
    a.terrain = terrain;
    a.terrainT = terrain ? 4 : 0;
    BattleLog log = {};
    battleSupportAction(a, log, accion(0, 3, EFF_SLEEP, sleepMove));
    const bool sleeps = terrain != BT_ELECTRIC && terrain != BT_MISTY;
    CHECK_EQ((int)countEv(log, BE_STATUS), sleeps ? 1 : 0);
    CHECK_EQ((int)battleSlot(a, 3).status, sleeps ? (int)BS_SLEEP : (int)BS_NONE);
    BattleState b = duelo(23);
    battleSlot(b, 3).type1 = TY_NORMAL;
    b.terrain = terrain;
    b.terrainT = terrain ? 4 : 0;
    BattleLog logB = {};
    battleSupportAction(b, logB, accion(0, 3, EFF_POISON, poisonMove));
    const bool poisons = terrain != BT_MISTY;
    CHECK_EQ((int)countEv(logB, BE_STATUS), poisons ? 1 : 0);
  }
  // la IA no intenta dar un status que el terreno impide
  BattleState a = duelo();
  battleSlot(a, 3).type1 = TY_NORMAL;
  CHECK(battleSupportTarget(a, 0, EFF_SLEEP) >= 0);
  a.terrain = BT_ELECTRIC;
  CHECK(battleSupportTarget(a, 0, EFF_SLEEP) < 0);
  CHECK(battleSupportTarget(a, 0, EFF_POISON) >= 0);
  a.terrain = BT_MISTY;
  CHECK(battleSupportTarget(a, 0, EFF_POISON) < 0);
  // Contagio (pasiva) tampoco da el status bajo la Nevoa
  BattleState c = duelo(31);
  battleSlot(c, 3).type1 = TY_GRASS;  // Contagio de Planta: duerme
  battleSlot(c, 3).passive = EFF_CONTACT;
  battleSlot(c, 0).move = danoDe(TY_NORMAL);
  int dormidos = 0, dormidosElectrico = 0, dormidosNevoa = 0;
  for (uint32_t seed = 1; seed <= 400; ++seed) {
    for (uint8_t terrain : {BT_NONE, BT_ELECTRIC, BT_MISTY}) {
      BattleState t = c;
      t.rng = seed;
      t.terrain = terrain;
      t.terrainT = 3;
      battleSlot(t, 0).type1 = TY_NORMAL;
      battleSlot(t, 3).type1 = TY_GRASS;
      BattleLog log = {};
      battleAttackAt(t, log, 0, 3);
      const int n = countEv(log, BE_STATUS);
      (terrain == BT_NONE ? dormidos : terrain == BT_ELECTRIC ? dormidosElectrico : dormidosNevoa) += n;
    }
  }
  CHECK(dormidos > 0);
  CHECK_EQ(dormidosElectrico, 0);
  CHECK_EQ(dormidosNevoa, 0);
}

TEST(terrain, relvado_cura_un_dieciseisavo_al_fin_de_cada_turno_a_todos_los_que_siguen_en_pie) {
  BattleState s = duelo();
  battleSlot(s, 1) = mon(TY_NORMAL);
  battleSlot(s, 4) = mon(TY_GHOST);
  battleSlot(s, 2) = mon(TY_NORMAL);
  battleSlot(s, 2).hp = 0;  // caido: no se cura
  battleSlot(s, 0).hp = 100;
  battleSlot(s, 3).hp = 319;  // le falta menos de 1/16: llega al maximo
  battleSlot(s, 1).hp = 20;
  battleSlot(s, 1).maxHp = 31;  // maxHp/16 = 1: la cura minima
  battleSlot(s, 4).hp = 5;
  battleSlot(s, 4).maxHp = 12;  // maxHp/16 = 0: minimo 1
  s.terrain = BT_GRASSY;
  s.terrainT = 5;
  s.terrainSrc = EFF_GRASSY_TERRAIN;
  BattleLog log = {};
  CHECK(battleStep(s, log));
  CHECK_EQ((int)battleSlot(s, 0).hp, 100 + 320 / 16);
  CHECK_EQ((int)battleSlot(s, 3).hp, 320);
  CHECK_EQ((int)battleSlot(s, 1).hp, 21);
  CHECK_EQ((int)battleSlot(s, 4).hp, 6);
  CHECK_EQ((int)battleSlot(s, 2).hp, 0);
  CHECK_EQ((int)battleSlot(s, 5).hp, 0);
  CHECK_EQ(countEv(log, BE_HEAL), 4);  // los cuatro que se curaron; el que ya estaba lleno no emite nada ni el caido
  // sin terreno no cura
  BattleState n = duelo();
  battleSlot(n, 0).hp = 100;
  BattleLog logN = {};
  battleStep(n, logN);
  CHECK_EQ((int)battleSlot(n, 0).hp, 100);
  CHECK_EQ(countEv(logN, BE_HEAL), 0);
}

TEST(terrain, relvado_la_cura_no_gasta_rng_y_ocurre_antes_del_veneno) {
  // Las dos luchas son iguales salvo el terreno: el rng del turno (elecciones y tiradas) es el mismo
  BattleState a = duelo(41), b = duelo(41);
  b.terrain = BT_GRASSY;
  b.terrainT = 5;
  b.terrainSrc = EFF_GRASSY_TERRAIN;
  BattleLog la = {}, lb = {};
  battleStep(a, la);
  battleStep(b, lb);
  CHECK_EQ(a.rng, b.rng);
  // orden del fin de turno: cura del Relvado, luego el veneno
  BattleState p = duelo(41);
  battleSlot(p, 0).status = BS_POISON;
  p.terrain = BT_GRASSY;
  p.terrainT = 5;
  p.terrainSrc = EFF_GRASSY_TERRAIN;
  BattleLog lp = {};
  battleStep(p, lp);
  // con la vida llena el Relvado va primero (no cura nada) y luego el veneno quita 1/8: 280. Si curara despues del veneno serian 300
  CHECK_EQ((int)battleSlot(p, 0).hp, 320 - 320 / BATTLE_POISON_DIV);
}

TEST(terrain, psiquico_los_golpes_con_prioridad_no_entran_ni_gastan_rng_y_la_ia_no_los_elige) {
  const uint8_t prio = conPrioridad(), normal = danoDe(TY_NORMAL);
  CHECK(BMOVES[prio].prio > 0);
  // el golpe con prioridad entra normalmente y el Psiquico lo bloquea (BE_BLOCK con el efecto del terreno), sin tocar el rng
  BattleState s = duelo(5);
  battleSlot(s, 3).type1 = TY_NORMAL;
  battleSlot(s, 0).move = prio;
  BattleLog sin = {};
  BattleState ref = s;
  battleAttackAt(ref, sin, 0, 3);
  CHECK(countEv(sin, BE_BLOCK) == 0);
  CHECK(battleSlot(ref, 3).hp < 320);
  s.terrain = BT_PSYCHIC;
  s.terrainT = 3;
  BattleLog log = {};
  const uint32_t rng0 = s.rng;
  battleAttackAt(s, log, 0, 3);
  CHECK_EQ(countEv(log, BE_BLOCK), 1);
  CHECK_EQ((int)log.ev[0].value, (int)EFF_PSYCHIC_TERRAIN);
  CHECK_EQ((int)battleSlot(s, 3).hp, 320);
  CHECK_EQ(s.rng, rng0);
  // un golpe normal del mismo mover si entra
  BattleState n = duelo(5);
  battleSlot(n, 3).type1 = TY_NORMAL;
  n.terrain = BT_PSYCHIC;
  n.terrainT = 3;
  battleSlot(n, 0).move = normal;
  BattleLog ln = {};
  battleAttackAt(n, ln, 0, 3);
  CHECK_EQ(countEv(ln, BE_BLOCK), 0);
  CHECK(battleSlot(n, 3).hp < 320);
  // el golpe estandar (prioridad 0) tambien
  BattleState e = duelo(5);
  battleSlot(e, 3).type1 = TY_NORMAL;
  e.terrain = BT_PSYCHIC;
  e.terrainT = 3;
  BattleLog le = {};
  battleAttackAt(e, le, 0, 3);
  CHECK_EQ(countEv(le, BE_BLOCK), 0);
  // la IA con terreno Psiquico elige el otro golpe de dano; sin terreno elige el de prioridad cuando es el que mas hace/derriba
  BattleState ia = duelo(5);
  battleSlot(ia, 3).type1 = TY_NORMAL;
  battleSlot(ia, 3).hp = 3;  // cualquiera derriba: gana el desempate (menor indice o mayor dano)
  battleSlot(ia, 0).moves[0] = prio;
  battleSlot(ia, 0).moves[1] = normal;
  ia.terrain = BT_PSYCHIC;
  ia.terrainT = 3;
  CHECK_EQ(battleChoose(ia, 0).move, normal);
  // Susto (prioridad 3): el Psiquico lo anula, en la IA y en el motor
  BattleState f = duelo(5);
  battleSlot(f, 3).type1 = TY_NORMAL;
  f.turn = 1;
  CHECK(battleSupportTarget(f, 0, EFF_FAKE_OUT) >= 0);
  f.terrain = BT_PSYCHIC;
  f.terrainT = 3;
  CHECK(battleSupportTarget(f, 0, EFF_FAKE_OUT) < 0);
  BattleLog lf = {};
  battleSupportAction(f, lf, accion(0, 3, EFF_FAKE_OUT, (uint8_t)battleStatusMoveOfEffect(EFF_FAKE_OUT)));
  CHECK(!battleSlot(f, 3).flinched);
  CHECK_EQ(countEv(lf, BE_SUPPORT), 0);
  // los otros terrenos no tocan la prioridad
  for (uint8_t terrain : {BT_ELECTRIC, BT_GRASSY, BT_MISTY}) {
    BattleState g = duelo(5);
    battleSlot(g, 3).type1 = TY_NORMAL;
    battleSlot(g, 0).move = prio;
    g.terrain = terrain;
    BattleLog lg = {};
    battleAttackAt(g, lg, 0, 3);
    CHECK_EQ(countEv(lg, BE_BLOCK), 0);
  }
}

TEST(terrain, duracion_cinco_turnos_el_de_uso_incluido_y_el_fin_se_anota) {
  for (int k = 0; k < 4; ++k) {
    BattleState s = duelo(9);
    battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = 30000;
    battleSlot(s, 3).type1 = TY_NORMAL;
    BattleMon& a = battleSlot(s, 0);
    a.hp = a.maxHp = 30000;
    a.st[4] = 200;  // actua primero: el terreno ya esta puesto cuando el rival intenta su status
    for (int i = 0; i < 3; ++i) a.moves[i] = BATTLE_MOVE_STD;
    // 2 golpes del tipo reforzado, o la proteccion que justifica el terreno: la IA lo usa en el turno 1
    battleSlot(s, 3).moves[0] = k == 0 ? (BMoveId)battleStatusMoveOfEffect(EFF_SLEEP)
                              : k == 1 ? danoDe(TY_GRASS) : k == 2 ? (BMoveId)battleStatusMoveOfEffect(EFF_BURN) : conPrioridad();
    if (k == 1) { a.moves[0] = danoDe(TY_GRASS); a.moves[1] = danoDe(TY_GRASS, 1); battleSlot(s, 3).moves[0] = BATTLE_MOVE_STD; }
    const BMoveId golpe = (BMoveId)(158 + k);
    a.moves[2] = golpe;
    if (k != 1) a.moves[0] = BATTLE_MOVE_STD;
    CHECK(battleTerrainWanted(s, 0, BT_ELECTRIC + k));
    BattleLog log = {};
    CHECK_EQ(battleChoose(s, 0).effect, (int)(EFF_ELECTRIC_TERRAIN + k));
    for (int turno = 1; turno <= 5; ++turno) {
      CHECK(battleStep(s, log));
      if (turno < 5) {
        CHECK_EQ((int)s.terrain, BT_ELECTRIC + k);
        CHECK_EQ((int)s.terrainT, 5 - turno);
      }
    }
    CHECK_EQ((int)s.terrain, (int)BT_NONE);
    CHECK_EQ((int)s.terrainT, 0);
    CHECK_EQ(countEv(log, BE_TERRAIN), 1);
    if (k == 0 || k == 2) CHECK_EQ(countEv(log, BE_STATUS), 0);  // el status del rival no entro mientras duraba el terreno
    CHECK_EQ((int)log.ev[0].type, (int)BE_START);
    int fin = -1;
    for (uint16_t i = 0; i < log.n; ++i)
      if (log.ev[i].type == BE_TIMER_END && battleIsTerrainEffect(log.ev[i].value)) fin = i;
    CHECK(fin >= 0);
    CHECK_EQ((int)log.ev[fin].value, (int)(EFF_ELECTRIC_TERRAIN + k));
    CHECK_EQ((int)log.ev[fin].turn, 5);
    CHECK_EQ((int)log.ev[fin].actor, (int)(BATTLE_NO_SLOT | BATTLE_NO_SLOT << 4));
    // el BE_TERRAIN: actor = quien lo uso, value = BT_*, mismo turno y justo tras el BE_SUPPORT
    int ini = -1;
    for (uint16_t i = 0; i < log.n; ++i)
      if (log.ev[i].type == BE_TERRAIN) ini = i;
    CHECK_EQ((int)log.ev[ini].value, BT_ELECTRIC + k);
    CHECK_EQ((int)(log.ev[ini].actor & 15), 0);
    CHECK_EQ((int)(log.ev[ini].actor >> 4), (int)BATTLE_NO_SLOT);
    CHECK_EQ((int)log.ev[ini - 1].type, (int)BE_SUPPORT);
    CHECK_EQ((int)log.ev[ini - 1].value, (int)(EFF_ELECTRIC_TERRAIN + k));
    // pasados los 5 turnos, la IA lo puede volver a usar (ya no esta activo)
    BattleState t = s;
    CHECK(battleTerrainWanted(t, 0, BT_ELECTRIC + k));
    t.terrain = BT_ELECTRIC + k;
    t.terrainT = 2;
    CHECK(!battleTerrainWanted(t, 0, BT_ELECTRIC + k));  // no repite mientras dura
  }
}

TEST(terrain, un_terreno_nuevo_sustituye_al_anterior_y_repetir_el_mismo_no_hace_nada) {
  BattleState s = duelo(3);
  battleSlot(s, 3).type1 = TY_NORMAL;
  BattleLog log = {};
  const uint32_t rng0 = s.rng;
  battleSupportAction(s, log, accion(0, 0, EFF_ELECTRIC_TERRAIN, T_ELEC));
  CHECK_EQ((int)s.terrain, (int)BT_ELECTRIC);
  CHECK_EQ((int)s.terrainT, 5);
  CHECK_EQ((int)s.terrainSrc, (int)EFF_ELECTRIC_TERRAIN);
  CHECK_EQ((int)s.terrainBy, 1);
  CHECK_EQ(s.rng, rng0);  // activar un terreno no gasta rng
  CHECK_EQ(countEv(log, BE_SUPPORT), 1);
  CHECK_EQ(countEv(log, BE_TERRAIN), 1);
  CHECK_EQ((int)battleSlot(s, 0).cooldown, (int)BATTLE_COOLDOWN);
  s.terrainT = 2;
  battleSupportAction(s, log, accion(3, 3, EFF_GRASSY_TERRAIN, T_GRASS));  // el rival lo reemplaza
  CHECK_EQ((int)s.terrain, (int)BT_GRASSY);
  CHECK_EQ((int)s.terrainT, 5);  // plazo nuevo
  CHECK_EQ((int)s.terrainSrc, (int)EFF_GRASSY_TERRAIN);
  CHECK_EQ((int)s.terrainBy, 4);
  CHECK_EQ(countEv(log, BE_TERRAIN), 2);
  const int antes = log.n;
  s.terrainT = 3;
  battleSupportAction(s, log, accion(0, 0, EFF_GRASSY_TERRAIN, T_GRASS));  // el mismo: no es un uso
  CHECK_EQ(countEv(log, BE_TERRAIN), 2);
  CHECK_EQ(countEv(log, BE_SUPPORT), 2);
  CHECK_EQ((int)s.terrainT, 3);  // el plazo no se renueva
  CHECK(log.n >= antes);
  // el reemplazo no deja un fin del anterior: solo termina el vigente, una vez
  for (int i = 0; i < 6; ++i) battleStep(s, log);
  int fines = 0;
  for (uint16_t i = 0; i < log.n; ++i) fines += log.ev[i].type == BE_TIMER_END && battleIsTerrainEffect(log.ev[i].value);
  CHECK_EQ(fines, 1);
}

TEST(terrain, interaccion_con_el_clima_el_dano_se_multiplica_y_cada_plazo_corre_por_separado) {
  // Tormenta (Electrico x3/2) + Terreno Electrico (x13/10) = 39/20; Relvado y lluvia: Agua x3/2 y Planta x13/10 por separado
  BattleState s = duelo();
  battleSlot(s, 3).type1 = TY_NORMAL;
  BattleMon& a = battleSlot(s, 0);
  a.move = danoDe(TY_ELECTRIC);
  s.wx = BW_STORM;
  s.terrain = BT_ELECTRIC;
  s.terrainT = 4;
  int num, den;
  battleFx(s, a, battleSlot(s, 3), num, den);
  CHECK_EQ(num * 20, den * 39);
  const int con = battleEstimateDamage(s, a, 3);
  s.terrain = BT_NONE;
  const int solo = battleEstimateDamage(s, a, 3);
  s.wx = BW_NONE;
  const int base = battleEstimateDamage(s, a, 3);
  CHECK(con > solo && solo > base);
  s.wx = BW_RAIN;
  s.terrain = BT_GRASSY;
  a.move = danoDe(TY_WATER);
  battleFx(s, a, battleSlot(s, 3), num, den);
  CHECK_EQ(num * 2, den * 3);  // el agua solo lo refuerza la lluvia
  a.move = danoDe(TY_GRASS);
  battleFx(s, a, battleSlot(s, 3), num, den);
  CHECK_EQ(num * 10, den * 13);  // la planta solo el Relvado
  s.wx = BW_SUN;
  s.terrain = BT_MISTY;
  a.move = danoDe(TY_FIRE);
  battleFx(s, a, battleSlot(s, 3), num, den);
  CHECK_EQ(num * 2, den * 3);
  a.move = danoDe(TY_DRAGON);
  battleFx(s, a, battleSlot(s, 3), num, den);
  CHECK_EQ(num * 2, den * 1);  // la Nevoa corta el Dragon a la mitad (el Sol no lo toca)

  // plazos independientes: el clima de golpe (5 turnos) y el terreno (5 turnos) corren por separado
  BattleState t = duelo();
  t.wxBase = BW_NONE;
  t.wx = BW_RAIN;
  t.wxT = 2;
  t.wxSrc = EFF_RAIN;
  t.terrain = BT_GRASSY;
  t.terrainT = 4;
  t.terrainSrc = EFF_GRASSY_TERRAIN;
  BattleLog log = {};
  battleStep(t, log);
  CHECK_EQ((int)t.wx, (int)BW_RAIN);
  battleStep(t, log);  // acaba el clima, el terreno sigue
  CHECK_EQ((int)t.wx, (int)BW_NONE);
  CHECK_EQ((int)t.terrain, (int)BT_GRASSY);
  battleStep(t, log);
  CHECK_EQ((int)t.terrain, (int)BT_GRASSY);
  battleStep(t, log);  // acaba el terreno
  CHECK_EQ((int)t.terrain, (int)BT_NONE);
  CHECK_EQ(countEv(log, BE_TIMER_END), 2);
  // cambiar el clima en plena lucha no apaga el terreno ni al reves
  BattleState u = duelo();
  battleSlot(u, 3).type1 = TY_NORMAL;
  battleSupportAction(u, log, accion(0, 0, EFF_PSYCHIC_TERRAIN, T_PSY));
  battleSupportAction(u, log, accion(3, 3, EFF_RAIN, (uint8_t)battleStatusMoveOfEffect(EFF_RAIN)));
  CHECK_EQ((int)u.terrain, (int)BT_PSYCHIC);
  CHECK_EQ((int)u.wx, (int)BW_RAIN);
  battleSupportAction(u, log, accion(0, 0, EFF_ELECTRIC_TERRAIN, T_ELEC));
  CHECK_EQ((int)u.wx, (int)BW_RAIN);
  CHECK_EQ((int)u.wxT, (int)BATTLE_WX_TURNS);
}

TEST(terrain, regla_de_la_ia_dos_golpes_del_tipo_o_proteccion_util_y_no_repite) {
  const BMoveId e1 = danoDe(TY_ELECTRIC), e2 = danoDe(TY_ELECTRIC, 1), g1 = danoDe(TY_GRASS), g2 = danoDe(TY_GRASS, 1);
  const BMoveId p1 = danoDe(TY_PSYCHIC), p2 = danoDe(TY_PSYCHIC, 1);
  const BMoveId sleep = (BMoveId)battleStatusMoveOfEffect(EFF_SLEEP), poison = (BMoveId)battleStatusMoveOfEffect(EFF_POISON);
  const BMoveId prio = conPrioridad(), dragon = danoDe(TY_DRAGON);
  auto limpio = [&]() {
    BattleState s = duelo();
    for (int slot = 0; slot < 6; ++slot) {
      if (slot != 0 && slot != 3) battleSlot(s, slot) = BattleMon{};
      for (BMoveId& m : battleSlot(s, slot).moves) m = BATTLE_MOVE_STD;
    }
    return s;
  };
  // Electrico / Relvado / Psiquico: 2 o mas golpes del tipo, y mas que el rival
  {
    BattleState s = limpio();
    battleSlot(s, 0).moves[0] = e1;
    CHECK(!battleTerrainWanted(s, 0, BT_ELECTRIC));  // solo 1
    battleSlot(s, 0).moves[1] = e2;
    CHECK(battleTerrainWanted(s, 0, BT_ELECTRIC));
    CHECK(!battleTerrainWanted(s, 0, BT_GRASSY));
    battleSlot(s, 3).moves[0] = e1;
    battleSlot(s, 3).moves[1] = e2;  // el rival tiene tantos como yo: no vale la pena
    CHECK(!battleTerrainWanted(s, 0, BT_ELECTRIC));
    battleSlot(s, 3).moves[0] = BATTLE_MOVE_STD;
    CHECK(battleTerrainWanted(s, 0, BT_ELECTRIC));
    battleSlot(s, 3).hp = 0;
    battleSlot(s, 0).moves[0] = g1;
    battleSlot(s, 0).moves[1] = g2;
    CHECK(battleTerrainWanted(s, 0, BT_GRASSY));
    battleSlot(s, 0).moves[0] = p1;
    battleSlot(s, 0).moves[1] = p2;
    CHECK(battleTerrainWanted(s, 0, BT_PSYCHIC));
    CHECK(!battleTerrainWanted(s, 0, BT_NONE));
    // los golpes de estado no cuentan, y un puesto caido tampoco
    battleSlot(s, 0).moves[0] = T_ELEC;
    battleSlot(s, 0).moves[1] = T_ELEC;
    CHECK(!battleTerrainWanted(s, 0, BT_ELECTRIC));
    battleSlot(s, 0).moves[0] = e1;
    battleSlot(s, 0).moves[1] = e2;
    battleSlot(s, 0).hp = 0;
    CHECK(!battleTerrainWanted(s, 0, BT_ELECTRIC));
  }
  // no repite mientras dura, y no pisa un terreno vigente que tambien le conviene
  {
    BattleState s = limpio();
    battleSlot(s, 0).moves[0] = e1;
    battleSlot(s, 0).moves[1] = e2;
    battleSlot(s, 0).moves[2] = g1;
    battleSlot(s, 0).moves[3] = g2;
    CHECK(battleTerrainWanted(s, 0, BT_ELECTRIC) && battleTerrainWanted(s, 0, BT_GRASSY));
    s.terrain = BT_ELECTRIC;
    s.terrainT = 3;
    CHECK(!battleTerrainWanted(s, 0, BT_ELECTRIC));
    CHECK(!battleTerrainWanted(s, 0, BT_GRASSY));  // el vigente le conviene: no lo pisa
    s.terrain = BT_MISTY;                           // uno que no le conviene si
    CHECK(battleTerrainWanted(s, 0, BT_ELECTRIC));
    s.terrain = BT_NONE;
    CHECK(battleTerrainWanted(s, 0, BT_ELECTRIC));
  }
  // Electrico (proteccion): un rival puede dormir y yo tengo menos puestos que pueden dormir
  {
    BattleState s = limpio();
    CHECK(!battleTerrainWanted(s, 0, BT_ELECTRIC));
    battleSlot(s, 3).moves[0] = sleep;
    CHECK(battleTerrainWanted(s, 0, BT_ELECTRIC));
    battleSlot(s, 0).moves[0] = sleep;  // yo tambien: empata, no sirve
    CHECK(!battleTerrainWanted(s, 0, BT_ELECTRIC));
    BattleState sup = limpio();
    battleSlot(sup, 3).support = EFF_SLEEP;  // por el suporte del rival, no por un golpe
    CHECK(battleTerrainWanted(sup, 0, BT_ELECTRIC));
    // y desde el lado del rival (side 1) cambia el sentido
    CHECK(!battleTerrainWanted(sup, 1, BT_ELECTRIC));
  }
  // Nevoa (proteccion): un rival puede dar un status; no la usa si lleva mas golpes de Dragon que el rival
  {
    BattleState s = limpio();
    CHECK(!battleTerrainWanted(s, 0, BT_MISTY));
    battleSlot(s, 3).moves[0] = poison;
    CHECK(battleTerrainWanted(s, 0, BT_MISTY));
    battleSlot(s, 0).moves[0] = dragon;
    CHECK(!battleTerrainWanted(s, 0, BT_MISTY));  // me costaria mi Dragon
    battleSlot(s, 3).moves[1] = dragon;
    CHECK(battleTerrainWanted(s, 0, BT_MISTY));
  }
  // Psiquico (proteccion): el rival tiene mas puestos con prioridad (o Susto) que yo
  {
    BattleState s = limpio();
    CHECK(!battleTerrainWanted(s, 0, BT_PSYCHIC));
    battleSlot(s, 3).moves[0] = prio;
    CHECK(battleTerrainWanted(s, 0, BT_PSYCHIC));
    battleSlot(s, 0).moves[0] = prio;
    CHECK(!battleTerrainWanted(s, 0, BT_PSYCHIC));
    BattleState f = limpio();
    battleSlot(f, 3).support = EFF_FAKE_OUT;
    CHECK(battleTerrainWanted(f, 0, BT_PSYCHIC));
  }
  // battleChoose: sin la regla, el golpe de terreno no sale; con ella, sale como primer accion
  BattleState s = limpio();
  battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = 30000;  // el golpe del puesto 0 quita poco: gastar la accion cuesta poco
  battleSlot(s, 0).moves[0] = e1;
  battleSlot(s, 0).moves[3] = T_ELEC;
  CHECK_EQ(battleChoose(s, 0).effect, (int)EFF_NONE);
  battleSlot(s, 0).moves[1] = e2;
  const BattleAction act = battleChoose(s, 0);
  CHECK_EQ(act.effect, (int)EFF_ELECTRIC_TERRAIN);
  CHECK_EQ(act.target, 0);
  CHECK_EQ((int)act.move, (int)T_ELEC);
  s.terrain = BT_ELECTRIC;
  s.terrainT = 3;
  CHECK_EQ(battleChoose(s, 0).effect, (int)EFF_NONE);  // ya esta puesto: ataca
}

TEST(terrain, la_ia_solo_gasta_la_accion_si_su_golpe_quita_poco_y_solo_en_los_primeros_turnos) {
  const uint8_t e1 = danoDe(TY_ELECTRIC), e2 = danoDe(TY_ELECTRIC, 1);
  BattleState s = duelo();
  for (int slot : {1, 2, 4, 5}) battleSlot(s, slot) = BattleMon{};
  battleSlot(s, 0).moves[0] = e1;
  battleSlot(s, 0).moves[1] = e2;
  battleSlot(s, 0).moves[3] = T_ELEC;
  const int dano = battleBestDamageOf(s, 0);  // el mayor de sus dos golpes de dano contra el unico rival
  CHECK(dano > 0);
  // vida media del rival: el golpe quita menos del 25 % -> low impact -> abre el terreno (turno 1 y 2); a partir del 3 no
  battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = (uint16_t)(dano * 100 / BATTLE_TERRAIN_LOWIMPACT_PCT + 10 * (dano > 0));
  CHECK(battleIsLowImpact(s, 0));
  s.turn = 1;
  CHECK_EQ(battleChoose(s, 0).effect, (int)EFF_ELECTRIC_TERRAIN);
  s.turn = 2;
  CHECK_EQ(battleChoose(s, 0).effect, (int)EFF_ELECTRIC_TERRAIN);
  s.turn = 3;
  CHECK_EQ(battleChoose(s, 0).effect, (int)EFF_NONE);
  // un golpe que quita el 25 % o mas: ataca (cuesta demasiado)
  s.turn = 1;
  battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = (uint16_t)(dano * 100 / BATTLE_TERRAIN_LOWIMPACT_PCT - 1);
  CHECK(!battleIsLowImpact(s, 0));
  CHECK_EQ(battleChoose(s, 0).effect, (int)EFF_NONE);
  // sin rival en pie no hay nada que medir
  BattleState vacio = s;
  battleSlot(vacio, 3).hp = 0;
  CHECK(!battleIsLowImpact(vacio, 0));
}

TEST(terrain, replay_el_evento_se_pega_a_su_accion_y_el_fin_lo_apaga) {
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {1, 0xf0, BE_SUPPORT, EFF_GRASSY_TERRAIN},   // actor 0 usa Terreno Relvado
    {1, 0xf0, BE_TERRAIN, BT_GRASSY},
    {1, 0x00, BE_HEAL, 200},                    // la cura del fin de turno cuelga de la misma accion
    {2, 0xf3, BE_SUPPORT, EFF_PSYCHIC_TERRAIN},  // el rival lo reemplaza
    {2, 0xf3, BE_TERRAIN, BT_PSYCHIC},
    {6, 0xff, BE_TIMER_END, EFF_PSYCHIC_TERRAIN},
    {6, 0xff, BE_END, 0},
  }, 8, false};
  CHECK_EQ(replayCountActions(log), 5);  // start, uso 1 (+terreno +cura), uso 2 (+terreno), fin del plazo, end
  const bool present[6] = {true, false, false, true, false, false};
  Replay r;
  replayInit(r, log, present);
  CHECK_EQ((int)r.view.terrain, 0);
  uint16_t head = 0;
  CHECK(replayNext(r, head));
  CHECK_EQ((int)r.view.terrain, 0);
  CHECK(replayNext(r, head));
  CHECK_EQ(head, 1);
  CHECK_EQ((int)r.view.terrain, (int)BT_GRASSY);
  CHECK(replayNext(r, head));
  CHECK_EQ(head, 4);
  CHECK_EQ((int)r.view.terrain, (int)BT_PSYCHIC);
  CHECK(replayNext(r, head));
  CHECK_EQ(head, 6);
  CHECK_EQ((int)r.view.terrain, 0);
  CHECK(replayNext(r, head));
  CHECK(!replayNext(r, head));
  // una lucha de verdad: lo que ve el replay al final es lo que dejo el motor; clima y terreno coexisten en la vista
  BattleState s = duelo(13);
  battleSlot(s, 3).type1 = TY_NORMAL;
  s.wxBase = BW_NONE;
  battleSlot(s, 0).moves[0] = danoDe(TY_ELECTRIC);
  battleSlot(s, 0).moves[1] = danoDe(TY_ELECTRIC, 1);
  battleSlot(s, 0).moves[2] = T_ELEC;
  BattleLog real = {};
  for (int i = 0; i < 3; ++i) battleStep(s, real);
  Replay rr;
  replayInit(rr, real, present);
  CHECK_EQ((int)rr.actions, (int)replayCountActions(real));
  while (replayNext(rr, head)) {}
  CHECK_EQ((int)rr.view.terrain, (int)s.terrain);
  CHECK_EQ((int)rr.view.terrain, (int)BT_ELECTRIC);
  CHECK_EQ((int)rr.view.wx, (int)s.wx);
}

TEST(terrain, textos_en_en_y_pt_ascii_con_la_linea_del_replay) {
  static const char* const EN[4] = {"Electric Terrain", "Grassy Terrain", "Misty Terrain", "Psychic Terrain"};
  static const char* const PT[4] = {"Terreno eletrico", "Terreno relvado", "Terreno de nevoa", "Terreno psiquico"};
  for (int k = 0; k < 4; ++k) {
    gLang = LANG_EN;
    CHECK_EQ(std::string(T((StrId)(S_BT_ELECTRIC + k))), std::string(EN[k]));
    gLang = LANG_PT;
    CHECK_EQ(std::string(T((StrId)(S_BT_ELECTRIC + k))), std::string(PT[k]));
    for (const char* p = T((StrId)(S_BT_ELECTRIC + k)); *p; ++p) CHECK((unsigned char)*p < 128);
  }
  char line[96];
  gLang = LANG_EN;
  formatReplay(line, sizeof(line), S_REPLAY_TERRAIN, T(S_BT_ELECTRIC));
  CHECK_EQ(std::string(line), std::string("Electric Terrain!"));
  gLang = LANG_PT;
  formatReplay(line, sizeof(line), S_REPLAY_TERRAIN, T(S_BT_ELECTRIC));
  CHECK_EQ(std::string(line), std::string("Terreno eletrico ativo!"));
  for (const char* p = T(S_REPLAY_TERRAIN); *p; ++p) CHECK((unsigned char)*p < 128);
  gLang = LANG_DEFAULT;
}

TEST(terrain, el_log_cabe_con_holgura_aun_con_terreno_y_cura_en_mil_luchas) {
  int maxLog = 0, terrenos = 0, fines = 0, curas = 0;
  for (uint32_t seed = 1; seed <= 1000; ++seed) {
    uint32_t rng = seed * 2654435761u ^ 0x13579bdfu;
    Athlete team[2][3];
    uint8_t lv[2][3];
    for (int slot = 0; slot < 6; ++slot) {
      Athlete& a = team[slot / 3][slot % 3];
      a = athleteOf(1 + battleRandom(rng) % BATTLE_COUNT);
      a.held = slot % 3 == 0 ? HELD_SASH : HELD_LEFTOVERS;
      a.kit = KIT_BERRY_HEAL | KIT_BERRY_CURE;
      for (int k = 0; k < 4; ++k) a.moves[k] = (BMoveId)(1 + battleRandom(rng) % BMOVE_COUNT);
      a.moves[battleRandom(rng) % 4] = (BMoveId)(1 + 158 + battleRandom(rng) % 4);  // siempre uno de terreno
      lv[slot / 3][slot % 3] = 50 + battleRandom(rng) % 45;
    }
    BattleState s;
    battleInit(s, team, lv, seed, nullptr, (uint8_t)(battleRandom(rng) % BW_COUNT), true);
    BattleLog log = {};
    battleRun(s, log);
    CHECK(!log.overflow);
    terrenos += countEv(log, BE_TERRAIN);
    curas += countEv(log, BE_HEAL);
    for (uint16_t i = 0; i < log.n; ++i) fines += log.ev[i].type == BE_TIMER_END && battleIsTerrainEffect(log.ev[i].value);
    if (log.n > maxLog) maxLog = log.n;
    // un terreno vigente al terminar tiene turnos por delante y su efecto en la vista del replay coincide
    bool present[6];
    for (int i = 0; i < 6; ++i) present[i] = battleSlot(s, i).maxHp > 0;
    Replay r;
    replayInit(r, log, present);
    uint16_t head;
    while (replayNext(r, head)) {}
    CHECK_EQ((int)r.view.terrain, (int)s.terrain);
    CHECK_EQ((int)r.view.wx, (int)s.wx);
  }
  CHECK(terrenos > 40 && fines > 10);  // la IA los usa poco (solo con la regla y un puesto de bajo impacto); aqui hay uno de terreno por equipo
  CHECK(maxLog < BATTLE_LOG_MAX);
  std::printf("  log max (1000 luchas con golpes de terreno, objetos, bayas y clima): %d/%d (BE_TERRAIN=%d, fines=%d, BE_HEAL=%d)\n", maxLog, BATTLE_LOG_MAX,
              terrenos, fines, curas);
}

TEST(terrain, los_conjuntos_automaticos_de_la_8_12_no_cambian_salvo_el_hueco_del_terreno) {
  // Huella de battleAutoMoves de las 1025 especies a seis niveles (1, 15, 30, 50, 70, 100), medida en el arbol de la 8.12 con
  // golden_terrain.cpp sets: los conjuntos que no llevan un golpe de terreno son los de siempre, bit a bit.
  uint64_t xorSin = 0;
  int sin = 0, con = 0;
  for (uint16_t dex = 1; dex <= BMOVE_SPECIES; ++dex)
    for (uint16_t lv : TERRAIN_SET_LEVELS) {
      BMoveId m[4];
      battleAutoMoves(dex, lv, 0, m);
      int terrenos = 0, damage = 0, first3 = 0;
      uint8_t terrain = BT_NONE;
      for (int k = 0; k < 4; ++k) {
        if (m[k] == BATTLE_MOVE_STD) continue;
        if (battleIsTerrainEffect(BMOVES[m[k]].eff)) {
          ++terrenos;
          terrain = battleTerrainOfEffect(BMOVES[m[k]].eff);
          CHECK_EQ(k, 3);  // en el ultimo hueco
        } else if (BMOVES[m[k]].cat != 2 && BMOVES[m[k]].power > 0) {
          ++damage;
        }
      }
      CHECK(terrenos <= 1);
      CHECK(damage >= 1);  // nunca se queda sin ataque
      if (terrenos) {
        ++con;
        const uint8_t type = battleTerrainBoostType(terrain);
        CHECK(type != BATTLE_TYPE_NONE);  // solo Electrico, Relvado y Psiquico (la Nevoa es de eleccion manual)
        for (int k = 0; k < 3; ++k) first3 += BMOVES[m[k]].cat != 2 && BMOVES[m[k]].type == type;
        CHECK(first3 >= 2);
      } else {
        ++sin;
        xorSin ^= terrainSetHash(dex, lv, m);
      }
    }
  CHECK_EQ(sin, 6129);
  CHECK_EQ(con, 21);
  CHECK_EQ(xorSin, 0xa869606b78ae81ceull);
}
