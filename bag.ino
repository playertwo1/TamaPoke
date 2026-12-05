// Bolsa (8.17): pantalla propia con pestañas por tipo, elegir el blanco y abrir huevos a cualquier hora.
// Dos caminos: (a) boton BOLSA de la principal -> objeto -> blanco (el compañero o uno de la granja);
// (b) boton ITEM de la ficha (compañero o uno de la granja) -> la Bolsa ya con ese blanco fijo.
// La logica de que va a quien esta en bag.h (y pet.cpp: recUseItem, openEggAnywhere), con tests en test/test_bag.cpp.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

enum : uint8_t { BG_LIST = 0, BG_TARGET, BG_EGG };       // etapa
enum : uint8_t { BF_FREE = 0, BF_PARTNER, BF_FARM };      // blanco fijo (viene de la ficha) o a elegir

#define BG_TITLE_H 64     // tocar la cabecera = volver / salir
#define BG_TAB_Y 68       // pestañas: 3 x 2
#define BG_TAB_H 34
#define BG_TAB_GAP 8
#define BG_TAB_W ((UI_TEXT_W - 2 * BG_TAB_GAP) / 3)
#define BG_ROW_Y0 152     // lista de objetos: 4 filas
#define BG_ROW_STEP 60
#define BG_ROW_H 54
#define BG_ROWS 4
#define BG_TG_Y0 96       // lista de blancos: 5 filas
#define BG_TG_ROWS 5
#define BG_NAV_Y 398      // paginas de la lista
#define BG_NAV_H 36

static uint8_t bgStage = BG_LIST, bgTab = BAGTAB_EVO, bgPage = 0, bgTPage = 0, bgFix = BF_FREE;
static int16_t bgFixDex = 0;
static char bgFixName[24] = "";
static uint8_t bgItem = 0;
static int16_t *bgTgt = nullptr;  // blancos: -1 = el compañero, >= 0 = indice en la granja (en PSRAM, como la granja)
static int bgTgtN = 0;
static int *bgOrder = nullptr;

static const char *bagItemName(uint8_t id) {
  return id == BAG_ID_REGION ? T(S_ITEM_EGG_REGION) : id == BAG_ID_BRED ? T(S_ITEM_EGG_BRED) : T(ITEM_NAME[id]);
}

static FarmPort bagFarmPort() {
  FarmPort fp;
  fp.ready = farmReady();
  fp.count = fp.ready ? farmCount() : 0;
  fp.put = farmPut;
  return fp;
}

static uint8_t bagWant() { return bgFix == BF_PARTNER ? BAGT_PARTNER : bgFix == BF_FARM ? BAGT_FARM : 0; }

static int bagTabItems(uint8_t tab, uint8_t *out) { return bagList(pet, tab, bagWant(), out, 24); }

// la primera pestaña con algo (la de ahora si tiene)
static void bagPickTab() {
  uint8_t tmp[24];
  if (bagTabItems(bgTab, tmp)) return;
  for (uint8_t t = 0; t < BAGTAB_COUNT; t++)
    if (bagTabItems(t, tmp)) { bgTab = t; return; }
}

static void bagStart(uint8_t fix) {
  if (pet.ceremony) return;
  bgFix = fix;
  bgStage = BG_LIST;
  bgPage = 0;
  bagPickTab();
  bagOpen = true;
  bagDirty = true;
}

void openBag() {
  bgFixDex = 0;
  bagStart(BF_FREE);
}

// desde la ficha del compañero
void openBagForPartner() {
  if (pet.vacant || pet.isEgg()) return;
  char nb[40];
  snprintf(bgFixName, sizeof(bgFixName), "%s", petName(nb, sizeof(nb)));
  bgFixDex = 0;
  bagStart(BF_PARTNER);
}

// desde la ficha de uno de la granja (idx: su sitio en la granja)
void openBagForFarm(int idx) {
  if (idx < 0 || idx >= farmCount()) return;
  const FarmEntry &e = farmAt(idx);
  bgFixDex = e.speciesId;
  snprintf(bgFixName, sizeof(bgFixName), "%s", e.nick[0] ? e.nick : dexName(e.speciesId));
  bagStart(BF_FARM);
}

void closeBag() { bagOpen = false; }

// tras evolucionar o megaevolucionar: a la principal, a verlo
static void bagLeaveToMain() {
  bagOpen = false;
  shopOpen = false;
  cardOpen = false;
}

// ---------- usar sobre el compañero (el switch de siempre; antes vivia en la tienda) ----------

// ¿hay algo que decir de un huevo que no se puede abrir?
static const char *eggOpenMsg(uint8_t r) {
  switch (r) {
    case EGGOPEN_NONE: return T(S_NONE_LEFT);
    case EGGOPEN_BUSY: return pet.questAway() ? T(S_AWAY) : T(S_CANT_USE);
    case EGGOPEN_EGG: return T(S_HATCH_FIRST);
    case EGGOPEN_NO_SD: return T(S_NEED_SD);
    case EGGOPEN_HAS_ONE: return T(S_FARM_HAS_ONE);
    case EGGOPEN_FULL: return T(S_FARM_FULL);
  }
  return nullptr;
}

static uint8_t bgPendEgg = 0;
static void bagEggRetry() {  // ya hay sitio: la Bolsa vuelve y repite el toque del huevo
  openBag();
  bagEggStart(bgPendEgg);
}

// tocar un huevo: sin compañero se abre; con compañero, antes se pregunta (el compañero va a la granja)
static void bagEggStart(uint8_t id) {
  const uint8_t sel = bagEggSel(id);
  if (sel == 0xFF) return;
  const FarmPort fp = bagFarmPort();
  const uint8_t chk = pet.eggOpenCheck(sel, fp);
  if (chk == EGGOPEN_FULL) {  // 9.A: granja llena: se elige a quien soltar y despues se vuelve a intentar
    bgPendEgg = id;
    bagOpen = false;
    farmEnsureRoom(bagEggRetry);
    return;
  }
  if (chk != EGGOPEN_OK) { toast(eggOpenMsg(chk)); return; }
  bgItem = id;
  if (pet.vacant) {
    if (pet.openEggAnywhere(sel, fp) == EGGOPEN_OK) bagLeaveToMain();
    return;
  }
  bgStage = BG_EGG;
  bagDirty = true;
}

// el si de la pregunta: guarda al compañero en la granja y abre el huevo
static void bagEggConfirm() {
  static char msg[48];
  char nb[40];
  snprintf(msg, sizeof(msg), T(S_BAG_STORED_FMT), petName(nb, sizeof(nb)));
  const uint8_t r = pet.openEggAnywhere(bagEggSel(bgItem), bagFarmPort());
  if (r == EGGOPEN_OK) {
    sfxPlay(SFX_BYE);
    bagLeaveToMain();
    toast(msg);
    return;
  }
  toast(eggOpenMsg(r));  // nada cambio: ni el compañero ni el huevo
  bgStage = BG_LIST;
  bagDirty = true;
}

// usar algo de la mochila sobre el compañero. Devuelve a la principal si evoluciona o megaevoluciona
void useItem(int item) {
  if (item >= ITEM_COUNT) return;
  if (bagIsEgg((uint8_t)item)) { bagEggStart((uint8_t)item); return; }
  if (pet.bag[item] == 0) { toast(T(S_NONE_LEFT)); return; }
  if (pet.questAway()) { toast(T(S_AWAY)); return; }  // de expedicion
  if (item >= ITEM_FRUIT_STA && item <= ITEM_FRUIT_GOLD) {
    uint8_t r = pet.eatFruit(item);
    if (r == FRUIT_UP) sfxPlay(SFX_EAT);
    toast(r == FRUIT_UP ? T(fruitUpMsg(item)) : r == FRUIT_FULL ? T(S_FRUIT_FULL)
          : r == FRUIT_MAXED ? T(S_MAXED) : pet.sleeping ? T(S_ASLEEP) : T(S_CANT_USE));
    bagDirty = shopDirty = true;
    return;
  }
  switch (item) {
    case ITEM_FISH:
      if (pet.eatFish()) { sfxPlay(SFX_EAT); toast(T(S_FISH_YUM)); }
      else toast(pet.sleeping ? T(S_ASLEEP) : T(S_CANT_USE));
      break;
    case ITEM_PEARL:
      toast(pet.usePearl() ? T(S_PEARL_HAPPY) : T(S_CANT_USE));
      break;
    case ITEM_MEGA_SHARD:
      toast(T(S_SHARD_AUTO));
      break;
    case ITEM_CANDY:
      if (pet.isEgg()) { toast(T(S_CANT_USE)); return; }
      pet.feedCandy();
      toast(T(S_USED));
      break;
    case ITEM_MEDICINE:
      if (!pet.sick) { toast(T(S_NOT_SICK)); return; }
      pet.giveMedicine();
      toast(T(S_USED));
      break;
    case ITEM_POTION_STR:
    case ITEM_POTION_SPD:
    case ITEM_POTION_END:
      if (pet.isEgg()) { toast(T(S_CANT_USE)); return; }
      toast(pet.usePotion(item) ? T(S_USED) : T(S_MAXED));
      break;
    case ITEM_SHINY_CHARM:
      toast(T(S_CHARM_AUTO));
      break;
    case ITEM_MEGA_STONE: {  // megaevoluciona un dia; si no se puede, dice por que (y no la gasta)
      uint8_t r = pet.useMegaStone();
      if (r == MEGA_OK) { bagLeaveToMain(); return; }  // a la principal, a verlo
      toast(T(r == MEGA_NO_FORM ? S_MEGA_NO_FORM : r == MEGA_ALREADY ? S_MEGA_ALREADY
              : pet.sleeping ? S_ASLEEP : S_CANT_USE));
      break;
    }
    case ITEM_POTION_EVO:  // ya puede evolucionar (si le hacia falta)
      toast(pet.useEvoPotion() ? T(S_EVO_READY) : T(S_CANT_USE));
      break;
    case ITEM_STONE_FIRE: case ITEM_STONE_WATER: case ITEM_STONE_THUNDER: case ITEM_STONE_LEAF: case ITEM_STONE_MOON: {
      const uint8_t r = pet.useStone(item - ITEM_STONE_FIRE);  // evoluciona al momento (D7/D8)
      if (r == 0) { bagLeaveToMain(); return; }                  // a la principal, a verlo
      toast(T(r == 2 ? S_STONE_FARM : r == 3 ? S_CANT_USE : S_STONE_NOTHING));
      break;
    }
    case ITEM_VIT_HP: case ITEM_VIT_SPA: case ITEM_VIT_SPD:
      if (pet.isEgg()) { toast(T(S_CANT_USE)); return; }
      toast(pet.useVitamin(item) ? T(S_USED) : T(S_MAXED));
      break;
    case ITEM_BERRY_HEAL: case ITEM_BERRY_CURE: case ITEM_X_ATTACK: case ITEM_BERRY_RESIST_FIRE: case ITEM_BERRY_RESIST_WATER:
    case ITEM_BERRY_RESIST_GRASS:  // van (o no) a la proxima lucha manual
      toast(pet.toggleKit(item) ? T((pet.battleKit & kitBitOfItem(item)) ? S_KIT_ON : S_KIT_OFF)
                                : T(S_CANT_USE));
      break;
    case ITEM_HELD_POWER: case ITEM_HELD_SASH: case ITEM_HELD_LEFTOVERS: case ITEM_HELD_PLATE_FIRE: case ITEM_HELD_PLATE_WATER:
    case ITEM_HELD_PLATE_GRASS: case ITEM_HELD_PLATE_ELECTRIC: case ITEM_HELD_GUARD_PHYS: case ITEM_HELD_GUARD_SPEC:  // se lleva uno a la vez
    case ITEM_HELD_UMBRELLA: case ITEM_HELD_CRYSTAL: case ITEM_HELD_CAPE_RAIN: case ITEM_HELD_CAPE_SUN: case ITEM_HELD_CAPE_SNOW:
    case ITEM_HELD_CAPE_STORM:
      if (!pet.toggleHeld(item)) toast(T(S_CANT_USE));
      else toast(pet.heldItem == heldOfItem(item) ? T((StrId)(S_HELD_FX_POWER + heldOfItem(item) - 1)) : T(S_HELD_OFF));  // al ponerselo, lo que hace
      break;
    case ITEM_MINT:  // otro caracter al azar: el aviso dice cual
      if (pet.useMint()) { sfxPlay(SFX_EAT); toast(T((StrId)(S_NAT_EASY + pet.nature))); }
      else toast(T(S_CANT_USE));
      break;
    case ITEM_SHINY_CANDY: {  // sale shiny ya; si no puede (o no hay sprite shiny), no se gasta
      if (pet.isEgg() || pet.vacant || pet.ceremony != CER_NONE) { toast(T(S_CANT_USE)); break; }
      if (pet.shiny) { toast(T(S_IS_SHINY)); break; }
      if (!pmdHasShiny(pet.speciesId)) { toast(T(S_NO_SHINY_ART)); break; }  // 10 especies: se veria igual
      if (!pet.useShinyCandy()) { toast(T(S_CANT_USE)); break; }
      static char t[64];
      char nb[24];
      snprintf(t, sizeof(t), T(S_SHINY_NOW_FMT), petName(nb, sizeof(nb)));
      toast(t);
      sfxPlay(SFX_MEDAL);
      break;
    }
    case ITEM_ABILITY_DISC:  // las habilidades se cambian en el Status
      toast(T(S_DISC_SOON));
      break;
    default:
      break;
  }
  bagDirty = shopDirty = true;
}

// ---------- usar sobre uno de la granja ----------

static void bagApplyFarm(int idx, uint8_t item) {
  if (idx < 0 || idx >= farmCount()) return;
  PetRec r;
  const int16_t dex = farmAt(idx).speciesId;
  if (!farmPeek(dex, r)) { toast(T(S_NEED_SD)); return; }
  const RecUse u = recUseItem(pet, r, item, pet.dayNow());
  if (u.res != RU_OK) {
    toast(u.res == RU_NO_QTY ? T(S_NONE_LEFT) : u.res == RU_MAXED ? T(S_MAXED) : u.res == RU_FRUIT_FULL ? T(S_FRUIT_FULL) : T(S_CANT_USE));
    bagDirty = true;
    return;
  }
  if (!farmPut(pet, r)) { toast(T(S_NEED_SD)); return; }  // primero la ficha y luego la mochila: si falla, no se gasta
  if (u.spend) pet.bag[item]--;
  if (u.give != 0xFF && pet.bag[u.give] < 999) pet.bag[u.give]++;
  pet.markDirty();
  if (isFruit(item)) { toast(T(fruitUpMsg(item))); sfxPlay(SFX_EAT); }
  else if (item == ITEM_MINT) { toast(T((StrId)(S_NAT_EASY + r.nature))); sfxPlay(SFX_EAT); }
  else if (heldOfItem(item)) toast(r.heldItem == heldOfItem(item) ? T((StrId)(S_HELD_FX_POWER + heldOfItem(item) - 1)) : T(S_HELD_OFF));
  else toast(T(S_USED));
  farmReloadRec();  // la ficha abierta de la granja (si la hay) muestra lo nuevo
  bagDirty = true;
}

// ---------- blancos ----------

// compañero (si puede recibir el objeto) y los de la granja que lo admiten, los favoritos primero
static void bagBuildTargets(uint8_t item) {
  if (!bgTgt) bgTgt = (int16_t *)ps_malloc((PET_DEX_MAX + 1) * sizeof(int16_t));
  if (!bgOrder) bgOrder = (int *)ps_malloc(PET_DEX_MAX * sizeof(int));
  bgTgtN = 0;
  if (!bgTgt) return;
  if (!pet.vacant && !pet.isEgg()) bgTgt[bgTgtN++] = -1;
  if ((bagTargetsOf(item) & BAGT_FARM) && farmReady() && bgOrder) {
    const int n = farmFavOrder(bgOrder);
    for (int i = 0; i < n && bgTgtN <= PET_DEX_MAX; i++) bgTgt[bgTgtN++] = (int16_t)bgOrder[i];
  }
}

static int bagPages(int n, int per) { return n > 0 ? (n + per - 1) / per : 1; }

static void bagOpenTargets(uint8_t item) {
  bgItem = item;
  bagBuildTargets(item);
  if (bgTgtN == 0) { toast(pet.vacant ? T(S_NO_PARTNER) : pet.isEgg() ? T(S_HATCH_FIRST) : T(S_BAG_NO_ONE)); return; }
  bgTPage = 0;
  bgStage = BG_TARGET;
  bagDirty = true;
}

// desde la cosecha de la tienda: el objeto ya elegido, a elegir blanco
void bagFromShop(uint8_t item) {
  if (item >= ITEM_COUNT) return;
  if (pet.bag[item] == 0) { toast(T(S_NONE_LEFT)); return; }
  bgFix = BF_FREE;
  bgFixDex = 0;
  bgTab = bagTabOf(item);
  bgPage = 0;
  bagOpen = true;
  bgStage = BG_LIST;
  bagTapItem(item);
  bagDirty = true;
}

// tocar un objeto de la lista
void bagTapItem(uint8_t id) {
  const uint8_t tg = bagTargetsOf(id);
  if (tg & BAGT_EGG) { bagEggStart(id); return; }
  if (bgFix == BF_PARTNER) { useItem(id); return; }
  if (bgFix == BF_FARM) {
    for (int i = 0; i < farmCount(); i++)
      if (farmAt(i).speciesId == bgFixDex) { bagApplyFarm(i, id); return; }
    return;
  }
  if (tg & BAGT_INFO) { useItem(id); return; }  // el aviso (amuleto, trozos, disco)
  if (pet.questAway()) { toast(T(S_AWAY)); return; }
  bagOpenTargets(id);
}

// ---------- dibujo ----------

static void bagDrawTab(int c, int r, uint8_t tab, bool sel, bool empty) {
  const int x = UI_M + c * (BG_TAB_W + BG_TAB_GAP), y = BG_TAB_Y + r * (BG_TAB_H + 4);
  gfx->fillRoundRect(x, y, BG_TAB_W, BG_TAB_H, 10, sel ? UI_BAR_OK : empty ? UI_TRACK : UI_WHITE);
  gfx->drawRoundRect(x, y, BG_TAB_W, BG_TAB_H, 10, UI_INK);
  const char *l = T((StrId)(S_BAGTAB_EVO + tab));
  setSize(2);
  gfx->setTextColor(sel ? UI_WHITE : empty ? UI_HINT : UI_INK);
  const int tw = textW(l, 2), s = tw + 34 + 8 <= BG_TAB_W ? 2 : 1, iw = 16 * s + 2;  // icono 8.20: 32 px si cabe, si no 16 px
  const int ix = x + (BG_TAB_W - (iw + tw)) / 2;
  artDrawP(sel ? FA_TAB_ON[tab] : FA_TAB_OFF[tab], FARM_PAL, ix, y + (BG_TAB_H - 16 * s) / 2, s);
  setCur(ix + iw, y + 9);
  printT(l);
}

static void bagDrawNav(int page, int pages) {
  if (pages <= 1) return;
  char l[16];
  snprintf(l, sizeof(l), "%d/%d", page + 1, pages);
  setSize(3);
  gfx->setTextColor(UI_INK);
  setCur(centerX(l, 3), BG_NAV_Y + 6);
  printT(l);
  const int cy = BG_NAV_Y + BG_NAV_H / 2;  // flechas de la arte (16x16 a 2x); sin pagina a donde ir, no se dibujan
  if (page > 0) artDrawP(FA_ARROW[0], FARM_PAL, UI_M + 12, cy - 16, 2);
  if (page < pages - 1) artDrawP(FA_ARROW[1], FARM_PAL, SCR_W - UI_M - 44, cy - 16, 2);
}

static void bagDrawTitle(const char *t) {
  int s = 3;
  setSize(3);
  if (textW(t, 3) > UI_TEXT_W) s = 2;
  setSize(s);
  gfx->setTextColor(UI_INK);
  setCur(centerX(t, s), s == 3 ? 22 : 28);
  printT(t);
}

static void bagRenderList() {
  char head[40];
  if (bgFix == BF_FREE) snprintf(head, sizeof(head), "%s", T(S_BAG));
  else snprintf(head, sizeof(head), T(S_BAG_FOR_FMT), bgFixName);
  bagDrawTitle(head);
  uint8_t tmp[24];
  for (uint8_t t = 0; t < BAGTAB_COUNT; t++) bagDrawTab(t % 3, t / 3, t, t == bgTab, bagTabItems(t, tmp) == 0);
  uint8_t ids[24];
  const int n = bagTabItems(bgTab, ids);
  const int pages = bagPages(n, BG_ROWS);
  if (bgPage >= pages) bgPage = pages - 1;
  if (n == 0) {
    const char *m = T(S_BAG_EMPTY);
    artDrawP(FA_BAG_EMPTY[0], FARM_PAL, CX - 48, 164, 2);  // la mochila abierta y vacia (arte, 48x48 a 2x)
    setSize(2);
    gfx->setTextColor(UI_HINT);
    setCur(centerX(m, 2), 276);
    printT(m);
    return;
  }
  for (int r = 0; r < BG_ROWS; r++) {
    const int k = bgPage * BG_ROWS + r;
    if (k >= n) break;
    const uint8_t id = ids[k];
    const int y = BG_ROW_Y0 + r * BG_ROW_STEP;
    const uint8_t kb = id < ITEM_COUNT ? kitBitOfItem(id) : 0;
    const bool on = (kb && (pet.battleKit & kb)) || (id < ITEM_COUNT && heldOfItem(id) && pet.heldItem == heldOfItem(id));
    gfx->fillRoundRect(UI_M, y, UI_TEXT_W, BG_ROW_H, 10, UI_WHITE);
    gfx->drawRoundRect(UI_M, y, UI_TEXT_W, BG_ROW_H, 10, on ? UI_BAR_OK : UI_INK);
    if (on) gfx->drawRoundRect(UI_M + 1, y + 1, UI_TEXT_W - 2, BG_ROW_H - 2, 10, UI_BAR_OK);
    drawItemIcon(id, UI_M + 3, y + 3);
    char q[12];
    snprintf(q, sizeof(q), T(S_OWN_FMT), (unsigned)bagQty(pet, id));
    setSize(3);
    const int qw = textW(q, 3);
    gfx->setTextColor(UI_INK);
    setCur(UI_M + UI_TEXT_W - 14 - qw, y + 15);
    printT(q);
    setSize(2);
    setCur(UI_M + 58, y + 19);
    printT(bagItemName(id));
    if (on) {  // va a la lucha / lo lleva: el punto verde de siempre
      gfx->fillCircle(UI_M + UI_TEXT_W - 14 - qw - 16, y + BG_ROW_H / 2, 6, UI_BAR_OK);
      gfx->drawCircle(UI_M + UI_TEXT_W - 14 - qw - 16, y + BG_ROW_H / 2, 6, UI_INK);
    }
  }
  bagDrawNav(bgPage, pages);
}

static void bagRenderTargets() {
  const uint8_t tg = bagTargetsOf(bgItem);
  bagDrawTitle(bagItemName(bgItem));
  drawItemIcon(bgItem, UI_M, 16);
  const bool soloUno = !(tg & BAGT_FARM);
  const char *h = soloUno ? T(S_BAG_PARTNER_ONLY) : T(S_BAG_PICK_TARGET);
  setSize(2);
  gfx->setTextColor(UI_HINT);
  setCur(centerX(h, 2), 68);
  printT(h);
  const int pages = bagPages(bgTgtN, BG_TG_ROWS);
  if (bgTPage >= pages) bgTPage = pages - 1;
  for (int r = 0; r < BG_TG_ROWS; r++) {
    const int k = bgTPage * BG_TG_ROWS + r;
    if (k >= bgTgtN) break;
    const int y = BG_TG_Y0 + r * BG_ROW_STEP;
    const bool socio = bgTgt[k] < 0;
    char nm[24], lv[12];
    uint16_t level;
    bool shiny;
    if (socio) {
      char nb[40];
      snprintf(nm, sizeof(nm), "%s", petName(nb, sizeof(nb)));
      level = pet.level();
      shiny = pet.shiny;
    } else {
      const FarmEntry &e = farmAt(bgTgt[k]);
      snprintf(nm, sizeof(nm), "%s", e.nick[0] ? e.nick : dexName(e.speciesId));
      level = farmLevel(e, pet.lastSeenEpoch);
      shiny = e.shiny;
    }
    gfx->fillRoundRect(UI_M, y, UI_TEXT_W, BG_ROW_H, 10, UI_WHITE);
    gfx->drawRoundRect(UI_M, y, UI_TEXT_W, BG_ROW_H, 10, socio ? UI_BAR_OK : UI_INK);
    if (socio) gfx->drawRoundRect(UI_M + 1, y + 1, UI_TEXT_W - 2, BG_ROW_H - 2, 10, UI_BAR_OK);
    snprintf(lv, sizeof(lv), T(S_LVL_FMT), (unsigned)level);
    setSize(2);
    gfx->setTextColor(UI_INK);
    setCur(UI_M + UI_TEXT_W - 14 - textW(lv, 2), y + 19);
    printT(lv);
    // 8.20: la miniatura (40x40) dentro del marco de objetivo de la arte (48x48)
    const uint8_t *th = thumbs.get(socio ? pet.speciesId : farmAt(bgTgt[k]).speciesId);
    if (th) drawThumbFeet(th, UI_M + 3 + 24, y + 3 + 44, 1, false);
    artDrawP(FA_TARGET[0], FARM_PAL, UI_M + 3, y + 3, 1);
    char l[32];
    snprintf(l, sizeof(l), "%s%s", shiny ? "*" : "", nm);
    setCur(UI_M + 62, socio ? y + 7 : y + 19);
    printT(l);
    if (socio) {  // la etiqueta, debajo del nombre
      gfx->setTextColor(UI_BAR_OK);
      setCur(UI_M + 62, y + 31);
      printT(T(S_BAG_PARTNER_TAG));
    }
  }
  bagDrawNav(bgTPage, pages);
}

void renderBag() {
  const bool avisando = toastMsg && timeLeft(toastUntil);
  if (!bagDirty && !avisando) return;
  bagDirty = avisando;  // repinta una vez mas al apagarse el aviso
  uiBg(UI_BG_DAY);
  if (bgStage == BG_TARGET) bagRenderTargets();
  else bagRenderList();
  if (bgStage == BG_EGG) {
    char l1[40], nb[40];
    snprintf(l1, sizeof(l1), T(S_BAG_STORE_FMT), petName(nb, sizeof(nb)));
    drawAskBox(l1, T(S_BAG_OPEN_EGG));
  }
  drawToast();
  gfx->flush();
}

// ---------- toques y deslizar ----------

static bool bagNavTap(int16_t x, int16_t y, uint8_t &page, int pages) {
  if (pages <= 1 || y < BG_NAV_Y || y > BG_NAV_Y + BG_NAV_H + 8) return false;
  if (x < CX - 60 && page > 0) page--;
  else if (x > CX + 60 && page < pages - 1) page++;
  bagDirty = true;
  return true;
}

void bagTap(int16_t x, int16_t y) {
  if (bgStage == BG_EGG) {  // ¿guardar al compañero en la granja y abrir el huevo?
    const bool si = askTap(x, y);
    if (si) bagEggConfirm();
    else { bgStage = BG_LIST; bagDirty = true; }
    return;
  }
  if (y < BG_TITLE_H) {
    if (bgStage == BG_TARGET) { bgStage = BG_LIST; bagDirty = true; }
    else closeBag();
    return;
  }
  if (bgStage == BG_TARGET) {
    if (bagNavTap(x, y, bgTPage, bagPages(bgTgtN, BG_TG_ROWS))) return;
    if (y < BG_TG_Y0 || x < UI_M || x > UI_M + UI_TEXT_W) return;
    const int r = (y - BG_TG_Y0) / BG_ROW_STEP;
    if (r >= BG_TG_ROWS || (y - BG_TG_Y0) % BG_ROW_STEP >= BG_ROW_H) return;
    const int k = bgTPage * BG_TG_ROWS + r;
    if (k >= bgTgtN) return;
    if (bgTgt[k] < 0) useItem(bgItem);
    else bagApplyFarm(bgTgt[k], bgItem);
    if (bgStage == BG_TARGET && bagQty(pet, bgItem) == 0) { bgStage = BG_LIST; bagPickTab(); }
    bagDirty = true;
    return;
  }
  if (y >= BG_TAB_Y && y < BG_TAB_Y + 2 * (BG_TAB_H + 4) && x >= UI_M && x < UI_M + UI_TEXT_W) {
    const int c = (x - UI_M) / (BG_TAB_W + BG_TAB_GAP), r = (y - BG_TAB_Y) / (BG_TAB_H + 4);
    if (c < 3 && r < 2) { bgTab = (uint8_t)(r * 3 + c); bgPage = 0; bagDirty = true; sfxPlay(SFX_TAP); }
    return;
  }
  uint8_t ids[24];
  const int n = bagTabItems(bgTab, ids);
  if (bagNavTap(x, y, bgPage, bagPages(n, BG_ROWS))) return;
  if (y < BG_ROW_Y0 || x < UI_M || x > UI_M + UI_TEXT_W) return;
  const int r = (y - BG_ROW_Y0) / BG_ROW_STEP;
  if (r >= BG_ROWS || (y - BG_ROW_Y0) % BG_ROW_STEP >= BG_ROW_H) return;
  const int k = bgPage * BG_ROWS + r;
  if (k >= n) return;
  bagTapItem(ids[k]);
  bagDirty = true;
}

// izquierda/derecha: la pestaña siguiente / anterior; desde la primera hacia la derecha, salir
void bagSwipe(int dir) {
  if (bgStage == BG_EGG) { bgStage = BG_LIST; bagDirty = true; return; }
  if (bgStage == BG_TARGET) { bgStage = BG_LIST; bagDirty = true; return; }
  const int nt = (int)bgTab - dir;
  if (nt < 0) { closeBag(); return; }
  if (nt >= BAGTAB_COUNT) return;
  bgTab = (uint8_t)nt;
  bgPage = 0;
  bagDirty = true;
}

// arriba/abajo: la pagina de la lista
void bagSwipeV(int dir) {
  uint8_t ids[24];
  if (bgStage == BG_TARGET) {
    const int p = bgTPage + (dir < 0 ? 1 : -1);
    if (p >= 0 && p < bagPages(bgTgtN, BG_TG_ROWS)) { bgTPage = (uint8_t)p; bagDirty = true; }
  } else if (bgStage == BG_LIST) {
    const int p = bgPage + (dir < 0 ? 1 : -1);
    if (p >= 0 && p < bagPages(bagTabItems(bgTab, ids), BG_ROWS)) { bgPage = (uint8_t)p; bagDirty = true; }
  }
}
