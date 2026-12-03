// Herramientas de Stack-chan (stackchan.cpp): hacen la accion y contestan.
#include "framework.h"
#include "shim/Arduino.h"
#include "../stackchan.h"
#include "shim/Preferences.h"
#include <string.h>
#include <string>

static void nacer(Pet &p, int16_t dex) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  p.eggTap(); p.eggTap(); p.eggTap();
}

static std::string usar(Pet &p, uint8_t tool, void (*bath)() = nullptr, uint8_t a = 0, uint8_t b = 0,
                        const char *granja = nullptr) {
  char out[800];
  StackchanCtx ctx;
  ctx.name = "CHARMANDER";
  ctx.bath = bath;
  ctx.farmList = granja;
  stackchanTool(p, tool, a, b, ctx, out, sizeof(out));
  return out;
}
static bool tiene(const std::string &s, const char *x) { return s.find(x) != std::string::npos; }

static bool empieza(const std::string &s, const char *pre) { return s.rfind(pre, 0) == 0; }

TEST(stackchan, dar_de_comer_y_contar_el_estado) {
  Pet p;
  nacer(p, 4);
  p.fullness = 50;
  std::string r = usar(p, MCP_FEED);
  CHECK_EQ(p.fullness, (uint8_t)75);
  CHECK_MSG(empieza(r, "Gave it a berry."), r);
  CHECK_MSG(r.find("CHARMANDER Lv.1") != std::string::npos, r);
  CHECK_MSG(r.find("fullness 75") != std::string::npos, r);
}

TEST(stackchan, dormido_no_come_y_se_le_puede_despertar) {
  Pet p;
  nacer(p, 4);
  p.fullness = 50;
  CHECK(empieza(usar(p, MCP_SLEEP), "Lights off"));
  CHECK(p.sleeping);
  CHECK(empieza(usar(p, MCP_FEED), "It is asleep"));
  CHECK_EQ(p.fullness, (uint8_t)50);
  CHECK(empieza(usar(p, MCP_WAKE), "Lights on"));
  CHECK(!p.sleeping);
}

TEST(stackchan, sin_chuches_ni_medicina_lo_dice) {
  Pet p;
  nacer(p, 4);
  CHECK(empieza(usar(p, MCP_CANDY), "No candy in the bag"));
  p.bag[ITEM_CANDY] = 1;
  usar(p, MCP_CANDY);
  CHECK_EQ(p.bag[ITEM_CANDY], (uint16_t)0);
  CHECK(empieza(usar(p, MCP_MEDICINE), "It is not sick"));
  p.sick = true;
  CHECK(empieza(usar(p, MCP_MEDICINE), "No medicine in the bag"));
  p.bag[ITEM_MEDICINE] = 1;
  usar(p, MCP_MEDICINE);
  CHECK(!p.sick);
}

static int banos = 0;
static void banar() { banos++; }

TEST(stackchan, el_bano_usa_la_animacion_del_sketch) {
  Pet p;
  nacer(p, 4);
  banos = 0;
  usar(p, MCP_BATH, banar);
  CHECK_EQ(banos, 1);
}

TEST(stackchan, huevo_y_sin_compañero) {
  mockNvsReset();
  mockSetMillis(0);
  Pet p;
  p.begin();
  p.chooseStarter(7);
  CHECK(empieza(usar(p, MCP_FEED), "It is still an egg"));
  usar(p, MCP_PET);
  usar(p, MCP_PET);
  CHECK(empieza(usar(p, MCP_PET), "Stroked the egg; it hatched"));
  CHECK(!p.isEgg());

  p.vacant = true;
  p.speciesId = -1;
  CHECK(empieza(usar(p, MCP_STATUS), "No partner right now"));
}

TEST(stackchan, comprar_solo_lo_barato_y_con_puntos) {
  Pet p;
  nacer(p, 4);
  p.points = 7;
  JsonDocument d;
  deserializeJson(d, R"({"item":"candy","count":5})");
  uint8_t a, b;
  stackchanArgs(MCP_BUY, d.as<JsonVariantConst>(), a, b);
  CHECK_EQ(a, (uint8_t)ITEM_CANDY);
  CHECK_EQ(b, (uint8_t)5);
  std::string r = usar(p, MCP_BUY, nullptr, a, b);
  CHECK_EQ(p.bag[ITEM_CANDY], (uint16_t)3);  // 7 puntos dan para 3
  CHECK_EQ(p.points, (int32_t)1);
  CHECK_MSG(empieza(r, "Bought 3 x candy"), r);
  CHECK_MSG(tiene(r, "that is all the points"), r);

  deserializeJson(d, R"({"item":"legend_egg"})");
  stackchanArgs(MCP_BUY, d.as<JsonVariantConst>(), a, b);
  CHECK(empieza(usar(p, MCP_BUY, nullptr, a, b), "By voice you can only buy"));
  CHECK(empieza(usar(p, MCP_BUY, nullptr, ITEM_POTION_STR, 1), "Not enough points"));
}

TEST(stackchan, pokedex_y_granja) {
  Pet p;
  nacer(p, 4);
  std::string r = usar(p, MCP_POKEDEX);
  CHECK_MSG(empieza(r, "Pokedex: 1/1025 registered"), r);
  CHECK_MSG(tiene(r, "Kanto 1/151"), r);
  CHECK(empieza(usar(p, MCP_FARM), "No SD card"));
  CHECK(empieza(usar(p, MCP_FARM, nullptr, 0, 0, ""), "There are no Pokemon on the farm"));
  CHECK(empieza(usar(p, MCP_FARM, nullptr, 0, 0, "Pikachu Lv.3"), "On the farm: Pikachu"));
}

TEST(stackchan, la_lista_de_herramientas) {
  JsonDocument d;
  JsonArray t = d["tools"].to<JsonArray>();
  stackchanToolList(t);
  CHECK_EQ((int)t.size(), 4);  // pocas: xiaozhi corta la lista si el agente tiene demasiadas
  CHECK(d["tools"][3]["name"] == "tamapoke_buy");
  CHECK(d["tools"][3]["inputSchema"]["properties"]["item"]["enum"].size() == 4);
  CHECK(d["tools"][1]["inputSchema"]["properties"]["action"]["enum"].size() == 8);
  CHECK(d["tools"][2]["inputSchema"]["required"][0] == "kind");

  JsonDocument a;
  JsonVariantConst nada = a.as<JsonVariantConst>();
  CHECK_EQ(stackchanFind("tamapoke_status", nada), (int)MCP_STATUS);
  CHECK_EQ(stackchanFind("tamapoke_buy", nada), (int)MCP_BUY);
  CHECK_EQ(stackchanFind("nada", nada), -1);
  CHECK_EQ(stackchanFind(nullptr, nada), -1);
  a["action"] = "feed";
  CHECK_EQ(stackchanFind("tamapoke_care", a.as<JsonVariantConst>()), (int)MCP_FEED);
  a["action"] = "medicine";
  CHECK_EQ(stackchanFind("tamapoke_care", a.as<JsonVariantConst>()), (int)MCP_MEDICINE);
  a["action"] = "bailar";
  CHECK_EQ(stackchanFind("tamapoke_care", a.as<JsonVariantConst>()), -1);
  CHECK_EQ(stackchanFind("tamapoke_care", nada), -1);
  JsonDocument k;
  k["kind"] = "farm";
  CHECK_EQ(stackchanFind("tamapoke_info", k.as<JsonVariantConst>()), (int)MCP_FARM);
  k["kind"] = "chess";  // ya no existe
  CHECK_EQ(stackchanFind("tamapoke_info", k.as<JsonVariantConst>()), -1);
  // los nombres de antes siguen funcionando
  CHECK_EQ(stackchanFind("tamapoke_feed", nada), (int)MCP_FEED);
  CHECK_EQ(stackchanFind("tamapoke_pokedex", nada), (int)MCP_POKEDEX);
}

// la mochila con objetos de todo tipo (frutas, pesca, mina, megapiedra...): cada uno con su nombre.
// Faltaban los de despues de la piedra megaevolucion y el "%s" recibia un puntero nulo: en la placa
// eso era un LoadProhibited en cuanto Stack-chan preguntaba como estaba el bicho
// el texto entero es UTF-8 valido (ningun caracter cortado a medias)
static bool utf8Valido(const std::string &s) {
  for (size_t i = 0; i < s.size();) {
    uint8_t c = (uint8_t)s[i];
    size_t n = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 0;
    if (!n || i + n > s.size()) return false;
    for (size_t k = 1; k < n; k++)
      if (((uint8_t)s[i + k] & 0xC0) != 0x80) return false;
    i += n;
  }
  return true;
}

TEST(stackchan, con_la_mochila_llena_el_estado_sale_entero) {
  Pet p;
  nacer(p, 4);
  for (int i = 0; i < ITEM_COUNT; i++) p.bag[i] = 99;
  p.points = 12345;
  std::string r = usar(p, MCP_FEED);
  CHECK_MSG(tiene(r, "steps today"), r);  // el final: antes se cortaba a los 400 bytes
  CHECK_MSG(utf8Valido(r), r);
}

TEST(stackchan, cortado_por_falta_de_sitio_sigue_siendo_utf8) {
  Pet p;
  nacer(p, 4);
  StackchanCtx ctx;
  ctx.name = "CHARMANDER";
  for (size_t cap = 8; cap < 120; cap++) {
    char out[128];
    stackchanTool(p, MCP_STATUS, 0, 0, ctx, out, cap);
    CHECK_MSG(utf8Valido(out), std::to_string(cap) + ": " + out);
  }
}

TEST(stackchan, la_mochila_nombra_todos_los_objetos) {
  Pet p;
  nacer(p, 4);
  for (int i = 0; i < ITEM_COUNT; i++) p.bag[i] = 1;
  std::string r = usar(p, MCP_STATUS);
  CHECK_MSG(!tiene(r, "(null)"), r);
  CHECK_MSG(tiene(r, "mega stone"), r);
  CHECK_MSG(tiene(r, "gold berry"), r);
  CHECK_MSG(tiene(r, "fossil egg"), r);
}
