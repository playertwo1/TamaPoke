#include "stackchan.h"
#include "audio.h"
#include "config.h"  // OWNER_NAME
#include "regions.h"  // rangos de cada region (los paisajes no se usan: el compilador los quita)
#include <stdio.h>
#include <string.h>
#include <time.h>

// nombres de antes (una herramienta por accion): se siguen aceptando en tools/call
static const char *const NAME[MCP_TOOL_COUNT] = {
  "tamapoke_status", "tamapoke_feed", "tamapoke_play", "tamapoke_bath", "tamapoke_pet",
  "tamapoke_sleep", "tamapoke_wake", "tamapoke_candy", "tamapoke_medicine",
  "tamapoke_pokedex", "tamapoke_buy", "tamapoke_farm",
};

// Lo que se anuncia en tools/list: 4 herramientas. care e info eligen la accion con un argumento.
enum { T_STATUS, T_CARE, T_INFO, T_BUY, T_COUNT };
static const char *const TOOL_NAME[T_COUNT] = { "tamapoke_status", "tamapoke_care", "tamapoke_info",
                                                "tamapoke_buy" };
static const char *const TOOL_DESC[T_COUNT] = {
  "Check how " OWNER_NAME "'s virtual pet TamaPoke (a Pokemon; the owner often calls it by its name, e.g. "
  "Charmander) is doing right now: name, level, fullness, mood, energy, cleanliness (0-100), whether it is "
  "asleep or sick, poop, points, bag, steps walked today. Use it when the owner asks about the pet, the "
  "Pokemon or its name.",
  "Take care of the pet; it tells you its state afterwards. action: feed gives a berry (free, fullness +25), "
  "play plays with it (mood +25, energy -10), bath cleans the poop, pet strokes it (mood +5; an egg hatches "
  "after three pets), sleep turns the light off, wake turns it on, candy feeds a candy from the bag "
  "(mood +12, fullness +10, it gets fat), medicine gives a medicine from the bag when it is sick.",
  "Other pet game info. kind: pokedex is the Pokedex progress (1025 Pokemon, by region, shiny); farm is the "
  "Pokemon collected on the farm.",
  "Buy things with points and put them in the bag. Only: candy (2 points), medicine (3), strength_potion "
  "(5; energy drops slower), speed_potion (5; mood drops slower). Eggs, the shiny charm and the evolution "
  "potion must be bought on the board.",
};
static const char *const CARE_ID[8] = { "feed", "play", "bath", "pet", "sleep", "wake", "candy", "medicine" };
static const uint8_t CARE_ACT[8] = { MCP_FEED, MCP_PLAY,  MCP_BATH,  MCP_PET,
                                     MCP_SLEEP, MCP_WAKE, MCP_CANDY, MCP_MEDICINE };
static const char *const INFO_ID[2] = { "pokedex", "farm" };
static const uint8_t INFO_ACT[2] = { MCP_POKEDEX, MCP_FARM };
static const char *const BUY_ID[4] = { "candy", "medicine", "strength_potion", "speed_potion" };
static const uint8_t BUY_ITEM[4] = { ITEM_CANDY, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD };
// un nombre por objeto, en el orden de ITEM_*: un hueco era un puntero nulo en el "%s" de la mochila
// (la placa se reiniciaba en cuanto Stack-chan preguntaba con una megapiedra o una fruta en la mochila)
static const char *const ITEM_EN[] = { "candy", "medicine", "strength potion", "speed potion", "shiny charm",
                                       "common egg", "rare egg", "legendary egg", "evolution potion", "mega stone",
                                       "strength berry", "stamina berry", "speed berry", "gold berry", "fish", "pearl", "mega shard",
                                       "water egg", "fossil egg", "stamina potion", "mint", "shiny candy",
                                       "ability disc", "shiny egg",
                                       "fire stone", "water stone", "thunder stone", "leaf stone", "moon stone", "HP vitamin", "Sp.Atk vitamin", "Sp.Def vitamin",
                                       "heal berry", "cure berry", "X Attack", "power band",
                                       "focus sash", "leftovers", "fire plate", "water plate", "grass plate", "electric plate",
                                       "sturdy vest", "special vest",
                                       "fire berry", "water berry", "grass berry",
                                       "umbrella", "terrain crystal", "rain cape", "sun cape", "snow cape", "storm cape" };
static_assert(sizeof(ITEM_EN) / sizeof(ITEM_EN[0]) == ITEM_COUNT, "falta el nombre de algun objeto");
static const char *const NAT_EN[NAT_COUNT] = { "easygoing", "glutton", "playful", "tidy", "lazy" };
static const char *const REGION_EN[REGION_COUNT] = { "Kanto", "Johto", "Hoenn", "Sinnoh", "Unova",
                                                     "Kalos", "Alola", "Galar", "Paldea" };

// argumento obligatorio de texto con una lista cerrada de valores
static void opciones(JsonObject sch, JsonObject props, const char *key, const char *const *ids, int n,
                     const char *desc) {
  JsonObject p = props[key].to<JsonObject>();
  p["type"] = "string";
  JsonArray en = p["enum"].to<JsonArray>();
  for (int i = 0; i < n; i++) en.add(ids[i]);
  p["description"] = desc;
  sch["required"].to<JsonArray>().add(key);
}

void stackchanToolList(JsonArray tools) {
  for (int i = 0; i < T_COUNT; i++) {
    JsonObject t = tools.add<JsonObject>();
    t["name"] = TOOL_NAME[i];
    t["description"] = TOOL_DESC[i];
    JsonObject sch = t["inputSchema"].to<JsonObject>();
    sch["type"] = "object";
    JsonObject props = sch["properties"].to<JsonObject>();
    if (i == T_CARE) opciones(sch, props, "action", CARE_ID, 8, "What to do");
    if (i == T_INFO) opciones(sch, props, "kind", INFO_ID, 2, "What to look up");
    if (i == T_BUY) {
      JsonObject item = props["item"].to<JsonObject>();
      item["type"] = "string";
      JsonArray en = item["enum"].to<JsonArray>();
      for (const char *id : BUY_ID) en.add(id);
      item["description"] = "What to buy";
      JsonObject n = props["count"].to<JsonObject>();
      n["type"] = "integer";
      n["minimum"] = 1;
      n["maximum"] = MCP_BUY_MAX;
      n["description"] = "How many, default 1";
      sch["required"].to<JsonArray>().add("item");
    }
  }
}

static int elegir(const char *v, const char *const *ids, const uint8_t *acts, int n) {
  for (int i = 0; i < n; i++)
    if (!strcmp(v, ids[i])) return acts[i];
  return -1;
}

int stackchanFind(const char *name, JsonVariantConst args) {
  if (!name) return -1;
  if (!strcmp(name, TOOL_NAME[T_CARE])) return elegir(args["action"] | "", CARE_ID, CARE_ACT, 8);
  if (!strcmp(name, TOOL_NAME[T_INFO])) return elegir(args["kind"] | "", INFO_ID, INFO_ACT, 2);
  for (int i = 0; i < MCP_TOOL_COUNT; i++)  // status, buy y los nombres de antes
    if (!strcmp(name, NAME[i])) return i;
  return -1;
}

void stackchanArgs(uint8_t tool, JsonVariantConst args, uint8_t &a, uint8_t &b) {
  a = b = 0;
  if (tool != MCP_BUY) return;
  const char *item = args["item"] | "";
  a = 0xFF;  // desconocido
  for (int i = 0; i < 4; i++)
    if (!strcmp(item, BUY_ID[i])) a = BUY_ITEM[i];
  int n = args["count"] | 1;
  b = (uint8_t)(n < 1 ? 1 : n > MCP_BUY_MAX ? MCP_BUY_MAX : n);
}

// "candy 2, medicine 1"; "empty" si no hay nada
static void mochila(const Pet &pet, char *out, size_t cap) {
  out[0] = 0;
  size_t n = 0;
  for (int i = 0; i < ITEM_COUNT; i++) {
    if (!pet.bag[i]) continue;
    char e[40];
    int k = snprintf(e, sizeof(e), "%s%s %u", n ? ", " : "", ITEM_EN[i], pet.bag[i]);
    if (k <= 0 || n + (size_t)k >= cap) break;  // entero o nada: cortado a mitad de un caracter no es UTF-8
    memcpy(out + n, e, (size_t)k + 1);
    n += (size_t)k;
  }
  if (!n) snprintf(out, cap, "empty");
}

// "PIKACHU Lv.6 (easygoing): fullness 75, mood 90, energy 40, cleanliness 100, awake. Points 12, bag: empty, steps today 0."
static void resumen(const Pet &pet, const char *name, char *out, size_t cap) {
  char bolsa[400];  // con todo: 21 objetos, unos 330 bytes con 999 de cada
  mochila(pet, bolsa, sizeof(bolsa));
  snprintf(out, cap, "%s%s Lv.%u (%s): fullness %u, mood %u, energy %u, cleanliness %u%s%s%s. Points %ld, bag: %s, steps today %lu.",
           pet.shiny ? "shiny " : "", name, pet.level(), NAT_EN[pet.nature < NAT_COUNT ? pet.nature : 0],
           pet.fullness, pet.joy, pet.energy, pet.hygiene,
           pet.poops ? ", has poop" : "", pet.sleeping ? ", asleep" : ", awake", pet.sick ? ", sick" : "",
           (long)pet.points, bolsa, (unsigned long)pet.stepsToday);
}

static void pokedex(const Pet &pet, char *out, size_t cap) {
  unsigned shiny = 0;
  for (int d = 1; d <= PET_DEX_MAX; d++)
    if (pet.isShinyRegistered(d)) shiny++;
  int n = snprintf(out, cap, "Pokedex: %u/%d registered, %u shiny. By region: ", pet.registeredCount(), PET_DEX_MAX, shiny);
  for (int r = 0; r < REGION_COUNT && n > 0 && (size_t)n < cap; r++) {
    unsigned got = 0;
    for (int d = REGIONS[r].first; d <= REGIONS[r].last; d++)
      if (pet.isRegistered(d)) got++;
    n += snprintf(out + n, cap - n, "%s%s %u/%d%s", r ? ", " : "", REGION_EN[r], got,
                  REGIONS[r].last - REGIONS[r].first + 1, (pet.regionDone & (1 << r)) ? " (complete)" : "");
  }
  uint8_t abiertas = pet.unlockedRegions();
  if (n > 0 && (size_t)n < cap)
    snprintf(out + n, cap - n, ". Eggs can now hatch Pokemon from Kanto to %s (to open the next region, register what hatches in %s first).",
             REGION_EN[abiertas - 1], REGION_EN[abiertas - 1]);
}

static void comprar(Pet &pet, uint8_t item, uint8_t count, char *out, size_t cap) {
  if (item == 0xFF || item >= ITEM_COUNT) {
    snprintf(out, cap, "By voice you can only buy candy, medicine, strength potions and speed potions; buy eggs and the shiny charm in the shop on the board.");
    return;
  }
  uint8_t ok = 0;
  while (ok < count && pet.buy(item)) ok++;
  char bolsa[400];  // con todo: 21 objetos, unos 330 bytes con 999 de cada
  mochila(pet, bolsa, sizeof(bolsa));
  if (!ok)
    snprintf(out, cap, "Not enough points: %s costs %u, you have %ld.", ITEM_EN[item], ITEM_PRICE[item], (long)pet.points);
  else
    snprintf(out, cap, "Bought %u x %s for %u points%s. %ld points left, bag: %s.", ok, ITEM_EN[item],
             ok * ITEM_PRICE[item], ok < count ? " (that is all the points allowed)" : "", (long)pet.points, bolsa);
}

static void herramienta(Pet &pet, uint8_t tool, uint8_t a, uint8_t b, const StackchanCtx &ctx, char *out,
                        size_t cap) {
  // las que no dependen del compañero
  if (tool == MCP_POKEDEX) { pokedex(pet, out, cap); return; }
  if (tool == MCP_BUY) { comprar(pet, a, b, out, cap); return; }
  if (tool == MCP_FARM) {
    if (!ctx.farmList) snprintf(out, cap, "No SD card, so no farm.");
    else if (!ctx.farmList[0]) snprintf(out, cap, "There are no Pokemon on the farm yet.");
    else snprintf(out, cap, "On the farm: %s.", ctx.farmList);
    return;
  }

  if (pet.awaitingStarter()) { snprintf(out, cap, "No starter chosen yet; pick one on the board first."); return; }
  if (pet.vacant) { snprintf(out, cap, "No partner right now; open an egg on the board first. Points %ld.", (long)pet.points); return; }
  if (pet.ceremony) { snprintf(out, cap, "The Pokemon is saying goodbye; nothing can be done now."); return; }
  if (pet.isEgg()) {
    if (tool == MCP_PET) {
      pet.eggTap();
      sfxPlay(SFX_TAP);
      snprintf(out, cap, pet.isEgg() ? "Stroked the egg; it moved." : "Stroked the egg; it hatched!");
    } else {
      snprintf(out, cap, "It is still an egg; three pets (or a shake) will hatch it.");
    }
    return;
  }
  const char *msg = "";
  switch (tool) {
    case MCP_FEED:
      if (pet.sleeping) msg = "It is asleep and cannot eat.";
      else { pet.feed(); sfxPlay(SFX_EAT); msg = "Gave it a berry."; }
      break;
    case MCP_PLAY:
      if (pet.sleeping) msg = "It is asleep.";
      else if (pet.sick) msg = "It is sick; give it medicine first.";
      else { pet.play(); sfxPlay(SFX_HEART); msg = "Played with it for a while."; }
      break;
    case MCP_BATH:
      if (pet.sleeping) msg = "It is asleep; bathe it when it wakes.";
      else { if (ctx.bath) ctx.bath(); msg = "Bath time."; }
      break;
    case MCP_PET:
      if (pet.sleeping) msg = "It is sound asleep.";
      else { pet.caress(); sfxPlay(SFX_HEART); msg = "Stroked it; it is happy."; }
      break;
    case MCP_SLEEP:
      if (pet.sleeping) msg = "It is already asleep.";
      else { pet.toggleLight(); msg = "Lights off; it went to sleep."; }
      break;
    case MCP_WAKE:
      if (!pet.sleeping) msg = "It was already awake.";
      else { pet.toggleLight(); msg = "Lights on; it woke up."; }
      break;
    case MCP_CANDY:
      if (pet.sleeping) msg = "It is asleep and cannot eat.";
      else if (!pet.bag[ITEM_CANDY]) msg = "No candy in the bag; you can buy it with points (2 each).";
      else { pet.feedCandy(); sfxPlay(SFX_EAT); msg = "Gave it a candy."; }
      break;
    case MCP_MEDICINE:
      if (!pet.sick) msg = "It is not sick; no medicine needed.";
      else if (pet.sleeping) msg = "It is asleep; give the medicine when it wakes.";
      else if (!pet.bag[ITEM_MEDICINE]) msg = "No medicine in the bag; you can buy it with points (3 each).";
      else { pet.giveMedicine(); sfxPlay(SFX_EAT); msg = "Gave it medicine; it is well again."; }
      break;
    default: break;  // MCP_STATUS: solo el estado
  }
  // el estado detras, directo en out (antes pasaba por 400 bytes y con la mochila llena se cortaba)
  int n = snprintf(out, cap, "%s", msg);
  if (n >= 0 && (size_t)n < cap) resumen(pet, ctx.name, out + n, cap - n);
}

// snprintf corta por bytes: si el final quedo a mitad de un caracter, se quita ese trozo (no seria
// UTF-8 valido, y el texto va a xiaozhi por un WebSocket de texto)
static void utf8Cut(char *s) {
  size_t n = strlen(s), i = n;
  while (i > 0 && ((uint8_t)s[i - 1] & 0xC0) == 0x80) i--;  // bytes de continuacion del final
  if (i == 0) return;
  uint8_t c = (uint8_t)s[i - 1];
  size_t need = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
  if (n - (i - 1) < need) s[i - 1] = 0;
}

void stackchanTool(Pet &pet, uint8_t tool, uint8_t a, uint8_t b, const StackchanCtx &ctx, char *out,
                   size_t cap) {
  herramienta(pet, tool, a, b, ctx, out, cap);
  utf8Cut(out);
}
