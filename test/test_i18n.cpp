// Consistencia de las traducciones (i18n.cpp).
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../i18n.h"
#include "../pet.h"  // MED_COUNT
#include <ctype.h>
#include <string.h>
#include <vector>

static const char *LANG_NAME[LANG_COUNT] = { "EN", "PT" };

// extrae la firma de los especificadores de printf de una cadena: "%lud" -> "lu"
static std::vector<std::string> specs(const char *s) {
  std::vector<std::string> out;
  const char *p = s;
  while (*p) {
    if (*p != '%') { p++; continue; }
    p++;
    if (*p == '%') { p++; continue; }   // %% es un literal
    std::string sig;
    while (*p && strchr("-+ #0", *p)) p++;             // banderas
    while (*p && isdigit((unsigned char)*p)) p++;      // ancho
    if (*p == '.') { p++; while (*p && isdigit((unsigned char)*p)) p++; }
    while (*p && strchr("lhzjt", *p)) { sig += *p; p++; }  // modificador
    if (!*p) { out.push_back(sig + "<incompleto>"); break; }
    sig += *p++;
    out.push_back(sig);
  }
  return out;
}

static std::string joinSpecs(const std::vector<std::string> &v) {
  std::string s;
  for (size_t i = 0; i < v.size(); i++) { if (i) s += ","; s += "%" + v[i]; }
  return s.empty() ? "(sin formato)" : s;
}

// firma esperada de cada cadena con formato, sacada de las llamadas del sketch
struct ExpectedFmt { StrId id; const char *sig; };
static const ExpectedFmt EXPECTED[] = {
  { S_BAG_FOR_FMT,     "%s" },
  { S_BAG_STORE_FMT,   "%s" },
  { S_BAG_STORED_FMT,  "%s" },
  { S_EVOS_IS_FMT,     "%s" },
  { S_FARM_OVER_FMT,   "%u" },
  { S_RELEASED_FMT,    "%s" },
  { S_COL_TAG_FMT,     "%s" },
  { S_COL_LV_FMT,      "%d" },
  { S_RT_BAND_FMT,     "%d,%d" },
  { S_RT_LOCK_FMT,     "%d" },
  { S_RT_NODE_FMT,     "%u,%u" },
  { S_EN_LACK_M_FMT,   "%u,%u" },
  { S_EN_LACK_HM_FMT,  "%u,%u,%u" },
  { S_EN_NEXT_FMT,     "%u,%s" },
  { S_EN_BAL_FMT,      "%u,%u" },
  { S_EN_COST_FMT,     "%u" },
  { S_EN_ROUTE_COST_FMT, "%u" },
  { S_SPEND_EN_PTS_FMT,  "%u,%u" },
  { S_SPEND_EN_COOK_FMT, "%u,%u" },
  { S_MP_SUB_FMT,        "%s,%u,%d" },
  { S_MP_PWR_FMT,        "%u" },
  { S_MP_ACC_FMT,        "%u" },
  { S_MP_PRIO_FMT,       "%d" },
  { S_MP_LV_FMT,         "%u" },
  { S_MP_LOCKED_FMT,     "%u" },
  { S_POKEDEX_FMT,     "%u" },
  { S_NAME_FMT,        "%s,%s,%u" },
  { S_RELEASE_FMT,     "%s" },
  { S_STREAK_DAYS_FMT, "%u" },
  { S_STREAK_FMT,      "%u,%u" },
  { S_INFO_FMT,        "%lu" },
  { S_MEDALS_FMT,      "%d,%d" },
  { S_LVL_FMT,         "%u" },
  { S_NEXT_LVL_FMT,    "%u,%u" },
  { S_NEXT_LVL_H_FMT,  "%u,%u,%u" },
  { S_EVO_IN_FMT,      "%u,%u" },
  { S_MISTAKES_FMT,    "%u" },
  { S_FAREWELL_BTN,    "%s" },
  { S_RUNAWAY_BTN,     "%s" },
  { S_FARM_FMT,        "%u" },
  { S_SHOP_FMT,        "%ld" },
  { S_REGION_DONE_FMT, "%s" },
  { S_REGION_REWARD_FMT, "%d" },
  { S_STEPS_FMT,       "%lu" },
  { S_ALBUM_FMT,       "%d" },
  { S_VISIT_FMT,       "%s" },
  { S_HOL_BIRTHDAY,    "%s" },  // OWNER_NAME (config.h)
  { S_SAY_LOVE,        "%s" },  // OWNER_NAME (config.h)
  { S_HARVEST_PTS_FMT, "%u" },
  { S_FX_STA_FMT,      "%u" },
  { S_FX_VIT_FMT,      "%u" },
  { S_FX_RES_FMT,      "%u" },
  { S_DATE_FMT,        "%u,%u" },
  { S_MEGA_NAME_FMT,   "%s,%s" },  // nombre, " X" / " Y" / ""
  { S_SECS_FMT,        "%u,%u" },  // segundos y decimas
  { S_METERS_FMT,      "%u,%u" },   // metros y centimetros (%02u)
  { S_VS_FMT,          "%s,%s" },  // los dos rivales
  { S_BONUS_UP_FMT,    "%u" },
  { S_BONUS_DOWN_FMT,  "%u" },  { S_KG_FMT,          "%u" },
  { S_PTS_FMT,         "%u,%u" },
  { S_MINSEC_FMT,      "%u,%u" },
  { S_GYMS_TITLE_FMT,  "%s" },
  { S_BADGES_FMT,      "%u" },
  { S_ROUND_FMT,       "%s,%u" },
  { S_BATTLE_WON_FMT,  "%u" },
  { S_BATTLE_LOST_FMT, "%u" },
  { S_BATTLE_POINTS_FMT, "%u" },
  { S_GOT_BADGE_FMT,   "%s" },
  { S_BADGES_TOTAL_FMT, "%u" },
  { S_HOURS_FMT,       "%u" },
  { S_BUY_FOR_FMT,     "%u" },
  { S_BOOK_FMT,        "%ld" },
  { S_BOOK_IN_FMT,     "%u,%u" },
  { S_BOOK_EXTRA_FMT,  "%u,%u" },
  { S_REWARD_FMT,      "%u,%u" },
  { S_HOCKEY_FMT,      "%u,%u" },
  { S_HOCKEY_MAX_FMT,  "%u" },
  { S_SHINY_NOW_FMT,   "%s" },
  { S_BOOK_OUT_FMT,    "%u,%u" },
  { S_BOOK_LAST_FMT,   "%u,%u" },
  { S_WEEK_SUM_FMT,    "%u,%u" },
  { S_DOJO_UP_FMT,     "%s" },
  { S_QUIZ_Q_FMT,      "%u" },
  { S_QUIZ_WAS_FMT,    "%s" },
  { S_QUIZ_SCORE_FMT,  "%u" },
  { S_QUIZ_GAIN_FMT,   "%u" },
  { S_COOK_DONE_FMT,   "%s" },
  { S_SAFARI_CHANCE_FMT, "%u" },
  { S_SAFARI_WON_FMT,  "%s" },
  { S_SPEND_Q_FMT,     "%u" },
  { S_MINS_FMT,        "%u" },
  { S_FARM_SUB_FMT,    "%u" },
  { S_OWN_FMT,         "%u" },
  { S_GOOD_AT_FMT,     "%s,%s" },
  { S_BASE_FMT,        "%u,%u,%u,%u" },
  { S_TRAIN_FMT,       "%u,%u,%u" },
  { S_FUN_TITLE_FMT,   "%ld" },
  { S_FUN_WHO_FMT,     "%u" },
  { S_PTS_COST_FMT,    "%u" },
  { S_MIN_LEFT_FMT,    "%u" },
  { S_HOURS_LEFT_FMT,  "%u" },
  { S_RIPE_FMT,        "%u" },
  { S_ALSO_GOT_FMT,    "%s" },
  { S_LEADER_PRIZE_FMT, "%s" },
  { S_LEADER_PRIZE_GOT_FMT, "%s" },
  { S_LEADER_PRIZE_WON_FMT, "%s" },
  { S_LEADER_PRIZES_WON_FMT, "%u" },
  { S_BREED_PICKED_FMT, "%u" },
  { S_BREED_LEFT_FMT, "%u,%u" },
  { S_BREED_STOCK_FMT, "%u" },
  { S_BREED_RARE_FMT, "%u" },
  { S_BREED_MOVE_FMT, "%s" },
  { S_BREED_PAS_FMT, "%s" },
  { S_MOVE_LEARNED_FMT, "%s,%s" },
  { S_IDLE_FIGHTS_FMT, "%u,%u" },
  { S_IDLE_POINTS_FMT, "%u" },
  { S_IDLE_TRAIN_FMT,  "%u,%u,%u" },
  { S_IDLE_ROUTE_FMT,  "%s,%u" },
  { S_IDLE_TRAIL_FMT,  "%u,%u,%u" },
  { S_EVO_AT_LV_FMT,    "%u" },
  { S_XP_EACH_FMT,      "%u" },
  { S_LEVEL_UP_FMT,     "%u,%u" },
  { S_FARM_EVOLVED_FMT, "%s,%s" },
  { S_TEAM_JOINED_FMT, "%s" },
  { S_IDLE_ROUTE_ON_FMT, "%u" },
  { S_IDLE_ROUTE_ELSE_FMT, "%s" },
  { S_ROUTE_ROW_FMT, "%s,%u" },
  { S_CUP_TITLE_FMT, "%s" },
  { S_CUP_FIGHT_FMT, "%u" },
  { S_SK_GENES_FMT, "%u,%u,%u" },
};
static const int NUM_EXPECTED = (int)(sizeof(EXPECTED) / sizeof(EXPECTED[0]));

static const char *expectedSig(int id) {
  for (int i = 0; i < NUM_EXPECTED; i++)
    if ((int)EXPECTED[i].id == id) return EXPECTED[i].sig;
  return "(sin formato)";
}

// LANG_NAME con menos entradas que LANG_COUNT deja nulos (ya paso, CHANGELOG)
TEST(i18n, cada_idioma_tiene_su_nombre_en_los_tests) {
  for (int lang = 0; lang < LANG_COUNT; lang++) CHECK_MSG(LANG_NAME[lang] != NULL, std::to_string(lang));
  CHECK_EQ((int)LANG_COUNT, 2);
}

// el idioma se guarda como numero en la NVS ("lang3"): 0 ingles, 1 portugues
TEST(i18n, ingles_y_portugues_son_0_y_1) {
  CHECK_EQ((int)LANG_EN, 0);
  CHECK_EQ((int)LANG_PT, 1);
}

TEST(i18n, ningun_idioma_tiene_huecos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      char where[64];
      snprintf(where, sizeof(where), "[%s][id %d]", LANG_NAME[lang], id);
      CHECK_MSG(s != NULL, where);
      if (s) CHECK_MSG(s[0] != 0, std::string("cadena vacia ") + where);
    }
  }
  gLang = LANG_DEFAULT;
}

// La fuente del firmware (glcdfont.h de Arduino_GFX) es una tabla CP437 de 256
// glifos, asi que SI admite acentos, pero cada uno tiene que ocupar UN byte: la
// UI centra con strlen(t)*6, y un caracter UTF-8 de dos bytes descuadraria la
// etiqueta. Este test no prohibe los bytes altos, prohibe el UTF-8.
TEST(i18n, los_acentos_van_en_un_solo_byte_no_en_utf8) {
  // secuencias de arranque de UTF-8 multibyte: 0xC2-0xDF, 0xE0-0xEF, 0xF0-0xF4
  auto arranqueUtf8 = [](unsigned char c) {
    return (c >= 0xC2 && c <= 0xDF) || (c >= 0xE0 && c <= 0xEF) || (c >= 0xF0 && c <= 0xF4);
  };
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      if (!s) continue;
      for (const char *c = s; *c; c++) {
        unsigned char u = (unsigned char)*c;
        if (u < 128) continue;                 // ASCII: siempre vale
        if (!arranqueUtf8(u)) continue;        // byte alto suelto: es CP437, vale
        // un arranque UTF-8 solo es sospechoso si le sigue un byte de
        // continuacion (0x80-0xBF): entonces son dos glifos donde deberia ir uno
        unsigned char sig = (unsigned char)*(c + 1);
        char msg[200];
        snprintf(msg, sizeof(msg),
                 "parece UTF-8 (0x%02X 0x%02X) en [%s][id %d]: los acentos van en octal, "
                 "un byte por caracter, o se descuadra el centrado", u, sig, LANG_NAME[lang], id);
        CHECK_MSG(!(sig >= 0x80 && sig <= 0xBF), msg);
      }
    }
  }
  gLang = LANG_DEFAULT;
}

// un %u de mas o de menos en una traduccion es una lectura de basura de la pila
TEST(i18n, los_formatos_coinciden_en_todos_los_idiomas) {
  for (int id = 0; id < STR_COUNT; id++) {
    gLang = LANG_EN;
    std::vector<std::string> ref = specs(T((StrId)id));
    for (int lang = 0; lang < LANG_COUNT; lang++) {
      gLang = (Lang)lang;
      std::vector<std::string> got = specs(T((StrId)id));
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s en vez de %s (EN)", LANG_NAME[lang], id,
               T((StrId)id), joinSpecs(got).c_str(), joinSpecs(ref).c_str());
      CHECK_MSG(got == ref, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

// ...y ademas tienen que cuadrar con lo que pasa el sketch en cada llamada
TEST(i18n, los_formatos_cuadran_con_las_llamadas_del_sketch) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      std::string got = joinSpecs(specs(T((StrId)id)));
      const char *want = expectedSig(id);
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s, se esperaba %s", LANG_NAME[lang], id,
               T((StrId)id), got.c_str(), want);
      CHECK_MSG(got == want, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, las_medallas_estan_en_todos_los_idiomas) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int m = 0; m < MED_COUNT; m++) {
      const char *n = medalName(m), *l = medalLabel(m), *d = medalDesc(m);
      char where[64];
      snprintf(where, sizeof(where), "[%s][medalla %d]", LANG_NAME[lang], m);
      CHECK_MSG(n && n[0], std::string("medalName vacio ") + where);
      CHECK_MSG(l && l[0], std::string("medalLabel vacio ") + where);
      CHECK_MSG(d && d[0], std::string("medalDesc vacio ") + where);
      // la etiqueta corta va en una casilla de la cuadricula de medallas
      if (l) CHECK_MSG(strlen(l) <= 6, std::string("etiqueta demasiado larga ") + where + ": " + l);
      if (n) CHECK_MSG(strlen(n) <= 12, std::string("nombre demasiado largo ") + where + ": " + n);
      if (d) CHECK_MSG(strlen(d) <= 16, std::string("descripcion demasiado larga ") + where + ": " + d);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, las_medallas_no_llevan_acentos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int m = 0; m < MED_COUNT; m++) {
      const char *tab[3] = { medalName(m), medalLabel(m), medalDesc(m) };
      for (int t = 0; t < 3; t++)
        for (const char *c = tab[t]; c && *c; c++)
          CHECK_MSG((unsigned char)*c < 128, std::string("no ASCII: ") + tab[t]);
    }
  }
  gLang = LANG_DEFAULT;
}

// la caja de antes de cada prueba (sports.ino, 400 px) cabe 32 letras de 12 px
TEST(i18n, los_textos_de_las_pruebas_caben_en_su_caja) {
  const StrId ids[] = { S_HOW_SPRINT, S_HOW_HURDLES, S_HOW_SWIM, S_HOW_LONGJUMP, S_HOW_HIGHJUMP,
                        S_HOW_LIFT, S_HOW_CLIMB, S_HOW_DIVE, S_HOW_SKATE, S_HOW_TORCH, S_HOW_TRAIL,
                        S_BONUS_SPRINT, S_BONUS_HURDLES, S_BONUS_SWIM, S_BONUS_LONGJUMP, S_BONUS_HIGHJUMP,
                        S_BONUS_LIFT, S_BONUS_CLIMB, S_BONUS_DIVE, S_BONUS_SKATE, S_BONUS_TORCH, S_BONUS_TRAIL };
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (StrId id : ids)
      CHECK_MSG(strlen(T(id)) <= 32, std::string("no cabe en la caja [") + LANG_NAME[lang] + "]: " + T(id));
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, el_idioma_se_guarda_y_se_recupera) {
  mockNvsReset();
  setLang(LANG_EN);
  CHECK_EQ((int)gLang, (int)LANG_EN);
  gLang = LANG_PT;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_EN);
  setLang(LANG_PT);  // el ultimo de la tabla
  gLang = LANG_EN;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_PT);
  gLang = LANG_DEFAULT;
}

// el idioma que no es el de por defecto: los tests de "vuelve al defecto" parten de el
static const Lang OTRO_IDIOMA = LANG_DEFAULT == LANG_EN ? LANG_PT : LANG_EN;

// "lang2" guardaba la tabla de 9 idiomas (EN 0, ZH 1, ES 2, FR 3, DE 4, IT 5, PT 6, JA 7, KO 8): el portugues se
// conserva y los demas pasan al ingles; la migracion deja escrita "lang3"
TEST(i18n, la_clave_lang2_de_9_idiomas_se_migra) {
  for (int viejo = 0; viejo < 9; ++viejo) {
    mockNvsReset();
    Preferences p;
    p.begin("tamapoke", false);
    p.putUChar("lang2", (uint8_t)viejo);
    p.end();
    gLang = OTRO_IDIOMA;
    loadLang();
    CHECK_EQ((int)gLang, viejo == 6 ? (int)LANG_PT : (int)LANG_EN);
    Preferences q;
    q.begin("tamapoke", true);
    CHECK(q.isKey("lang3"));
    CHECK_EQ((int)q.getUChar("lang3", 99), (int)gLang);
    q.end();
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, sin_ajuste_guardado_arranca_en_el_idioma_por_defecto) {
  mockNvsReset();
  gLang = OTRO_IDIOMA;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  CHECK_EQ((int)LANG_DEFAULT, (int)LANG_EN);  // el instalador web arranca en ingles
  gLang = LANG_DEFAULT;
}

// la clave vieja "lang" (anterior a "lang2"):
// no se lee, asi que una placa que venia de esa version arranca en el defecto
TEST(i18n, la_clave_vieja_de_9_idiomas_se_ignora) {
  mockNvsReset();
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang", 1);  // la clave de antes de "lang2": no se lee
  p.end();
  gLang = OTRO_IDIOMA;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, un_idioma_invalido_en_la_nvs_no_rompe_nada) {
  mockNvsReset();
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang3", 200);  // valor corrupto
  p.end();
  gLang = OTRO_IDIOMA;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, setLang_rechaza_valores_fuera_de_rango) {
  mockNvsReset();
  setLang(LANG_EN);
  setLang((Lang)LANG_COUNT);
  CHECK_EQ((int)gLang, (int)LANG_EN);
  setLang((Lang)250);
  CHECK_EQ((int)gLang, (int)LANG_EN);
  gLang = LANG_DEFAULT;
}
