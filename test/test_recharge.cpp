// Fase 8.12 (D8): golpes fuertes con recarga (Hyper Beam y parientes): lista curada, conjunto automatico,
// motor (estado recharge, BE_RECHARGE sin gastar rng), regla de la IA, replay, i18n y determinismo.
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../i18n.h"
#include "../pet.h"
#include "../battle_moveset.h"
#include "battle_moves_en.h"
#include "../battle_replay.h"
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

BattleMon mon(uint8_t type1, uint8_t type2 = BATTLE_TYPE_NONE) {
  BattleMon m = {};
  m.dex = 6;
  m.lv = 50;
  m.hp = m.maxHp = 300;
  for (uint16_t& st : m.st) st = 120;
  m.type1 = type1;
  m.type2 = type2;
  m.support = m.passive = EFF_NONE;
  return m;
}

BattleState duelo(uint32_t seed = 17) {  // seed 17: tirada del 85 %, sin fallo ni critico en precision >= 90
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = seed;
  battleSlot(s, 0) = mon(TY_FIRE);
  battleSlot(s, 3) = mon(TY_NORMAL);
  return s;
}

int countEv(const BattleLog& log, uint8_t type, int slot = -1) {
  int n = 0;
  for (uint16_t i = 0; i < log.n; ++i)
    if (log.ev[i].type == type && (slot < 0 || (log.ev[i].actor & 15) == slot)) ++n;
  return n;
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

TEST(recharge, ocho_golpes_al_final_de_bmoves_sin_mover_indices_antiguos) {
  static const char* const EXPECTED[8] = {
    "Hyper Beam", "Giga Impact", "Blast Burn", "Hydro Cannon",
    "Frenzy Plant", "Roar of Time", "Rock Wrecker", "Prismatic Laser"
  };
  CHECK(BMOVE_COUNT >= 158);  // 8.13 agrega 4 golpes de terreno despues de estos
  for (int i = 0; i < 150; ++i) CHECK(!battleIsRechargeMove(i));
  for (int k = 0; k < 8; ++k) {
    const int idx = 150 + k;
    CHECK_EQ(std::string(BMOVE_NAME_EN[idx]), std::string(EXPECTED[k]));
    CHECK(battleIsRechargeMove(idx));
    CHECK(BMOVES[idx].cat < 2);
    CHECK(BMOVES[idx].power >= 150);
    CHECK(BMOVE_NAME_PT[idx][0] != 0);
    for (const char* p = BMOVE_NAME_PT[idx]; *p; ++p)
      CHECK_MSG((unsigned char)*p < 128, std::string("PT no ASCII: ") + BMOVE_NAME_PT[idx]);
  }
  // Iniciales finales aprenden el suyo por tutor al nivel 50; los demas, por nivel del CSV.
  CHECK(aprendio(6, 50, idxDe("Blast Burn")));
  CHECK(!aprendio(6, 49, idxDe("Blast Burn")));
  CHECK(aprendio(9, 50, idxDe("Hydro Cannon")));
  CHECK(aprendio(3, 50, idxDe("Frenzy Plant")));
  CHECK(aprendio(143, 60, idxDe("Hyper Beam")));
  CHECK(aprendio(142, 60, idxDe("Giga Impact")));
  CHECK(aprendio(483, 90, idxDe("Roar of Time")));
  CHECK(aprendio(464, 80, idxDe("Rock Wrecker")));
  CHECK(aprendio(800, 90, idxDe("Prismatic Laser")));
}

TEST(recharge, conjunto_automatico_conserva_ataque_normal_y_como_mucho_una_recarga) {
  for (uint16_t dex = 1; dex <= BMOVE_SPECIES; ++dex) {
    for (uint16_t lv : {1, 30, 50, 60, 90, 100}) {
      BMoveId moves[4];
      battleAutoMoves(dex, lv, 0, moves);
      CHECK(!battleIsRechargeMove(moves[0]));  // el principal nunca es de recarga
      int recargas = 0;
      for (BMoveId m : moves) recargas += battleIsRechargeMove(m);
      CHECK(recargas <= 1);
    }
  }
  BMoveId ch[4], ae[4], gy[4];
  battleAutoMoves(6, 50, 0, ch);
  CHECK_EQ(ch[0], idxDe("Flamethrower"));
  CHECK_EQ(ch[1], idxDe("Air Slash"));
  CHECK_EQ(ch[2], idxDe("Blast Burn"));
  battleAutoMoves(142, 60, 0, ae);  // Aerodactyl aprende Hyper Beam y Giga Impact: elige el fisico
  CHECK(battle_moveset_detail::contains(ae, 4, idxDe("Giga Impact")));
  CHECK(!battle_moveset_detail::contains(ae, 4, idxDe("Hyper Beam")));
  battleAutoMoves(130, 60, 0, gy);  // Gyarados (Atq 125 vs AtqEsp 60) no pierde cobertura por Hyper Beam especial
  CHECK(!battle_moveset_detail::contains(gy, 4, idxDe("Hyper Beam")));
}

TEST(recharge, golpe_que_entra_activa_recarga_pierde_el_turno_siguiente_sin_gastar_rng_y_luego_vuelve) {
  const BMoveId blast = idxDe("Blast Burn"), flame = idxDe("Flamethrower");
  BattleState s = duelo(17);
  BattleMon& a = battleSlot(s, 0);
  BattleMon& d = battleSlot(s, 3);
  a.st[4] = 200;
  d.hp = d.maxHp = 2000;
  d.st[0] = d.st[2] = 20;  // el rival no derriba a actor
  a.moves[0] = flame;
  a.moves[1] = blast;
  // Forzamos la accion del turno 1 con Blast Burn y dejamos que battleStep corra el turno 2 y 3.
  BattleLog log = {};
  s.turn = 1;
  battleAttack(s, log, {0, 3, EFF_NONE, 0, 200, 0, blast});
  CHECK_EQ((int)a.recharge, 1);
  CHECK_EQ(a.rechargeMove, blast);
  CHECK_EQ(countEv(log, BE_MOVE, 0), 1);

  // En el turno siguiente (battleActionBlocked directo): emite BE_RECHARGE sin tocar s.rng.
  BattleState checkRng = s;
  BattleLog skipLog = {};
  const uint32_t rngBefore = checkRng.rng;
  CHECK(battleActionBlocked(checkRng, skipLog, 0));
  CHECK_EQ(checkRng.rng, rngBefore);
  CHECK_EQ((int)battleSlot(checkRng, 0).recharge, 0);
  CHECK_EQ((int)skipLog.n, 1);
  CHECK_EQ((int)skipLog.ev[0].type, (int)BE_RECHARGE);
  CHECK_EQ((int)(skipLog.ev[0].actor & 15), 0);
  CHECK_EQ((int)(skipLog.ev[0].actor >> 4), (int)BATTLE_NO_SLOT);
  CHECK_EQ((int)skipLog.ev[0].value, (int)blast);

  // Y en battleStep completo: turno 2 pierde la accion (BE_RECHARGE), turno 3 vuelve a atacar.
  const uint16_t hpAfterT1 = d.hp;
  CHECK(battleStep(s, log));  // turno 2
  CHECK_EQ((int)a.recharge, 0);
  CHECK_EQ(d.hp, hpAfterT1);  // el puesto 0 no pego en el turno 2
  CHECK_EQ(countEv(log, BE_RECHARGE, 0), 1);
  CHECK(battleStep(s, log));  // turno 3
  CHECK(d.hp < hpAfterT1);    // volvio a pegar en el turno 3
  CHECK_EQ(countEv(log, BE_RECHARGE, 0), 1);
}

TEST(recharge, derribar_en_3v3_tambien_exige_recargar_si_sigue_la_lucha) {
  const BMoveId blast = idxDe("Blast Burn"), flame = idxDe("Flamethrower");
  BattleState s = duelo(17);
  BattleMon& a = battleSlot(s, 0);
  a.st[4] = 200;
  a.moves[0] = flame;
  a.moves[1] = blast;
  battleSlot(s, 3).hp = 120;  // Flamethrower no llega, Blast Burn lo derriba
  battleSlot(s, 3).maxHp = 500;
  battleSlot(s, 4) = mon(TY_WATER);
  battleSlot(s, 4).hp = battleSlot(s, 4).maxHp = 900;
  battleSlot(s, 4).st[0] = battleSlot(s, 4).st[2] = 20;
  CHECK(battleEstimateDamage(s, [&] { BattleMon x = a; x.move = flame; return x; }(), 3) < 120);
  CHECK(battleEstimateDamage(s, [&] { BattleMon x = a; x.move = blast; return x; }(), 3) >= 120);

  BattleLog log = {};
  CHECK(battleStep(s, log));  // T1: elige Blast Burn para derribar al puesto 3
  CHECK_EQ((int)battleSlot(s, 3).hp, 0);
  CHECK_EQ((int)a.recharge, 1);
  const uint16_t hpFoe4 = battleSlot(s, 4).hp;
  CHECK(battleStep(s, log));  // T2: pierde su accion recargando
  CHECK_EQ(countEv(log, BE_RECHARGE, 0), 1);
  CHECK_EQ(battleSlot(s, 4).hp, hpFoe4);
  CHECK_EQ((int)a.recharge, 0);
}

TEST(recharge, fallo_proteger_e_inmunidad_no_activan_la_recarga) {
  const BMoveId hyper = idxDe("Hyper Beam");
  // 1) Proteger bloquea: no recarga
  {
    BattleState s = duelo(17);
    battleSlot(s, 0).move = hyper;
    battleSlot(s, 3).protectT = 1;
    BattleLog log = {};
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ(countEv(log, BE_BLOCK, 0), 1);
    CHECK_EQ((int)battleSlot(s, 0).recharge, 0);
  }
  // 2) Inmunidad (Normal contra Fantasma): no hace dano, no recarga
  {
    BattleState s = duelo(17);
    battleSlot(s, 0).move = hyper;
    battleSlot(s, 3).type1 = TY_GHOST;
    BattleLog log = {};
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ((int)battleSlot(s, 0).recharge, 0);
  }
  // 3) Fallo por precision (90 %): buscamos una semilla que falle y comprobamos que no recarga
  {
    bool vioFallo = false;
    for (uint32_t seed = 1; seed <= 200 && !vioFallo; ++seed) {
      BattleState s = duelo(seed);
      battleSlot(s, 0).move = hyper;
      BattleLog log = {};
      battleAttackAt(s, log, 0, 3);
      if (countEv(log, BE_MISS, 0)) {
        vioFallo = true;
        CHECK_EQ((int)battleSlot(s, 0).recharge, 0);
      }
    }
    CHECK(vioFallo);
  }
}

TEST(recharge, paralisis_y_susto_no_dejan_la_recarga_colgada_para_un_tercer_turno) {
  const BMoveId blast = idxDe("Blast Burn");
  for (uint32_t seed = 1; seed <= 40; ++seed) {
    BattleState s = duelo(seed);
    BattleMon& a = battleSlot(s, 0);
    a.recharge = 1;
    a.rechargeMove = blast;
    a.status = BS_PARALYSIS;
    BattleLog log = {};
    const uint32_t rng0 = s.rng;
    CHECK(battleActionBlocked(s, log, 0));
    CHECK_EQ(s.rng, rng0);  // ni siquiera tira el 25 % de paralisis
    CHECK_EQ((int)a.recharge, 0);
    CHECK_EQ(countEv(log, BE_RECHARGE, 0), 1);
  }
  // Si recibe Susto en el turno de recarga, pierde ese turno pero queda libre para el siguiente.
  BattleState s = duelo(17);
  BattleMon& a = battleSlot(s, 0);
  battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = 2000;
  a.recharge = 1;
  a.rechargeMove = blast;
  a.flinched = true;
  BattleLog log = {};
  CHECK(battleStep(s, log));
  CHECK_EQ((int)a.recharge, 0);
  // La IA de Proteger no gasta Proteger ante un rival que esta recargando este turno.
  BattleState p = duelo(17);
  battleSlot(p, 0).hp = 10;
  battleSlot(p, 0).moves[0] = idxDe("Protect");
  battleSlot(p, 0).moves[1] = idxDe("Flamethrower");
  battleSlot(p, 3).st[0] = 500;
  battleSlot(p, 3).recharge = 1;
  CHECK_EQ(battleChoose(p, 0).effect, (int)EFF_NONE);
}

TEST(recharge, ia_usa_recarga_solo_cuando_derriba_o_cuando_el_rival_esta_flojo_y_sin_peligro) {
  const BMoveId flame = idxDe("Flamethrower"), blast = idxDe("Blast Burn");
  BattleState s = duelo(17);
  BattleMon& a = battleSlot(s, 0);
  BattleMon& d = battleSlot(s, 3);
  a.moves[0] = flame;
  a.moves[1] = blast;
  d.maxHp = 500;

  // 1) Rival entero y sano: ni Flamethrower ni Blast Burn lo derriban -> usa Flamethrower.
  d.hp = 500;
  CHECK_EQ(battleChoose(s, 0).move, flame);

  // 2) Flamethrower ya lo derriba -> usa Flamethrower (no regala el turno siguiente).
  d.hp = 40;
  CHECK_EQ(battleChoose(s, 0).move, flame);

  // 3) Flamethrower no llega pero Blast Burn si derriba -> usa Blast Burn.
  BattleMon af = a; af.move = flame;
  BattleMon ab = a; ab.move = blast;
  const int dmgFlame = battleEstimateDamage(s, af, 3);
  const int dmgBlast = battleEstimateDamage(s, ab, 3);
  CHECK(dmgBlast > dmgFlame + 10);
  d.hp = (uint16_t)(dmgFlame + 5);
  CHECK_EQ(battleChoose(s, 0).move, blast);

  // 4) No derriba, pero el equipo rival esta <= 35 % de vida total y no puede derribar a actor -> usa Blast Burn.
  d.maxHp = 2000;
  d.hp = 600;  // 30 % <= 35 %, y mayor que dmgBlast
  CHECK(d.hp > dmgBlast);
  d.st[0] = d.st[2] = 20;
  a.hp = a.maxHp = 400;
  CHECK(battleRechargeAffordable(s, 0));
  CHECK_EQ(battleChoose(s, 0).move, blast);

  // 5) Rival flojo en % de vida, pero aun lo bastante fuerte para derribar a actor -> NO usa Blast Burn.
  d.st[0] = 1600;
  CHECK(!battleRechargeAffordable(s, 0));
  CHECK_EQ(battleChoose(s, 0).move, flame);
}

TEST(recharge, evento_al_final_del_enum_replay_sin_distorsionar_acciones_y_textos_en_pt) {
  CHECK_EQ((int)BE_RECHARGE, (int)BE_ITEM + 1);
  CHECK_EQ(sizeof(BattleEvent), 4u);
  CHECK(sizeof(BattleLog) <= 2048);

  const BMoveId hyper = idxDe("Hyper Beam");
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {1, 0x30, BE_ATTACK + 4, 120},
    {1, 0x30, BE_MOVE, hyper},
    {2, 0xf0, BE_RECHARGE, hyper},  // cabeza de su propia accion en T2
    {2, 0x03, BE_ATTACK + 4, 200},
    {3, 0xff, BE_END, 0},
  }, 6, false};
  const bool present[6] = {true, false, false, true, false, false};
  Replay r;
  replayInit(r, log, present);
  CHECK_EQ((int)r.actions, 5);  // start, ataque+move, recarga, ataque, end
  const uint16_t heads[5] = {0, 1, 3, 4, 5};
  uint16_t head = 0;
  for (int i = 0; i < 5; ++i) {
    CHECK(replayNext(r, head));
    CHECK_EQ(head, heads[i]);
  }
  CHECK_EQ((int)r.view.hp[0], 200);
  CHECK_EQ((int)r.view.hp[3], 120);

  char line[96];
  gLang = LANG_EN;
  formatReplay(line, sizeof(line), S_REPLAY_RECHARGE, "Snorlax");
  CHECK_EQ(std::string(line), std::string("Snorlax must recharge"));
  gLang = LANG_PT;
  formatReplay(line, sizeof(line), S_REPLAY_RECHARGE, "Snorlax");
  CHECK_EQ(std::string(line), std::string("Snorlax precisa recarregar"));
  for (const char* p = T(S_REPLAY_RECHARGE); *p; ++p) CHECK((unsigned char)*p < 128);
  gLang = LANG_DEFAULT;
}

TEST(recharge, luchas_sin_golpe_de_recarga_no_cambian_y_el_log_cabe_con_holgura) {
  int maxSin = 0, maxCon = 0, recargasVistas = 0;
  for (uint32_t seed = 1; seed <= 1000; ++seed) {
    uint32_t rng = seed * 2654435761u;
    Athlete team[2][3];
    uint8_t lv[2][3];
    for (int slot = 0; slot < 6; ++slot) {
      team[slot / 3][slot % 3] = athleteOf(1 + battleRandom(rng) % BATTLE_COUNT);
      team[slot / 3][slot % 3].held = slot % 3 == 0 ? HELD_SASH : HELD_LEFTOVERS;
      team[slot / 3][slot % 3].kit = KIT_BERRY_HEAL | KIT_BERRY_CURE;
      lv[slot / 3][slot % 3] = 50 + battleRandom(rng) % 45;
    }
    BattleState sinA, sinB;
    battleInit(sinA, team, lv, seed, nullptr, BW_RAIN, true);
    for (int slot = 0; slot < 6; ++slot)
      for (int k = 0; k < 4; ++k)
        battleSlot(sinA, slot).moves[k] = (seed * 11 + slot * 17 + k * 29) % 150;  // solo los 150 antiguos
    sinB = sinA;
    BattleLog logA = {}, logB = {};
    logB.n = BATTLE_LOG_MAX;  // comprueba ademas que el log no altera rng ni ganador
    CHECK_EQ(battleRun(sinA, logA), battleRun(sinB, logB));
    CHECK(!logA.overflow);
    CHECK_EQ(sinA.rng, sinB.rng);
    CHECK_EQ(countEv(logA, BE_RECHARGE), 0);
    if (logA.n > maxSin) maxSin = logA.n;

    // Ahora con conjuntos automaticos reales (incluyen golpes 150..157 cuando toca): nunca desborda 511.
    for (int side = 0; side < 2; ++side)
      for (int i = 0; i < 3; ++i) {
        const BMoveId vacio[4] = {};
        athleteApplyMoves(team[side][i], lv[side][i], vacio);
      }
    BattleState con;
    BattleLog logCon = {};
    battleInit(con, team, lv, seed, nullptr, BW_RAIN, true);
    battleRun(con, logCon);
    CHECK(!logCon.overflow);
    recargasVistas += countEv(logCon, BE_RECHARGE);
    if (logCon.n > maxCon) maxCon = logCon.n;
  }
  CHECK(recargasVistas > 0);
  CHECK(maxSin < BATTLE_LOG_MAX && maxCon < BATTLE_LOG_MAX);
  std::printf("  log max (1000 luchas con objetos/bayas/clima): sin recarga %d/%d, con recarga %d/%d (BE_RECHARGE=%d)\n",
              maxSin, BATTLE_LOG_MAX, maxCon, BATTLE_LOG_MAX, recargasVistas);
}
