// render(): elige la pantalla y la dibuja; cabecera, ceremonias y botones.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

// Dibuja un frame y devuelve true si lo ha volcado al panel.
bool render() {
  // repouso visual (PET_ONLY): fundo preto e so o Pokemon ativo
  if (!pet.awaitingStarter() && !wifiPortalActive() && restActive(powerCtx(millis()))) {
    screenKeyValid = false;
    renderRest();
    return true;
  }
  // enchufado y sin tocar: reloj de espera (antes que nada: no es una pantalla "quieta")
  if (!pet.awaitingStarter() && !wifiPortalActive() && standbyClock(powerCtx(millis()))) {
    screenKeyValid = false;
    renderStandby();
    return true;
  }
  if (staticScreen()) {
    uint32_t k = screenKey();
    if (screenKeyValid && k == lastScreenKey) return false;
    lastScreenKey = k;
    screenKeyValid = true;
  } else {
    screenKeyValid = false;
  }
  if (pet.awaitingStarter()) {  // primera partida: elegir inicial (prioridad total)
    renderStarterSelect();
    return true;
  }
  if (evoSceneOn) {  // 8.21: la escena de evolucion tapa todo
    renderEvoScene();
    return true;
  }
  if (wifiPortalActive()) {
    renderWifiPortal();
    return true;
  }
  if (bagOpen) {  // 8.17: la Bolsa va encima de la tienda y de las fichas
    renderBag();
    return true;
  }
  if (movePickOpen) {  // F10-D.3: Escolher golpe (ficha do parceiro ou da fazenda)
    renderMovePick();
    return true;
  }
  if (shopOpen) {
    renderShop();
    return true;
  }
  if (farmOpen) {
    renderFarm();
    return true;
  }
  if (gymsOpen) {
    renderGyms();
    return true;
  }
  if (funOpen) {
    renderFun();
    return true;
  }
  if (hubOpen) {
    renderHub();
    return true;
  }
  if (galleryOpen) {
    renderGallery();
    return true;
  }
  if (kbOpen) {
    renderKeyboard();
    return true;
  }
  if (clockOpen) {
    if (restOpen) restSettingsRender();
    else if (statsOpen) renderStats();
    else renderClock();
    return true;
  }
  if (cardOpen) {
    renderCard();
    return true;
  }
  gWxView = weatherNow();
  if (gWxForce >= 0) {
    gWxView.valid = true;
    gWxView.kind = (uint8_t)gWxForce;
  }
  int mod = pet.lastSeenEpoch ? (int)((pet.lastSeenEpoch / 60) % 1440) : 13 * 60;
  gPhase = gPhaseForce >= 0 ? (uint8_t)gPhaseForce : dayPhase(mod, gWxView.sunriseMin, gWxView.sunsetMin);
  gNight = pet.sleeping || gPhase == PH_NIGHT;
  gHoliday = todayHoliday();
  // drawScene cubre toda la pantalla: sin fillScreen(NEGRO) previo para
  // que un flush DMA solapado nunca capture negro a medias (anti-parpadeo)
  drawBackground();
  drawWeather(millis());
  drawSeason(millis());
  if (!pet.ceremony) drawHoliday(millis());

  if (pet.ceremony) {
    const DexEntry &d = DEX_TBL[pet.speciesId];
    const char *msg = (pet.ceremony == CER_FAREWELL) ? T(S_FAREWELL)
                      : (pet.ceremony == CER_RUNAWAY) ? T(S_RUNAWAY)
                      : (pet.ceremony == CER_COLLECT) ? T(S_TO_FARM)
                                                      : T(S_GOODBYE);
    drawHeader(dexName(pet.speciesId), d.accent, msg);
    drawCeremony();
    gfx->flush();
    return true;
  }

  if (pet.vacant) {
    drawHeader(T(S_NO_PARTNER), inkColor(), T(S_PICK_EGG));
    drawVacant();
  } else if (pet.isEgg()) {
    drawHeader(T(S_EGG_HDR), inkColor(), eggMsg());
    int s = 5, x = CX - 16 * s, y = PET_CY - 16 * s;
    drawMap(SPR_EGG, SPRITE_H, x, y, s, false);
    if (pet.eggCracks() >= 1)
      for (auto &c : CRACK1) gfx->fillRect(x + c[0] * s, y + c[1] * s, s, s, INK_K);
    if (pet.eggCracks() >= 2)
      for (auto &c : CRACK2) gfx->fillRect(x + c[0] * s, y + c[1] * s, s, s, INK_K);
    if (pet.eggRarity() >= R_RARO) {
      const char *rar = (pet.eggRarity() == R_LEGENDARIO) ? T(S_EGG_LEGEND) : T(S_EGG_RARE);
      gfx->setTextColor(pet.eggRarity() == R_LEGENDARIO ? UI_BAR_WARN : 0x4C98);
      setSize(2);
      setCur(centerX(rar, 2), 316);
      printT(rar);
    }
    char reg[24];
    snprintf(reg, sizeof(reg), T(S_POKEDEX_FMT), pet.registeredCount());
    gfx->fillRect(0, 312, SCR_W, SCR_H - 312, gNight ? UI_BG_NIGHT : UI_BG_DAY);
    gfx->setTextColor(inkColor());
    setSize(2);
    setCur(centerX(reg, 2), 348);
    printT(reg);
    // 8.22: la Bolsa tambien con el companero aun huevo (para los objetos de la granja y los huevos)
    gfx->fillRoundRect(CX - BTN_HALF, EGG_BAG_Y - BTN_HALF, 2 * BTN_HALF, 2 * BTN_HALF, 14, UI_WHITE);
    gfx->drawRoundRect(CX - BTN_HALF, EGG_BAG_Y - BTN_HALF, 2 * BTN_HALF, 2 * BTN_HALF, 14, inkColor());
    drawBagIcon(CX, EGG_BAG_Y);
  } else {
    const DexEntry &d = DEX_TBL[pet.speciesId];
    char name[48], nb[40];
    snprintf(name, sizeof(name), T(S_NAME_FMT), pet.shiny ? "*" : "", petName(nb, sizeof(nb)), pet.level());
    drawHeader(name, gNight ? UI_INK_NIGHT : d.accent, statusMsg());
    drawGrassPrize();  // detras del bicho
    drawVisitor(millis());
    if (pet.questAway()) drawAwaySign();  // de expedicion (fun.ino)
    else drawPet();
    drawBath();
    drawPoops();
    // panel inferior: base limpia para barras y botones sobre el paisaje
    gfx->fillRect(0, 312, SCR_W, SCR_H - 312, gNight ? UI_BG_NIGHT : UI_BG_DAY);
    drawBars();
    drawButtons();
    drawCelebration();
    if (pet.questAway()) {}                                // de expedicion: nada que decidirle
    else if (pet.wantEvolveButton()) drawEvolveIcon();     // 8.21: icono junto al bicho (lo toca el dueño)
    else if (pet.canRunawayNow()) drawRunawayButton();     // CTA sombrio: escapada (abandono)
    else if (pet.wantFarewellButton()) drawFarewellButton();  // CTA dorado: despedida
  }

  if (pet.sleeping && !pet.questAway()) {
    gfx->setTextColor(UI_INK_NIGHT);
    setSize(3);
    setCur(320, 130);
    printT("Zz");
  }
  if (pet.sick && !pet.isEgg() && !pet.ceremony) drawMap(SPR_ICON_PILL, 16, 112, 118, 2, false);

  // pulsacion larga en curso: anillo que se llena hasta los 3 s
  if (wasPressed && holdOnPet() && millis() - tStart > 500) {
    float f = (millis() - tStart - 500) / 2500.0f;
    int n = f >= 1.0f ? 24 : (int)(24 * f);
    for (int i = 0; i < n; i++) {
      float a = -PI / 2 + i * (2 * PI / 24);
      gfx->fillCircle(tX0 + (int)(36 * cosf(a)), tY0 + (int)(36 * sinf(a)), 4, inkColor());
    }
  }

  // selector de comida
  if (feedMenuUntil) {
    if (!timeLeft(feedMenuUntil)) {
      feedMenuUntil = 0;
    } else {
      gfx->fillRoundRect(FEED_X, FEED_Y, 3 * FEED_CELL, FEED_H, 14, UI_WHITE);
      gfx->drawRoundRect(FEED_X, FEED_Y, 3 * FEED_CELL, FEED_H, 14, inkColor());
      const char *const *items[3] = { SPR_ICON_FOOD, SPR_ICON_CANDY, SPR_ICON_PILL };
      for (int i = 0; i < 3; i++) drawMap(items[i], 16, FEED_X + 9 + i * FEED_CELL, FEED_Y + 4, 3, false);
      gfx->setTextColor(UI_INK);
      setSize(2);
      // chuche y medicina: cuantas quedan en la mochila (la baya es gratis)
      for (int i = 1; i < 3; i++) {
        char n[8];
        snprintf(n, sizeof(n), "x%u", pet.bag[i == 1 ? ITEM_CANDY : ITEM_MEDICINE]);
        setCur(FEED_X + 33 + i * FEED_CELL - textW(n, 2) / 2, FEED_Y + 52);
        printT(n);
      }
      // encima: pescado y frutas del ocio, si hay
      uint8_t ex[5];
      int ne = feedExtras(ex);
      if (ne) {
        int x0 = CX - ne * FEED_CELL / 2;
        gfx->fillRoundRect(x0, FEED_Y2, ne * FEED_CELL, FEED_H, 14, UI_WHITE);
        gfx->drawRoundRect(x0, FEED_Y2, ne * FEED_CELL, FEED_H, 14, inkColor());
        for (int i = 0; i < ne; i++) {
          drawItemIcon(ex[i], x0 + 9 + i * FEED_CELL, FEED_Y2 + 2);
          char n[8];
          snprintf(n, sizeof(n), "x%u", pet.bag[ex[i]]);
          gfx->setTextColor(UI_INK);
          setSize(2);
          setCur(x0 + 33 + i * FEED_CELL - textW(n, 2) / 2, FEED_Y2 + 52);
          printT(n);
        }
      }
    }
  }

  // dialogo de pulsacion larga: RECOGER (granja) / SOLTAR
  if (actionUntil) {
    if (!timeLeft(actionUntil)) {
      actionUntil = 0;
    } else {
      gfx->fillRoundRect(UI_M, 168, UI_TEXT_W, 152, 16, UI_WHITE);
      gfx->drawRoundRect(UI_M, 168, UI_TEXT_W, 152, 16, UI_INK);
      const char *nm = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
      gfx->setTextColor(UI_INK);
      setSize(2);
      setCur(centerX(nm, 2), 196);
      printT(nm);
      gfx->fillRoundRect(ASK_YES_X, ASK_BTN_Y, ASK_BTN_W, ASK_BTN_H, 12, farmReady() ? UI_BAR_OK : UI_TRACK);
      gfx->setTextColor(farmReady() ? UI_WHITE : UI_HINT);
      setCur(ASK_YES_X + (ASK_BTN_W - textW(T(S_COLLECT), 2)) / 2, ASK_BTN_Y + 18);
      printT(T(S_COLLECT));
      gfx->setTextColor(UI_WHITE);
      gfx->fillRoundRect(ASK_NO_X, ASK_BTN_Y, ASK_BTN_W, ASK_BTN_H, 12, UI_BAR_BAD);
      setCur(ASK_NO_X + (ASK_BTN_W - textW(T(S_RELEASE), 2)) / 2, ASK_BTN_Y + 18);
      printT(T(S_RELEASE));
    }
  }

  // dialogo "soltar?" (confirmacion tras elegir SOLTAR)
  if (confirmUntil) {
    if (!timeLeft(confirmUntil)) {
      confirmUntil = 0;
    } else {
      gfx->fillRoundRect(UI_M, 168, UI_TEXT_W, 152, 16, UI_WHITE);
      gfx->drawRoundRect(UI_M, 168, UI_TEXT_W, 152, 16, UI_INK);
      // 48 y no 28: el buffer se dimensiono cuando toda cadena era de un byte
      // por caracter. Con una fila UTF-8, "%s 놓아줄까요?" mas el nombre pasa
      // de 28 y snprintf corta a mitad de una secuencia de 3 bytes, que la
      // fuente ya no sabe dibujar.
      char q[48];
      snprintf(q, sizeof(q), T(S_RELEASE_FMT), dexName(pet.speciesId));
      gfx->setTextColor(UI_INK);
      setSize(2);
      setCur(centerX(q, 2), 196);
      printT(q);
      gfx->fillRoundRect(ASK_YES_X, ASK_BTN_Y, ASK_BTN_W, ASK_BTN_H, 12, UI_BAR_OK);
      gfx->setTextColor(UI_WHITE);
      setCur(ASK_YES_X + (ASK_BTN_W - textW(T(S_YES), 2)) / 2, ASK_BTN_Y + 18);
      printT(T(S_YES));
      gfx->fillRoundRect(ASK_NO_X, ASK_BTN_Y, ASK_BTN_W, ASK_BTN_H, 12, UI_BAR_BAD);
      setCur(ASK_NO_X + (ASK_BTN_W - textW(T(S_NO), 2)) / 2, ASK_BTN_Y + 18);
      printT(T(S_NO));
    }
  }

  // dialogo de decision (evolucionar/mantener, despedirse/quedaros)
  if (choiceKind) {
    if (!timeLeft(choiceUntil)) choiceKind = 0;
    else drawChoiceDialog();
  }

  if (teamCelebVisible()) renderTeamCelebration();  // un recluta o el trio entra en la granja (team_ui.ino)
  else if (idleReportVisible()) renderIdleReport();  // relatorio de las luchas idle (idle_ui.ino)
  drawToast();
  gfx->flush();
  return true;
}

void drawBattery(int x, int y) {
  int pc = batPercent();
  if (pc < 0) return;  // sin bateria conectada
  int w = 24, h = 11;
  bool charging = batCharging();
  uint16_t col = charging ? UI_BAR_OK
                 : (pc >= 40) ? inkColor()
                 : (pc >= 15) ? UI_BAR_WARN
                              : UI_BAR_BAD;
  gfx->drawRoundRect(x, y, w, h, 2, col);
  gfx->fillRect(x + w, y + 3, 3, 5, col);  // borne
  if (charging) {
    // rayo de carga (zigzag) en vez de la barra de nivel
    uint16_t bolt = C565(0xff, 0xd9, 0x4a);
    int bx = x + w / 2;
    gfx->fillTriangle(bx + 3, y + 1, bx - 4, y + 6, bx + 1, y + 6, bolt);
    gfx->fillTriangle(bx - 1, y + 5, bx + 4, y + 5, bx - 3, y + 10, bolt);
  } else {
    int fw = (w - 4) * pc / 100;
    if (fw > 0) gfx->fillRect(x + 2, y + 2, fw, h - 4, col);
  }
}

// temperatura real arriba (x: donde empieza)
void drawTemp(int x, int y) {
  Weather w = weatherNow();
  if (!w.valid) return;
  char t[8];
  snprintf(t, sizeof(t), "%d", tempF ? w.tempF : w.tempC);
  setSize(2);
  gfx->setTextColor(inkColor());
  setCur(x, y);
  printT(t);
  gfx->drawCircle(x + textW(t, 2) + 4, y + 2, 2, inkColor());  // grado
}

// nombre del compañero: el apodo o el de su especie, con "MEGA ... X" si esta megaevolucionado
const char *petName(char *buf, size_t n) {
  const char *base = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  const MegaForm *m = pet.isMega() ? megaFor(pet.speciesId) : nullptr;
  if (!m) return base;
  char tag[4] = "";
  if (m->tag[0]) snprintf(tag, sizeof(tag), " %s", m->tag);
  snprintf(buf, n, T(S_MEGA_NAME_FMT), base, tag);
  return buf;
}

// trebol de la suerte del ajedrez (hoy se jugo; con el centro dorado si se gano)
static void drawClover(int cx, int cy, bool won) {
  for (int k = 0; k < 4; k++) gfx->fillCircle(cx + (k % 2 ? 4 : -4), cy + (k / 2 ? 4 : -4), 5, UI_BAR_OK);
  gfx->drawLine(cx + 2, cy + 2, cx + 8, cy + 11, C565(0x3c, 0x8a, 0x4c));
  gfx->fillCircle(cx, cy, 2, won ? UI_BAR_WARN : C565(0x3c, 0x8a, 0x4c));
}

// racha y temperatura a la izquierda, bateria y puntos a la derecha
static int drawStatusRow() {
  char rs[6] = "", ts[8] = "", ps[12];
  if (pet.streak >= 1 && !pet.isEgg()) snprintf(rs, sizeof(rs), "%u", pet.streak);
  Weather w = weatherNow();
  if (w.valid) snprintf(ts, sizeof(ts), "%d", tempF ? w.tempF : w.tempC);
  snprintf(ps, sizeof(ps), "%ld", (long)pet.points);
  setSize(2);
  int wr = rs[0] ? 18 + textW(rs, 2) : 0, wt = ts[0] ? textW(ts, 2) + 8 : 0;
  int wb = batPercent() >= 0 ? 27 : 0, wp = 18 + textW(ps, 2), gap = STATUS_GAP;
  int x = UI_M, y = STATUS_Y;
  if (wr) {
    gfx->fillTriangle(x + 8, y - 2, x + 1, y + 15, x + 15, y + 15, UI_BAR_BAD);
    gfx->fillTriangle(x + 8, y + 5, x + 4, y + 15, x + 12, y + 15, UI_BAR_WARN);
    gfx->setTextColor(inkColor());
    setCur(x + 18, y);
    printT(rs);
    x += wr + gap;
  }
  if (wt) {
    drawTemp(x, y);
  }
  int leftEnd = x + wt + (wt ? gap : 0);
  x = SCR_W - UI_M - wp;
  int rightStart = x - (wb ? wb + gap : 0);
  if (wb) drawBattery(rightStart, y + 2);
  drawPointsBadge(x, y);
  gPtsX0 = x;
  gPtsX1 = x + wp;
  return 2 * min(CX - leftEnd, rightStart - gap - CX);
}

// texto con un borde alrededor (para leerse encima del paisaje: luna, nubes, hojas que caen)
static void printOutlined(const char *s, int x, int y, uint16_t col, uint16_t borde, int g) {
  gfx->setTextColor(borde);
  for (int dy = -g; dy <= g; dy += g)
    for (int dx = -g; dx <= g; dx += g)
      if (dx || dy) {
        setCur(x + dx, y + dy);
        printT(s);
      }
  gfx->setTextColor(col);
  setCur(x, y);
  printT(s);
}

void drawHeader(const char *name, uint16_t nameColor, const char *msg) {
  int nameWidth = drawStatusRow();
  uint16_t borde = gNight ? UI_BG_NIGHT : UI_WHITE;
  setSize(3);
  int ts = textW(name, 3) + 4 <= nameWidth ? 3 : 2;
  setSize(ts);
  printOutlined(name, centerX(name, ts), ts == 3 ? 52 : 58, nameColor, borde, 2);
  setSize(2);
  printOutlined(msg, centerX(msg, 2), 90, inkColor(), borde, 1);
  uint8_t luck = pet.isEgg() ? LUCK_NONE : pet.luck();
  if (luck) drawClover(centerX(msg, 2) - (msg[0] ? 18 : 0), 98, luck == LUCK_WON);  // buena suerte hoy
}

// animacion de la ceremonia (10s): despedida = reverencia con corazones y se
// aleja caminando; escapada = se asusta y sale corriendo. Sustituye al idle.
void drawCeremony() {
  if (!pmd.loaded) { drawPet(); return; }  // respaldo si no hay sprite PMD
  uint32_t now = millis();
  float t = pet.ceremonyT();               // 0..1 a lo largo de los 10s
  bool panic = (pet.ceremony == CER_RUNAWAY);
  int x = CX, y = PET_GROUND;
  uint8_t act = PMD_IDLE;

  if (panic) {
    // final triste: penumbra azulada + lluvia
    for (int i = 0; i < 46; i++) {
      int rx = (i * 47 + now / 3) % SCR_W;
      int ry = (i * 91 + now / 2) % (SCR_H - 12);
      gfx->drawLine(rx, ry, max(0, rx - 3), ry + 12, C565(0x6a, 0x84, 0xb0));
    }
    bool fade = false;
    if (t < 0.30f) {                       // cabizbajo, temblando
      act = pmd.has(PMD_HURT) ? PMD_HURT : PMD_IDLE;
      x = CX + (int)(4 * sinf(now * 0.04f));
    } else {                               // se aleja despacio y se desvanece
      act = pmd.has(PMD_WALKL) ? PMD_WALKL : PMD_IDLE;
      x = CX - (int)(((t - 0.30f) / 0.70f) * (CX + 120));
      fade = (t > 0.6f) && ((now / 160) % 2 == 0);  // parpadea hacia la silueta
    }
    drawPmdAct(act, x, y, now, true, fade, 5);  // fade=silueta: se difumina al irse
    // lagrima cayendo del bicho
    if (t < 0.55f) {
      int ty = y - 150 + (int)((now / 6) % 40);
      gfx->fillRect(x + 6, ty, 3, 6, C565(0x9a, 0xc4, 0xe8));
    }
    return;
  }

  // despedida epica: halo dorado pulsante + chispas y corazones que ascienden
  int gcy = PET_GROUND - 96;
  for (int k = 0; k < 4; k++) {
    int r = 60 + k * 34 + (int)(10 * sinf(now * 0.02f));
    gfx->drawCircle(CX, gcy, r, C565(0xff, 0xdf, 0x8a));
  }
  for (int i = 0; i < 16; i++) {
    int px = (i * 71 + 28) % SCR_W;
    int py = 410 - (int)((now / 8 + i * 70) % 360);   // suben y reaparecen abajo
    if (py < 30) continue;
    if (i % 4 == 0) drawMap(SPR_HEART, 32, px - 8, py - 8, 1, false);  // corazoncito
    else gfx->fillRect(px, py, 4, 4, (i % 2) ? C565(0xff, 0xe7, 0x9f) : C565(0xff, 0x9a, 0xc0));
  }

  if (t < 0.45f) {                         // reverencia / pose de despedida
    act = pmd.has(PMD_POSE) ? PMD_POSE : (pmd.has(PMD_NOD) ? PMD_NOD : PMD_IDLE);
  } else {                                 // se aleja por la derecha
    act = pmd.has(PMD_WALKR) ? PMD_WALKR : PMD_IDLE;
    x = CX + (int)(((t - 0.45f) / 0.55f) * (CX + 140));
  }
  drawPmdAct(act, x, y, now, true, false, 5);
  if (pet.showHeart())                     // corazon grande siguiendo al bicho
    drawMap(SPR_HEART, 32, x + 50, y - 190, 2, false);
}

// dialogo de decision (2 botones apilados): evolucionar/mantener o despedirse/quedaros
void drawChoiceDialog() {
  const char *q, *o1, *o2;
  uint16_t c1, c2, t1, t2;
  if (choiceKind == 1) {  // evolucion
    q = T(S_EVO_Q); o1 = T(S_EVO_TAP); o2 = T(S_EVO_KEEP);
    c1 = UI_BAR_BAD; t1 = UI_WHITE; c2 = UI_TRACK; t2 = UI_INK;
  } else {                // despedida
    q = T(S_FAR_Q); o1 = T(S_FAR_GO); o2 = T(S_FAR_STAY);
    c1 = UI_BAR_WARN; t1 = UI_INK; c2 = UI_BAR_OK; t2 = UI_WHITE;
  }
  gfx->fillRoundRect(UI_M, 156, UI_TEXT_W, 188, 16, UI_WHITE);
  gfx->drawRoundRect(UI_M, 156, UI_TEXT_W, 188, 16, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(q, 2), 176);
  printT(q);
  gfx->fillRoundRect(CHOICE_X, CHOICE_Y1, CHOICE_W, CHOICE_H, 12, c1);  // boton accion
  gfx->setTextColor(t1);
  setCur(centerX(o1, 2), CHOICE_Y1 + 18);
  printT(o1);
  gfx->fillRoundRect(CHOICE_X, CHOICE_Y2, CHOICE_W, CHOICE_H, 12, c2);  // boton mantener/quedaros
  gfx->setTextColor(t2);
  setCur(centerX(o2, 2), CHOICE_Y2 + 18);
  printT(o2);
}

// 8.21: icono de "puede evolucionar": una insignia roja con flecha que late, junto al bicho (a su derecha; a la izquierda si
// esta pegado al borde). Un toque en ella abre la escena de evolucion (evo_scene.ino); ya no hay boton grande ni pregunta.
#define EVO_ICON_R 26
void evoIconPos(int &x, int &y) {
  x = (int)beh.x + 78;
  if (x > SCR_W - EVO_ICON_R - 8) x = (int)beh.x - 78;
  y = PET_GROUND - 150;
}
void drawEvolveIcon() {
  int x, y;
  evoIconPos(x, y);
  drawEvoIcon(x, y, EVO_ICON_R, millis());
}
// la insignia (la usan la principal y la granja): circulo rojo con borde blanco, flecha de la arte y destellos
void drawEvoIcon(int x, int y, int r, uint32_t now) {
  const int p = (int)(3 * sinf(now * 0.008f));  // late
  gfx->fillCircle(x, y, r + p, UI_BAR_BAD);
  gfx->drawCircle(x, y, r + p, UI_WHITE);
  gfx->drawCircle(x, y, r + p - 1, UI_WHITE);
  const int s = r >= 24 ? 3 : 2;
  artDraw(ART_ARROW[1], x - 6 * s, y - 6 * s, s);
  artDraw(ART_SPARK[(now / 160) % 4], x + r - 6, y - r - 6, 1);
}

// boton-CTA dorado de despedida: "<nombre> quiere decirte algo..."
void drawFarewellButton() {
  uint32_t now = millis();
  int p = (int)(4 * sinf(now * 0.005f));
  int x = FAR_BTN_X - p, y = FAR_BTN_Y - p, w = FAR_BTN_W + 2 * p, h = FAR_BTN_H + 2 * p;
  gfx->fillRoundRect(x, y, w, h, 16, UI_BAR_WARN);
  gfx->drawRoundRect(x, y, w, h, 16, UI_INK);
  char buf[52];
  const char *nm = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  snprintf(buf, sizeof(buf), T(S_FAREWELL_BTN), nm);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(buf, 2), y + h / 2 - 8);
  printT(buf);
}

// boton-CTA sombrio de escapada por abandono: "<nombre> se siente abandonado..."
// (final triste: azul-gris oscuro, latido lento y apagado)
void drawRunawayButton() {
  uint32_t now = millis();
  int p = (int)(3 * sinf(now * 0.003f));
  int x = FAR_BTN_X - p, y = FAR_BTN_Y - p, w = FAR_BTN_W + 2 * p, h = FAR_BTN_H + 2 * p;
  gfx->fillRoundRect(x, y, w, h, 16, C565(0x3a, 0x44, 0x5a));
  gfx->drawRoundRect(x, y, w, h, 16, C565(0x70, 0x80, 0x98));
  char buf[52];
  const char *nm = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  snprintf(buf, sizeof(buf), T(S_RUNAWAY_BTN), nm);
  gfx->setTextColor(C565(0xc8, 0xd2, 0xe0));
  setSize(2);
  setCur(centerX(buf, 2), y + h / 2 - 8);
  printT(buf);
}

// animacion epica de evolucion: halo radial + rayos giratorios + parpadeo del
// sprite acelerando + chispas que salen disparadas + fogonazo final
void drawEvolveFX(uint32_t now) {
  float t = pet.evolveT();          // 0..1
  int cx = CX, cy = PET_GROUND - 96;

  // halo radial que crece y pulsa
  int halo = 36 + (int)(t * 150) + (int)(8 * sinf(now * 0.02f));
  for (int k = 0; k < 4; k++) {
    int r = halo - k * 7;
    if (r > 0) gfx->drawCircle(cx, cy, r, UI_WHITE);
  }
  // rayos giratorios desde el centro del bicho
  float base = now * 0.004f;
  for (int i = 0; i < 12; i++) {
    float a = base + i * (float)(PI / 6);
    int len = 90 + (int)(70 * (0.5f + 0.5f * sinf(now * 0.012f + i)));
    gfx->drawLine(cx, cy, cx + (int)(cosf(a) * len), cy + (int)(sinf(a) * len), UI_WHITE);
  }
  // parpadeo entre la forma ANTERIOR y la NUEVA (siluetas), acelerando; al
  // final (t>0.9) se queda fija en la nueva para el fogonazo de revelado
  int period = 60 + (int)(220 * (1.0f - t));
  bool showOld = t < 0.9f && evoPmd.loaded && ((now / period) % 2) == 0;
  if (showOld) drawPmdActM(evoPmd, PMD_IDLE, cx, PET_GROUND, 0, true, true, 5);
  else drawPmdAct(PMD_IDLE, cx, PET_GROUND, 0, true, true, 5);
  // chispas que salen disparadas
  for (int i = 0; i < 10; i++) {
    float a = i * (float)(PI / 5) + t * 4.0f;
    int d = (int)((now / 14 + i * 33) % 200);
    int sx = cx + (int)(cosf(a) * d), sy = cy + (int)(sinf(a) * d);
    gfx->fillRect(sx - 2, sy - 2, 5, 5, (i & 1) ? C565(0xff, 0xe0, 0x70) : UI_WHITE);
  }
  // anillo de particulas (docs/arte/xp): cuadros 1..5 en bucle hasta el fogonazo
  if (t < 0.9f) artDraw(ART_RING[1 + (now / 140) % 5], cx - 144, cy - 144, 3);
  // fogonazo final antes de revelar la forma nueva
  if (t > 0.9f) gfx->fillCircle(cx, cy, (int)(300 * (t - 0.9f) / 0.1f), UI_WHITE);
  // claro creciente del arte (6 cuadros) sobre el fogonazo
  if (t > 0.78f) artDraw(ART_FLASH[min(5, (int)((t - 0.78f) / 0.22f * 6))], cx - 128, cy - 128, 4);
}

void drawPet() {
  if (pmd.loaded) {
    drawPetPMD();
    return;
  }
  if (mon.loaded) {
    drawPetSD();
    return;
  }
  int fi = flashIdxForDex(pet.speciesId);
  if (fi < 0) {
    // sin SD y sin sprite de flash: aviso claro de que faltan sprites
    gfx->setTextColor(inkColor());
    setSize(6);
    setCur(CX - 18, PET_CY - 80);
    printT("?");
    setSize(2);
    const char *l1 = T(S_NO_SPRITES);
    setCur(centerX(l1, 2), PET_CY - 4);
    printT(l1);
    const char *l2 = T(S_LOAD_SPRITES);
    setCur(centerX(l2, 2), PET_CY + 20);
    printT(l2);
    return;
  }
  const Species &sp = SPECIES[fi];
  int s = sp.scale;
  int x = CX - 16 * s;
  int y = PET_CY - 16 * s;

  // animacion de evolucion: alterna la silueta de la forma anterior y la nueva
  if (pet.evolving()) {
    bool flash = (millis() / 300) % 2;
    int16_t showDex = (flash && pet.prevSpeciesId >= 0) ? pet.prevSpeciesId : pet.speciesId;
    int sfi = flashIdxForDex(showDex);
    if (sfi >= 0) {
      const Species &show = SPECIES[sfi];
      drawMap(show.sprite, SPRITE_H, CX - 16 * show.scale, PET_CY - 16 * show.scale, show.scale, flash);
    }
    return;
  }

  PetMood m = pet.mood();
  if (m == MOOD_HAPPY && (millis() / 500) % 2) y -= 6;  // saltito

  drawMap(sp.sprite, SPRITE_H, x, y, s, false);

  // expresiones superpuestas usando las anclas de la especie
  bool blink = (millis() % 3500 < 300);
  if (m == MOOD_SLEEPING || blink) {
    overlayEye(sp, x, y, s, sp.eyeColL);
    overlayEye(sp, x, y, s, sp.eyeColR);
  }
  if (m == MOOD_EATING) overlayMouth(sp, x, y, s, true);
  else if (m == MOOD_SAD) overlayMouth(sp, x, y, s, false);

  if (pet.showHeart()) drawMap(SPR_HEART, 32, x + 20 * s, y - 2 * s, 2, false);
  if (timeLeft(dizzyUntil) && !pet.sleeping) drawDizzy(CX, y, millis());
}

// repouso visual (PET_ONLY): fundo preto e somente o Pokemon ativo com deslocamento anti-burn-in
void renderRest() {
  gfx->fillScreen(RGB565_BLACK);
  if (!pet.vacant && !pet.questAway()) {
    RestOffset off = restSpriteOffset(millis());
    if (pet.isEgg()) {
      int s = 5;
      drawMap(SPR_EGG, SPRITE_H, CX - 16 * s + off.dx, CY - 16 * s + off.dy, s, false);
    } else if (pmd.loaded) {
      uint8_t act = (pet.sleeping && pmd.has(PMD_SLEEP)) ? PMD_SLEEP : PMD_IDLE;
      drawPmdAct(act, CX + off.dx, PET_GROUND - 20 + off.dy, millis(), true, false, 5);
    } else if (mon.loaded) {
      int s = mon.scale, w = mon.w * s, h = mon.h * s;
      int x = CX - w / 2 + off.dx, y = CY - h / 2 + off.dy;
      uint16_t fm = mon.frameMs ? mon.frameMs : 100;
      uint16_t fi = pet.sleeping ? 0 : (millis() / fm) % mon.frames;
      const uint8_t *fr = mon.data + (uint32_t)fi * mon.w * mon.h;
      for (int r = 0; r < mon.h; r++) {
        const uint8_t *row = fr + r * mon.w;
        forRuns(mon.w, [&](int c) { return indexedKey(row[c], false); },
                [&](int c0, int len, int k) { gfx->fillRect(x + c0 * s, y + r * s, len * s, s, mon.pal[k]); });
      }
    } else {
      int fi = flashIdxForDex(pet.speciesId);
      if (fi >= 0) {
        const Species &sp = SPECIES[fi];
        int s = sp.scale;
        drawMap(sp.sprite, SPRITE_H, CX - 16 * s + off.dx, CY - 16 * s + off.dy, s, false);
      }
    }
  }
  gfx->flush();
}

// mareo: tres estrellas girando en un anillo sobre la cabeza
void drawDizzy(int cx, int topY, uint32_t now) {
  int cy = topY - 6;
  for (int i = 0; i < 3; i++) {
    float a = now * 0.006f + i * (2 * PI / 3);
    int sx = cx + (int)(44 * cosf(a)) - 16, sy = cy + (int)(12 * sinf(a)) - 16;
    drawMap(SPR_ICON_STAR, 16, sx, sy, 2, false);
  }
}
