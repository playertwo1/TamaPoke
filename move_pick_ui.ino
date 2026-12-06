// Tela Escolher golpe (F10-D.3): lista rolavel com os golpes ja aprendidos elegiveis
// para o slot tocado e preview em cinza dos golpes bloqueados (aprendidos em nivel maior).
// Logica pura em battle_pick.h; aqui ficam apenas desenho, rolagem e toque.
// (pestana de TamaPoke.ino: Arduino une em ordem alfabetica)

#define MP_LIST_Y 64
#define MP_LIST_B 446
#define MP_CARD_X UI_M
#define MP_CARD_W (UI_TEXT_W - 12)
#define MP_CARD_H 62
#define MP_CARD_GAP 6
#define MP_STEP (MP_CARD_H + MP_CARD_GAP)

static MovePickList mpList;
static BMoveId mpCur[4];
static uint16_t mpDex = 0;
static uint16_t mpLevel = 1;
static uint8_t mpSupportSel = 0;
static BMoveId mpExtra = 0;
static int mpSlot = 0;
static bool mpFromFarm = false;
static char mpOwnerName[40] = "";
static int mpScroll = 0;
static int mpScroll0 = 0;
static bool mpDirty = true;
static Lang mpLang = LANG_EN;

static const char *mpMoveName(BMoveId idx) { return gLang == LANG_PT ? BMOVE_NAME_PT[idx] : BMOVE_NAME_EN[idx]; }

static const char *mpCatName(uint8_t cat) {
  return cat == 0 ? T(S_MP_CAT_PHYS) : cat == 1 ? T(S_MP_CAT_SPEC) : T(S_MP_CAT_STAT);
}

static int mpMaxScroll() {
  const int totalH = mpList.count ? mpList.count * MP_STEP - MP_CARD_GAP : 0;
  const int viewH = MP_LIST_B - MP_LIST_Y;
  return totalH > viewH ? totalH - viewH : 0;
}

static void mpOpenCommon(const StatusView &v, int slot, bool fromFarm, BMoveId extra) {
  mpFromFarm = fromFarm;
  mpSlot = slot;
  mpDex = v.a.dex;
  mpLevel = v.level;
  mpSupportSel = v.a.supportSel;
  mpExtra = extra;
  memcpy(mpCur, v.mv, sizeof(mpCur));
  snprintf(mpOwnerName, sizeof(mpOwnerName), "%s", v.name ? v.name : "");
  mpList = battlePickBuild(mpDex, mpLevel, mpCur, mpSlot, mpSupportSel, mpExtra);
  mpScroll = 0;
  mpScroll0 = 0;
  mpLang = gLang;
  movePickOpen = true;
  mpDirty = true;
}

void openMovePickPartner(int slot) {
  if (slot < 0 || slot >= 4) return;
  const StatusView v = statusOfPet();
  mpOpenCommon(v, slot, false, pet.eggMove);
}

void openMovePickFarm(int slot) {
  if (slot < 0 || slot >= 4 || !farmRecOk) return;
  const StatusView v = statusOfFarm();
  mpOpenCommon(v, slot, true, farmRec.eggMove);
}

void closeMovePick() {
  movePickOpen = false;
  mpDirty = false;
}

void movePickDragStart() {
  mpScroll0 = mpScroll;
}

void movePickDrag(int16_t dx, int16_t dy) {
  if (abs(dy) <= 30 || abs(dy) < abs(dx)) return;
  const int maxS = mpMaxScroll();
  int next = mpScroll0 - dy;
  if (next < 0) next = 0;
  if (next > maxS) next = maxS;
  if (next != mpScroll) {
    mpScroll = next;
    mpDirty = true;
  }
}

void movePickSwipe(int dir) {
  if (dir > 0) {
    sfxPlay(SFX_TAP);
    closeMovePick();
  }
}

void movePickTap(int16_t x, int16_t y) {
  if (y < MP_LIST_Y) {
    sfxPlay(SFX_TAP);
    closeMovePick();
    return;
  }
  if (y >= MP_LIST_B || x < MP_CARD_X || x >= MP_CARD_X + MP_CARD_W) return;
  const int cy = y - MP_LIST_Y + mpScroll;
  const int idx = cy / MP_STEP;
  const int rem = cy % MP_STEP;
  if (idx < 0 || idx >= mpList.count || rem >= MP_CARD_H) return;

  const MovePickItem &it = mpList.items[idx];
  if (it.state == MP_LOCKED) {
    static char msg[40];
    snprintf(msg, sizeof(msg), T(S_MP_LOCKED_FMT), (unsigned)it.learnLv);
    toast(msg);
    sfxPlay(SFX_DENY);
    mpDirty = true;
    return;
  }
  if (it.state == MP_OK) {
    if (!battlePickApply(mpDex, mpLevel, mpCur, mpSlot, it.move, mpSupportSel, mpExtra)) return;
    if (!mpFromFarm) {
      battleEncodeMoves(mpCur, pet.moves);
      pet.markDirty();
    } else {
      PetRec r;
      if (!farmPeek(mpDex, r)) {
        toast(T(S_NEED_SD));
        mpDirty = true;
        return;
      }
      battleEncodeMoves(mpCur, r.moves);
      if (!farmPut(pet, r)) {
        toast(T(S_NEED_SD));
        mpDirty = true;
        return;
      }
      farmRec = r;
      pet.markDirty();
    }
  }
  sfxPlay(SFX_TAP);
  closeMovePick();
}

void renderMovePick() {
  const bool avisando = toastMsg && timeLeft(toastUntil);
  if (mpLang != gLang) {
    mpLang = gLang;
    mpDirty = true;
  }
  if (!mpDirty && !avisando) return;
  mpDirty = avisando;

  uiBg(UI_BG_DAY);

  if (mpList.count == 0) {
    setSize(2);
    gfx->setTextColor(UI_HINT);
    setCur(centerX(T(S_MP_EMPTY), 2), CY - 7);
    printT(T(S_MP_EMPTY));
  } else {
    for (int i = 0; i < mpList.count; ++i) {
      const int y = MP_LIST_Y + i * MP_STEP - mpScroll;
      if (y + MP_CARD_H <= MP_LIST_Y || y >= MP_LIST_B) continue;

      const MovePickItem &it = mpList.items[i];
      const BMove &m = BMOVES[it.move];
      const bool locked = it.state == MP_LOCKED;
      const bool equipped = it.state == MP_EQUIPPED;

      gfx->fillRoundRect(MP_CARD_X, y, MP_CARD_W, MP_CARD_H, 10, locked ? UI_TRACK : UI_WHITE);
      gfx->drawRoundRect(MP_CARD_X, y, MP_CARD_W, MP_CARD_H, 10, equipped ? UI_BAR_OK : UI_TRACK);
      if (equipped) gfx->drawRoundRect(MP_CARD_X + 1, y + 1, MP_CARD_W - 2, MP_CARD_H - 2, 9, UI_BAR_OK);

      // Linha 1: nome do golpe + estado ("EM USO" ou "Nv N")
      const char *name = mpMoveName(it.move);
      const int ns = textW(name, 2) <= MP_CARD_W - 108 ? 2 : 1;
      setSize(ns);
      gfx->setTextColor(locked ? UI_HINT : UI_INK);
      setCur(MP_CARD_X + 10, y + (ns == 2 ? 6 : 10));
      printT(name);

      if (locked) {
        char lv[16];
        snprintf(lv, sizeof(lv), T(S_MP_LV_FMT), (unsigned)it.learnLv);
        setSize(2);
        gfx->setTextColor(UI_HINT);
        setCur(MP_CARD_X + MP_CARD_W - 10 - textW(lv, 2), y + 6);
        printT(lv);
      } else if (equipped) {
        const char *tag = T(S_MP_IN_USE);
        setSize(2);
        gfx->setTextColor(UI_BAR_OK);
        setCur(MP_CARD_X + MP_CARD_W - 10 - textW(tag, 2), y + 6);
        printT(tag);
      }

      // Linha 2: tipo (cor TYPE_COL), categoria e poder (quando causa dano)
      setSize(2);
      const char *ty = T((StrId)(S_TY_NORMAL + m.type));
      gfx->setTextColor(TYPE_COL[m.type]);
      int x2 = MP_CARD_X + 10;
      setCur(x2, y + 26);
      printT(ty);
      x2 += textW(ty, 2) + 12;

      char catPwr[40];
      if (m.cat != 2) {
        char pw[16];
        snprintf(pw, sizeof(pw), T(S_MP_PWR_FMT), (unsigned)m.power);
        snprintf(catPwr, sizeof(catPwr), "%s  %s", mpCatName(m.cat), pw);
      } else {
        snprintf(catPwr, sizeof(catPwr), "%s", mpCatName(m.cat));
      }
      gfx->setTextColor(locked ? UI_HINT : UI_INK);
      setCur(x2, y + 26);
      printT(catPwr);

      // Linha 3: precisao, prioridade (se != 0) e efeito executado pelo motor
      setSize(1);
      char meta[48];
      if (m.acc == 0) snprintf(meta, sizeof(meta), "%s", T(S_MP_ACC_ALWAYS));
      else snprintf(meta, sizeof(meta), T(S_MP_ACC_FMT), (unsigned)m.acc);
      if (m.prio != 0) {
        char pr[16];
        snprintf(pr, sizeof(pr), T(S_MP_PRIO_FMT), (int)m.prio);
        strncat(meta, "  ", sizeof(meta) - strlen(meta) - 1);
        strncat(meta, pr, sizeof(meta) - strlen(meta) - 1);
      }
      int x3 = MP_CARD_X + 10;
      gfx->setTextColor(UI_HINT);
      setCur(x3, y + 47);
      printT(meta);

      const StrId fx = battlePickEffectStr(it.move);
      if (fx != STR_COUNT) {
        x3 += textW(meta, 1) + 10;
        gfx->setTextColor(locked ? UI_HINT : UI_INK);
        setCur(x3, y + 47);
        printT(T(fx));
      }
    }
  }

  // Barra de rolagem vertical quando ha mais itens que a area visivel
  const int maxS = mpMaxScroll();
  if (maxS > 0) {
    const int trackX = SCR_W - 10, trackY = MP_LIST_Y + 4, trackH = (MP_LIST_B - MP_LIST_Y) - 8;
    const int totalH = mpList.count * MP_STEP - MP_CARD_GAP;
    int thumbH = trackH * (MP_LIST_B - MP_LIST_Y) / totalH;
    if (thumbH < 24) thumbH = 24;
    const int thumbY = trackY + (trackH - thumbH) * mpScroll / maxS;
    gfx->fillRoundRect(trackX, trackY, 4, trackH, 2, UI_TRACK);
    gfx->fillRoundRect(trackX, thumbY, 4, thumbH, 2, UI_HINT);
  }

  // Mascara limpa para cabecalho e rodape (evita vazamento de cartoes ao rolar)
  gfx->fillRect(0, 0, SCR_W, MP_LIST_Y, UI_BG_DAY);
  gfx->fillRect(0, MP_LIST_B, SCR_W, SCR_H - MP_LIST_B, UI_BG_DAY);
  gfx->drawFastHLine(UI_M, MP_LIST_Y - 2, UI_TEXT_W, UI_TRACK);
  gfx->drawFastHLine(UI_M, MP_LIST_B, UI_TEXT_W, UI_TRACK);

  // Cabecalho: seta voltar + titulo + nome/nivel/slot
  setSize(3);
  gfx->setTextColor(UI_HINT);
  setCur(UI_M, 14);
  printT("<");
  gfx->setTextColor(UI_INK);
  setCur(centerX(T(S_MP_TITLE), 3), 14);
  printT(T(S_MP_TITLE));

  char sub[64];
  snprintf(sub, sizeof(sub), T(S_MP_SUB_FMT), mpOwnerName, (unsigned)mpLevel, mpSlot + 1);
  setSize(1);
  gfx->setTextColor(UI_HINT);
  setCur(centerX(sub, 1), 44);
  printT(sub);

  // Rodape: dica de voltar sem alterar
  setSize(2);
  gfx->setTextColor(UI_HINT);
  setCur(centerX(T(S_SWIPE_R_BACK), 2), MP_LIST_B + 10);
  printT(T(S_SWIPE_R_BACK));

  drawToast();
  gfx->flush();
}
