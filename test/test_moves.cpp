// Golpes curados y aprendizaje por nivel (battle_moves.h, generado por tools/gen_moves.py).
#include "framework.h"
#include "../battle_data.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include <string.h>

static int idxDe(const char *nombre) {
  for (int i = 0; i < BMOVE_COUNT; i++) if (!strcmp(BMOVE_NAME_EN[i], nombre)) return i;
  return -1;
}

// nivel al que la especie aprende el golpe, o -1
static int nivelDe(int dex, const char *nombre) {
  const int m = idxDe(nombre);
  for (int i = BLEARN_START[dex - 1]; i < BLEARN_START[dex]; i++) if (BLEARN[i].move == m) return BLEARN[i].level;
  return -1;
}

TEST(moves, la_lista_tiene_unos_150_golpes_con_datos_validos) {
  CHECK(BMOVE_COUNT >= 140 && BMOVE_COUNT <= 920);  // 162 de antes + 920 do catalogo F10-I
  for (int i = 0; i < BMOVE_COUNT; i++) {
    const BMove &m = BMOVES[i];
    CHECK(m.type < 18);
    CHECK(m.cat <= 2);
    CHECK((m.cat == 2) ? (m.power == 0) : (m.power > 0 || m.eff != EFF_NONE));
    CHECK(m.prio >= -7 && m.prio <= 5);
    CHECK(BMOVE_NAME_EN[i][0] && BMOVE_NAME_PT[i][0]);
  }
}

TEST(moves, charizard_aprende_lanzallamas_por_nivel) {
  CHECK_EQ(nivelDe(6, "Flamethrower"), 30);
  CHECK(nivelDe(25, "Thunderbolt") > 0);
  const BMove &m = BMOVES[idxDe("Flamethrower")];
  CHECK_EQ((int)m.type, 1);  // fuego en el orden del juego
  CHECK_EQ((int)m.cat, 1);
}

TEST(moves, cada_especie_tiene_golpes_ordenados_por_nivel_y_al_menos_uno_de_dano) {
  CHECK_EQ((int)BLEARN_START[0], 0);
  for (int d = 1; d <= BMOVE_SPECIES; d++) {
    CHECK(BLEARN_START[d] > BLEARN_START[d - 1]);
    bool dano = false;
    for (int i = BLEARN_START[d - 1]; i < BLEARN_START[d]; i++) {
      CHECK(BLEARN[i].move < BMOVE_COUNT);
      CHECK(BLEARN[i].level >= 1);
      if (i > BLEARN_START[d - 1]) CHECK(BLEARN[i].level >= BLEARN[i - 1].level);
      if (BMOVES[BLEARN[i].move].cat != 2) dano = true;
    }
    CHECK_MSG(dano, "especie sin golpe de dano: " + std::to_string(d));
  }
}

// --- Fase 7.2: dano por golpe ---

static BattleMon mon(uint8_t t1, uint8_t t2 = BATTLE_TYPE_NONE) {
  BattleMon m = {};
  m.lv = 50;
  m.hp = m.maxHp = 200;
  for (int i = 0; i < 5; i++) m.st[i] = 100;
  m.type1 = t1;
  m.type2 = t2;
  m.support = m.passive = EFF_NONE;
  return m;
}

static int danio(BattleMon a, const BattleMon &d, const char *golpe) {
  a.move = (BMoveId)idxDe(golpe);
  return battleDamage(a, d, false, 100);
}

TEST(moves, el_golpe_estandar_no_cambia_el_dano_de_antes) {
  BattleMon a = mon(TY_FIRE), d = mon(TY_NORMAL);
  CHECK_EQ((int)a.move, (int)BATTLE_MOVE_STD);
  // poder 60, mismo tipo, sin STAB: la cuenta de siempre (se compara con la formula de la tabla)
  BattleMon b = a;
  b.move = 0xFFFE;  // fuera de rango = estandar
  CHECK_EQ(battleDamage(a, d, false, 100), battleDamage(b, d, false, 100));
  CHECK(battleDamage(a, d, false, 100) > 0);
}

TEST(moves, el_tipo_del_golpe_manda_super_pouco_y_sin_efecto) {
  const BattleMon atk = mon(TY_NORMAL);
  const int neutro = danio(atk, mon(TY_NORMAL), "Flamethrower");
  CHECK(danio(atk, mon(TY_GRASS), "Flamethrower") > neutro * 3 / 2);  // fuego contra planta: super
  CHECK(danio(atk, mon(TY_WATER), "Flamethrower") < neutro);          // fuego contra agua: poco
  CHECK_EQ(danio(atk, mon(TY_GHOST), "Tackle"), 0);                   // normal contra fantasma: nada
  CHECK_EQ(danio(atk, mon(TY_GROUND), "Thunderbolt"), 0);             // electrico contra tierra: nada
}

TEST(moves, doble_debilidad_pega_el_doble_que_una) {
  const BattleMon atk = mon(TY_NORMAL);
  const int simple = danio(atk, mon(TY_GRASS), "Flamethrower");
  const int doble = danio(atk, mon(TY_GRASS, TY_BUG), "Flamethrower");  // planta y bicho: x4
  CHECK_RANGE(doble, simple * 2 - 2, simple * 2 + 2);
}

TEST(moves, stab_sube_la_mitad_cuando_el_golpe_es_de_su_tipo) {
  const BattleMon def = mon(TY_NORMAL);
  const int sin = danio(mon(TY_WATER), def, "Flamethrower");
  const int con = danio(mon(TY_FIRE), def, "Flamethrower");
  CHECK_RANGE(con, sin * 3 / 2 - 1, sin * 3 / 2 + 1);
  CHECK_EQ(danio(mon(TY_WATER, TY_FIRE), def, "Flamethrower"), con);  // el segundo tipo tambien cuenta
}

TEST(moves, la_categoria_elige_el_ataque_y_la_defensa) {
  BattleMon a = mon(TY_NORMAL), d = mon(TY_NORMAL);
  a.st[0] = 200;  // Atq alto, AtqEsp bajo
  d.st[1] = 50;   // Def baja, DefEsp alta
  d.st[3] = 200;
  const int fisico = danio(a, d, "Tackle");        // fisico: 200 contra 50
  const int esp2 = danio(a, d, "Psychic");          // especial: 100 contra 200
  CHECK(fisico > esp2 * 3);
}

TEST(moves, la_precision_falla_por_su_cuenta_y_100_no_falla_nunca) {
  BattleMon a = mon(TY_NORMAL), d = mon(TY_NORMAL);
  a.move = (uint8_t)idxDe("Hydro Pump");  // 80 de precision
  BattleMon b = a;
  b.move = (uint8_t)idxDe("Tackle");       // 100: no falla por precision
  int fallos = 0, fallosB = 0;
  for (uint32_t seed = 1; seed <= 400; seed++) {
    BattleState s = {};
    s.side[0].mon[0] = a;
    s.side[1].mon[0] = d;
    s.rng = seed;
    BattleLog log = {};
    battleAttack(s, log, 0);
    for (unsigned i = 0; i < log.n; i++) if (log.ev[i].type == BE_MISS) fallos++;
    BattleState t = {};
    t.side[0].mon[0] = b;
    t.side[1].mon[0] = d;
    t.rng = seed;
    BattleLog log2 = {};
    battleAttack(t, log2, 0);
    for (unsigned i = 0; i < log2.n; i++) if (log2.ev[i].type == BE_MISS) fallosB++;
  }
  CHECK_RANGE(fallos, 40, 120);  // ~20 %
  CHECK_EQ(fallosB, 0);
}

// --- Fase 7.3: los suportes son golpes de estado ---

static BattleState conSoporte(uint8_t supportSel, uint8_t statusSel) {
  Athlete team[2][3] = {};
  uint8_t lv[2][3] = {{50, 50, 50}, {50, 50, 50}};
  team[0][0].dex = 6;
  team[0][0].supportSel = supportSel;
  team[0][0].statusSel = statusSel;
  team[1][0].dex = 9;
  BattleState s;
  battleInit(s, team, lv, 7);
  return s;
}

static int soporteDe(BattleState s) { return battleSlot(s, 0).support; }

TEST(moves, cada_efecto_de_suporte_tiene_su_golpe_de_estado) {
  // todos los suportes que se pueden elegir salvo congelar (no hay golpe de estado que congele)
  for (int eff = 0; eff <= 28; eff++) {
    if (!battleIsSupportId(eff) || eff == EFF_FREEZE) continue;
    const int mv = battleStatusMoveOfEffect(eff);
    CHECK_MSG(mv >= 0, "sin golpe para el efecto " + std::to_string(eff));
    if (mv >= 0 && eff != EFF_FAKE_OUT) CHECK_EQ((int)BMOVES[mv].cat, 2);  // Fake Out es de dano con efecto
  }
}

TEST(moves, un_save_viejo_con_suporte_elegido_da_el_mismo_efecto_que_su_golpe) {
  for (int eff = 0; eff <= 28; eff++) {
    if (!battleIsSupportId(eff)) continue;
    BattleState viejo = conSoporte((uint8_t)(eff + 1), 0);  // supportSel como lo guardaba la Fase 6
    CHECK_EQ(soporteDe(viejo), eff);            // el efecto elegido se conserva (congelar incluido)
    const int mv = battleStatusMoveOfEffect(eff);
    if (mv >= 0) {
      BattleState nuevo = conSoporte(0, (uint8_t)(mv + 1));  // y con el golpe directo: igual
      CHECK_EQ(soporteDe(nuevo), eff);
      CHECK(!memcmp(&viejo, &nuevo, sizeof(BattleState)));
    }
  }
}

TEST(moves, un_golpe_de_dano_en_statusSel_se_ignora_y_gana_el_de_estado_sobre_supportSel) {
  const int pot = idxDe("Flamethrower");
  CHECK_EQ(soporteDe(conSoporte(0, (uint8_t)(pot + 1))), soporteDe(conSoporte(0, 0)));
  const int prot = battleStatusMoveOfEffect(EFF_PROTECT);
  CHECK_EQ(soporteDe(conSoporte(EFF_SUN + 1, (uint8_t)(prot + 1))), (int)EFF_PROTECT);
}
