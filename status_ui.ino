// Pantalla de estado y habilidades (docs/battle/STATUS.md): nivel, tipos, los 6 atributos de lucha,
// genes, entrenamiento, vinculo, los 4 golpes y la pasiva en uso, que se cambian tocando su casilla o su fila.
// Es la pagina 1 de la ficha del compañero y lo primero que sale al tocar uno de la granja.
// La logica (opciones, validacion, cuentas) esta en skills.h y se prueba en el PC.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

#define ST_ROW_W UI_TEXT_W
#define ST_ROW_H 46
#define ST_MV_Y 212      // 7.5: los 4 golpes, en 2 x 2
#define ST_MV_H 36
#define ST_MV_GAP 4
#define ST_MV_W ((ST_ROW_W - ST_MV_GAP) / 2)
#define ST_PAS_Y 292
#define ST_DISC_Y 340
#define ST_DISC_W 230
#define ST_DISC_H 28
#define ST_BTN_Y 392     // 8.17: botones de abajo (CUIDAR / ITEM), debajo de los puntos de pagina de la ficha
#define ST_BTN_H 48
#define ST_BTN_W 212     // dos botones en la granja; en la ficha del compañero, ITEM solo y centrado
#define ST_BTN_GAP 8
#define ST_HELD_Y 158    // 7.10: el objeto que lleva (nombre y lo que hace, en una linea pequena entre los atributos y los genes)

static bool statusDiscReady(const StatusView &v) { return v.editable && !v.disc && pet.bag[ITEM_ABILITY_DISC] > 0; }

static void statusRow(int y, const char *label, uint8_t eff, uint8_t nOpt, bool editable) {
  gfx->fillRoundRect(UI_M, y, ST_ROW_W, ST_ROW_H, 10, UI_WHITE);
  gfx->drawRoundRect(UI_M, y, ST_ROW_W, ST_ROW_H, 10, UI_TRACK);
  setSize(2);
  gfx->setTextColor(UI_HINT);
  setCur(UI_M + 12, y + 8);
  printT(label);
  const char *name = eff == EFF_NONE ? T(S_SK_NONE) : T((StrId)(S_REPLAY_HELPING_HAND + eff));
  gfx->setTextColor(eff == EFF_NONE ? UI_HINT : UI_INK);
  setCur(UI_M + 12 + textW(label, 2) + 14, y + 8);
  printT(name);
  if (eff != EFF_NONE) {
    gfx->setTextColor(UI_INK);
    setCur(UI_M + 12, y + 30);
    printT(T((StrId)(S_SK_FX0 + eff)));
  }
  if (editable && nOpt > 1) {  // hay mas opciones: una flecha a la derecha
    const int ax = UI_M + ST_ROW_W - 22, ay = y + 14;
    gfx->fillTriangle(ax, ay, ax, ay + 18, ax + 11, ay + 9, UI_BAR_OK);
  }
}

static const char *statusMoveName(BMoveId idx) { return gLang == LANG_PT ? BMOVE_NAME_PT[idx] : BMOVE_NAME_EN[idx]; }

// una casilla de golpe: nombre, y debajo su tipo y poder (o solo el tipo si es de estado); vacia = guion
static void statusMoveCell(int x, int y, BMoveId idx, bool editable, bool isNew = false) {
  gfx->fillRoundRect(x, y, ST_MV_W, ST_MV_H, 8, UI_WHITE);
  gfx->drawRoundRect(x, y, ST_MV_W, ST_MV_H, 8, UI_TRACK);
  if (idx >= BMOVE_COUNT) {
    setSize(2);
    gfx->setTextColor(UI_HINT);
    setCur(x + 10, y + 10);
    printT("-");
    if (editable) gfx->fillTriangle(x + ST_MV_W - 14, y + 11, x + ST_MV_W - 14, y + 23, x + ST_MV_W - 6, y + 17, UI_BAR_OK);
    return;
  }
  const BMove &m = BMOVES[idx];
  const char *name = statusMoveName(idx);
  const int ns = textW(name, 2) <= ST_MV_W - 28 ? 2 : 1;
  setSize(ns);
  gfx->setTextColor(UI_INK);
  setCur(x + 8, y + (ns == 2 ? 2 : 5));
  printT(name);
  char l[24];
  if (m.power) snprintf(l, sizeof(l), "%s %u", T((StrId)(S_TY_NORMAL + m.type)), (unsigned)m.power);
  else snprintf(l, sizeof(l), "%s", T((StrId)(S_TY_NORMAL + m.type)));
  // 8.18: tipo y poder a tamano 2 (con el nombre a 2 la casilla de 36 px los lleva en dos lineas de 14); si el nombre
  // va a 1 (largo), queda mas sitio abajo y el poder sigue a 2
  setSize(2);
  gfx->setTextColor(TYPE_COL[m.type]);
  setCur(x + 8, y + 18);
  printT(l);
  if (isNew && textW(l, 2) + 8 + textW(T(S_MOVE_NEW_TAG), 2) + 8 <= ST_MV_W) {  // 8.8: golpe aprendido en una subida de esta sesion
    gfx->setTextColor(UI_BAR_OK);
    setCur(x + ST_MV_W - 8 - textW(T(S_MOVE_NEW_TAG), 2), y + 18);
    printT(T(S_MOVE_NEW_TAG));
  }
  if (editable) gfx->fillTriangle(x + ST_MV_W - 14, y + 11, x + ST_MV_W - 14, y + 23, x + ST_MV_W - 6, y + 17, UI_BAR_OK);
}

// a la derecha de x0: etiqueta (hint) y valor
static void statusCell(int x0, int y, StrId label, unsigned value) {
  setSize(2);  // 8.18: numeros siempre a tamano 2 (antes heredaban el 1 de la naturaleza)
  char n[8];
  snprintf(n, sizeof(n), "%u", value);
  gfx->setTextColor(UI_HINT);
  setCur(x0, y);
  printT(T(label));
  gfx->setTextColor(UI_INK);
  setCur(x0 + 84, y);
  printT(n);
}

static void renderStatusView(const StatusView &v) {
  const uint16_t dex = v.a.dex;
  char head[64];
  snprintf(head, sizeof(head), T(S_NAME_FMT), v.shiny ? "*" : "", v.name, (unsigned)v.level);
  gfx->setTextColor(DEX_TBL[dex].accent);
  setSize(3);
  const int hts = textW(head, 3) <= UI_TEXT_W ? 3 : 2;
  setSize(hts);
  setCur(centerX(head, hts), hts == 3 ? 16 : 22);
  printT(head);

  // tipos
  setSize(2);
  const uint8_t t1 = battleType1(dex), t2 = battleType2(dex);
  const char *n1 = T((StrId)(S_TY_NORMAL + t1));
  const char *n2 = t2 == BATTLE_TYPE_NONE ? "" : T((StrId)(S_TY_NORMAL + t2));
  const int w2 = t2 == BATTLE_TYPE_NONE ? 0 : textW(n2, 2) + 16;
  int x = CX - (textW(n1, 2) + w2) / 2;
  gfx->setTextColor(TYPE_COL[t1]);
  setCur(x, 54);
  printT(n1);
  if (t2 != BATTLE_TYPE_NONE) {
    gfx->setTextColor(TYPE_COL[t2]);
    setCur(x + textW(n1, 2) + 16, 54);
    printT(n2);
  }

  // naturaleza real (nature.h): nombre y atributo que sube / baja
  if (v.a.nat >= 1 && v.a.nat <= NATURE_COUNT) {
    char nt[40];
    if (natureNeutral(v.a.nat)) snprintf(nt, sizeof(nt), "%s", natureName(v.a.nat));
    else snprintf(nt, sizeof(nt), "%s +%s -%s", natureName(v.a.nat), natureUpTag(v.a.nat), natureDownTag(v.a.nat));
    const int nts = textW(nt, 2) <= UI_TEXT_W ? 2 : 1;  // 8.18: a 2 si cabe
    setSize(nts);
    gfx->setTextColor(UI_HINT);
    setCur(centerX(nt, nts), nts == 2 ? 70 : 73);
    printT(nt);
  }

  // los 6 atributos de lucha (la misma cuenta que la luchas)
  const SkillStats s = skillStats(v.a, v.level);
  statusCell(40, 88, S_SK_HP, s.hp);
  statusCell(250, 88, S_SK_ATK, s.atk);
  statusCell(40, 114, S_SK_DEF, s.def);
  statusCell(250, 114, S_SK_SPA, s.spa);
  statusCell(40, 140, S_SK_SPD, s.spd);
  statusCell(250, 140, S_SK_SPE, s.spe);

  // objeto que lleva (si lleva): "Leva Placa de Fogo: +20% nos golpes de Fogo", en pequeno
  const uint8_t held = heldSane(v.a.held);
  if (held) {
    setSize(1);
    const char *lab = T(S_HELD_LABEL), *nm = T(ITEM_NAME[heldBagItem(held)]), *fx = T((StrId)(S_HELD_FX_POWER + held - 1));
    const int w = textW(lab, 1) + 6 + textW(nm, 1) + 6 + textW(fx, 1);
    int hx = CX - w / 2;
    gfx->setTextColor(UI_HINT);
    setCur(hx, ST_HELD_Y);
    printT(lab);
    hx += textW(lab, 1) + 6;
    gfx->setTextColor(UI_INK);
    setCur(hx, ST_HELD_Y);
    printT(nm);
    hx += textW(nm, 1) + 6;
    gfx->setTextColor(UI_HINT);
    setCur(hx, ST_HELD_Y);
    printT(fx);
  }
  if (v.a.col) {  // 9.B: el bonus de coleccion de este bicho, en la misma linea del objeto (o sola si no lleva)
    char cb[8], ct[32];
    snprintf(cb, sizeof(cb), "%u.%u", v.a.col / 10, v.a.col % 10);
    snprintf(ct, sizeof(ct), T(S_COL_TAG_FMT), cb);
    setSize(1);
    gfx->setTextColor(UI_BAR_OK);
    if (!held) {
      setCur(centerX(ct, 1), ST_HELD_Y);
      printT(ct);
    } else {  // con objeto: en la esquina de arriba a la izquierda, junto al nombre (no hay hueco en su linea)
      setCur(UI_M, 40);
      printT(ct);
    }
  }
  setSize(2);

  // genes, vinculo y entrenamiento
  char l[64];
  snprintf(l, sizeof(l), T(S_SK_GENES_FMT), v.a.geneAtk, v.a.geneDef, v.a.geneSpe);
  char b[24];
  snprintf(b, sizeof(b), "  %s %u", T(S_VIN), v.bond);
  strncat(l, b, sizeof(l) - strlen(l) - 1);
  gfx->setTextColor(UI_INK);
  setCur(centerX(l, 2), 170);
  printT(l);
  snprintf(l, sizeof(l), T(S_TRAIN_FMT), v.a.trAtk, v.a.trDef, v.a.trSpe);
  setCur(centerX(l, 2), 194);
  printT(l);

  // los 4 golpes y la pasiva en uso
  for (int k = 0; k < 4; ++k)
    statusMoveCell(UI_M + (k % 2) * (ST_MV_W + ST_MV_GAP), ST_MV_Y + (k / 2) * (ST_MV_H + ST_MV_GAP), v.mv[k], v.editable, battleIsNewMove(dex, v.mv[k]));
  uint8_t opt[SKILL_OPT_MAX];
  const uint8_t nPas = skillPassiveOptions(dex, v.disc, opt);
  statusRow(ST_PAS_Y, T(S_SK_PASSIVE), skillResolvePassive(dex, v.passiveSel, v.disc), nPas, v.editable);

  // disco: boton si hay uno en la mochila; si ya se uso, el aviso; si no, la ayuda
  setSize(2);
  if (statusDiscReady(v)) {
    const int bx = CX - ST_DISC_W / 2;
    gfx->fillRoundRect(bx, ST_DISC_Y, ST_DISC_W, ST_DISC_H, 10, UI_BAR_WARN);
    gfx->drawRoundRect(bx, ST_DISC_Y, ST_DISC_W, ST_DISC_H, 10, UI_INK);
    gfx->setTextColor(UI_INK);
    setCur(centerX(T(S_SK_DISC_BTN), 2), ST_DISC_Y + 7);
    printT(T(S_SK_DISC_BTN));
  } else {
    const char *m = v.disc ? T(S_SK_DISC_ON) : (v.editable ? T(S_SK_TAP) : "");
    gfx->setTextColor(v.disc ? UI_BAR_OK : UI_HINT);
    setCur(centerX(m, 2), ST_DISC_Y + 7);
    printT(m);
  }

}

// 4..7 = casilla del golpe 0..3, 2 = fila de la pasiva, 3 = boton del disco, 0 = otro sitio
static int statusHit(const StatusView &v, int x, int y) {
  if (!v.editable) return 0;
  if (x >= UI_M && x < UI_M + ST_ROW_W) {
    for (int k = 0; k < 4; ++k) {
      const int cx = UI_M + (k % 2) * (ST_MV_W + ST_MV_GAP), cy = ST_MV_Y + (k / 2) * (ST_MV_H + ST_MV_GAP);
      if (x >= cx && x < cx + ST_MV_W && y >= cy && y < cy + ST_MV_H) return 4 + k;
    }
    if (y >= ST_PAS_Y && y < ST_PAS_Y + ST_ROW_H) return 2;
  }
  if (statusDiscReady(v) && abs(x - CX) <= ST_DISC_W / 2 && y >= ST_DISC_Y && y < ST_DISC_Y + ST_DISC_H) return 3;
  return 0;
}

// ---------- el compañero: pagina 1 de la ficha ----------

static StatusView statusOfPet() {
  StatusView v = {};
  static char nb[40];
  v.a = athleteOf(pet.speciesId);
  v.a.col = collectionTenths(pet.speciesId);  // 9.B
  v.a.geneAtk = pet.geneAtk; v.a.geneDef = pet.geneDef; v.a.geneSpe = pet.geneSpe;
  v.a.trAtk = pet.trAtk; v.a.trDef = pet.trDef; v.a.trSpe = pet.trSpe;
  v.a.geneHp = pet.geneHp; v.a.geneSpA = pet.geneSpA; v.a.geneSpD = pet.geneSpD;
  v.a.trHp = pet.trHp; v.a.trSpA = pet.trSpA; v.a.trSpD = pet.trSpD;
  v.a.nat = pet.natReal;
  v.a.held = pet.heldItem;
  v.a.mega = pet.isMega();
  v.level = pet.level();
  v.bond = pet.bond;
  v.supportSel = pet.supportSel;
  v.passiveSel = pet.passiveSel;
  v.disc = pet.skillDisc;
  v.a.supportSel = skillAthleteSel(pet.speciesId, pet.supportSel, pet.skillDisc, false);
  battleResolveMoves(pet.speciesId, v.level, pet.moves, v.a.supportSel, v.mv, pet.eggMove);
  v.shiny = pet.shiny;
  v.editable = true;
  v.name = petName(nb, sizeof(nb));
  return v;
}

// boton ITEM (8.17): abre la Bolsa ya con este blanco. x, w: su sitio
static void statusItemButton(int x, int y, int w) {
  gfx->fillRoundRect(x, y, w, ST_BTN_H, 12, UI_BAR_OK);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(x + (w - textW(T(S_BAG_ITEM_BTN), 2)) / 2, y + 16);
  printT(T(S_BAG_ITEM_BTN));
}
#define ST_ITEM_PET_X (CX - ST_BTN_W / 2)
#define ST_ITEM_PET_Y 424  // la ficha del compañero dibuja "tap: back" sobre y 405: el boton va debajo

void renderCardStats() {
  renderStatusView(statusOfPet());
  statusItemButton(ST_ITEM_PET_X, ST_ITEM_PET_Y, ST_BTN_W);
}

// toque en la pagina 1 de la ficha: true si era una fila o el boton (si no, la ficha se cierra)
bool statusCardTap(int x, int y) {
  if (x >= ST_ITEM_PET_X && x < ST_ITEM_PET_X + ST_BTN_W && y >= ST_ITEM_PET_Y && y < ST_ITEM_PET_Y + ST_BTN_H) {
    sfxPlay(SFX_TAP);
    openBagForPartner();  // 8.17: la Bolsa con el compañero como blanco
    return true;
  }
  const StatusView v = statusOfPet();
  const int hit = statusHit(v, x, y);
  if (!hit) return false;
  if (hit == 3) {
    pet.skillDisc = true;
    pet.bag[ITEM_ABILITY_DISC]--;
    toast(T(S_SK_DISC_USED));
    sfxPlay(SFX_MEDAL);
  } else if (hit >= 4) {  // un golpe: el siguiente de los aprendidos (se guarda el conjunto ya resuelto)
    BMoveId cur[4];
    memcpy(cur, v.mv, sizeof(cur));
    cur[hit - 4] = battleNextMove(pet.speciesId, v.level, cur, hit - 4, v.a.supportSel, pet.eggMove);
    battleEncodeMoves(cur, pet.moves);
    sfxPlay(SFX_TAP);
  } else {
    pet.passiveSel = skillNextSel(pet.speciesId, pet.passiveSel, pet.skillDisc, true);
    sfxPlay(SFX_TAP);
  }
  pet.markDirty();
  return true;
}

// ---------- uno de la granja: lo primero que sale al tocarlo en la rejilla ----------

#define ST_CARE_Y ST_BTN_Y
#define ST_CARE_W ST_BTN_W
#define ST_CARE_H ST_BTN_H
#define ST_CARE_X UI_M                                // CUIDAR a la izquierda, ITEM a la derecha
#define ST_ITEM_FARM_X (UI_M + ST_BTN_W + ST_BTN_GAP)

static StatusView statusOfFarm() {
  const FarmEntry &e = farmAt(farmDetail);
  StatusView v = {};
  v.a = athleteOf(e.speciesId);
  v.a.col = collectionTenths(e.speciesId);  // 9.B
  v.level = farmLevel(e, pet.lastSeenEpoch);
  v.shiny = e.shiny;
  v.name = e.nick[0] ? e.nick : dexName(e.speciesId);
  v.editable = farmRecOk;
  v.a.geneAtk = v.a.geneDef = v.a.geneSpe = 100;
  if (farmRecOk) {
    v.a.geneAtk = farmRec.geneAtk; v.a.geneDef = farmRec.geneDef; v.a.geneSpe = farmRec.geneSpe;
    v.a.trAtk = farmRec.trAtk; v.a.trDef = farmRec.trDef; v.a.trSpe = farmRec.trSpe;
    v.a.geneHp = farmRec.geneHp; v.a.geneSpA = farmRec.geneSpA; v.a.geneSpD = farmRec.geneSpD;
    v.a.trHp = farmRec.trHp; v.a.trSpA = farmRec.trSpA; v.a.trSpD = farmRec.trSpD;
    v.a.nat = farmRec.natReal;
    v.a.held = farmRec.heldItem;
    v.a.mega = farmRecMega();
    v.bond = farmRec.bond;
    v.supportSel = farmRec.supportSel;
    v.passiveSel = farmRec.passiveSel;
    v.disc = farmRec.skillDisc;
    v.a.supportSel = skillAthleteSel(e.speciesId, farmRec.supportSel, farmRec.skillDisc, false);
    battleResolveMoves(e.speciesId, v.level, farmRec.moves, v.a.supportSel, v.mv, farmRec.eggMove);
  } else {
    for (int k = 0; k < 4; ++k) v.mv[k] = BATTLE_MOVE_STD;
  }
  return v;
}

void renderFarmStatus() {
  uiBg(UI_BG_DAY);
  renderStatusView(statusOfFarm());
  gfx->fillRoundRect(ST_CARE_X, ST_CARE_Y, ST_CARE_W, ST_CARE_H, 12, UI_BAR_OK);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(ST_CARE_X + (ST_CARE_W - textW(T(S_SK_CARE), 2)) / 2, ST_CARE_Y + 16);
  printT(T(S_SK_CARE));
  if (farmRecOk) statusItemButton(ST_ITEM_FARM_X, ST_BTN_Y, ST_BTN_W);
  farmDetailEvoDraw();  // 8.22: icono de evolucion
  drawToast();
  gfx->flush();
}

// toque en la pantalla de estado de la granja: true si lo uso (fila, disco o boton de cuidar)
bool statusFarmTap(int x, int y) {
  if (farmDetail < 0 || farmDetail >= farmCount()) return false;
  if (x >= ST_CARE_X && x < ST_CARE_X + ST_CARE_W && y >= ST_CARE_Y && y < ST_CARE_Y + ST_CARE_H) {
    farmCare = true;  // el detalle de siempre: frutas, favorito y sacarlo
    return true;
  }
  if (farmRecOk && x >= ST_ITEM_FARM_X && x < ST_ITEM_FARM_X + ST_BTN_W && y >= ST_BTN_Y && y < ST_BTN_Y + ST_BTN_H) {
    sfxPlay(SFX_TAP);
    openBagForFarm(farmDetail);  // 8.17: la Bolsa con este de la granja como blanco
    return true;
  }
  const StatusView v = statusOfFarm();
  const int hit = statusHit(v, x, y);
  if (!hit) return false;
  PetRec r;
  const int16_t dex = farmAt(farmDetail).speciesId;
  if (!farmPeek(dex, r)) return true;
  if (hit == 3) {
    r.skillDisc = 1;  // primero la ficha y luego la mochila: si falla, no se gasta el disco
    if (!farmPut(pet, r)) { toast(T(S_NEED_SD)); return true; }
    pet.bag[ITEM_ABILITY_DISC]--;
    toast(T(S_SK_DISC_USED));
    sfxPlay(SFX_MEDAL);
  } else {
    if (hit >= 4) {
      BMoveId cur[4];
      memcpy(cur, v.mv, sizeof(cur));
      cur[hit - 4] = battleNextMove(dex, v.level, cur, hit - 4, v.a.supportSel, r.eggMove);
      battleEncodeMoves(cur, r.moves);
    } else {
      r.passiveSel = skillNextSel(dex, r.passiveSel, r.skillDisc, true);
    }
    if (!farmPut(pet, r)) { toast(T(S_NEED_SD)); return true; }
    sfxPlay(SFX_TAP);
  }
  farmRec = r;
  pet.markDirty();
  return true;
}
