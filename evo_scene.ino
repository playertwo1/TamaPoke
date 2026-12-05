// 8.21: la evolucion manual con escena propia (estilo FireRed). El bicho (companero o de la granja) muestra un icono al lado
// cuando puede evolucionar; al tocarlo se abre esta escena a pantalla completa: texto "What?", siluetas de la forma vieja y la
// nueva alternando cada vez mas rapido, fogonazo y la forma nueva con felicitacion. Un toque cancela hasta el fogonazo.
// El tiempo de las fases esta en evo_scene.h (con pruebas). Usa las miniaturas 40x40 de la SD (thumbs.bin) ampliadas 5x.

bool evoSceneOn = false;
static uint8_t esSrc;            // 0 = companero, 1 = uno de la granja
static int16_t esFrom, esTo;
static bool esShiny, esApplied;
static uint32_t esT0;
static char esFromName[24], esToName[24];

// miniatura 40x40 por los pies, ampliada s; sil != 0: todo del color sil (silueta). Devuelve el alto dibujado
static int esDrawThumb(int16_t dex, bool shiny, int cx, int footY, int s, uint16_t sil) {
  (void)shiny;
  const uint8_t *b = thumbs.get(dex);
  if (!b) return 0;
  const int w = b[0], h = b[1], n = b[2];
  const uint8_t *pal = b + 3, *d = pal + n * 2;
  int last = h - 1;
  while (last > 0) {
    bool any = false;
    for (int c = 0; c < w && !any; c++) any = d[last * w + c] != 0xFF;
    if (any) break;
    last--;
  }
  const int ox = cx - w * s / 2, oy = footY - (last + 1) * s;
  for (int r = 0; r <= last; r++) {
    const uint8_t *row = d + r * w;
    forRuns(w, [&](int c) { return indexedKey(row[c], false); },
            [&](int c0, int len, int k) {
              const uint16_t col = sil ? sil : (uint16_t)(pal[k * 2] | (pal[k * 2 + 1] << 8));
              gfx->fillRect(ox + c0 * s, oy + r * s, len * s, s, col);
            });
  }
  return (last + 1) * s;
}

static void esStart(uint8_t src, int16_t from, int16_t to, bool shiny) {
  esSrc = src;
  esFrom = from;
  esTo = to;
  esShiny = shiny;
  esApplied = false;
  esT0 = millis();
  snprintf(esFromName, sizeof(esFromName), "%s", dexName(from));
  snprintf(esToName, sizeof(esToName), "%s", dexName(to));
  evoSceneOn = true;
  sfxPlay(SFX_TAP);
}

// el companero: pregunta al motor (mismas reglas de siempre) y abre la escena; si no puede, avisa
void evoSceneStartPartner() {
  if (pet.questAway()) { toast(T(S_AWAY)); return; }
  if (!pet.canEvolveNow()) { toast(T(S_EVOS_NOT_NOW)); return; }
  const int16_t to = evoPickTarget(pet, pet.speciesId, pet.bond);
  if (!to) { toast(T(S_EVOS_NOT_NOW)); return; }
  esStart(0, pet.speciesId, to, pet.shiny);
}

// uno de la granja: ¿llego a su nivel? (barato: sin leer la SD; el icono usa lo mismo)
bool farmEvoReady(const FarmEntry &e) {
  if (e.speciesId < 1 || e.speciesId > DEX_COUNT) return false;
  const DexEntry &d = DEX_TBL[e.speciesId];
  if (!d.evolvesTo || !d.evolveLevel) return false;
  if (farmLevel(e) < d.evolveLevel) return false;
  return evoByLevel(e.speciesId);
}

void evoSceneStartFarm(int idx) {
  if (idx < 0 || idx >= farmCount()) return;
  const FarmEntry e = farmAt(idx);
  PetRec r;
  if (!farmEvoReady(e) || !farmPeek(e.speciesId, r)) { toast(T(S_EVOS_NOT_NOW)); return; }
  const int16_t to = evoPickTarget(pet, e.speciesId, r.bond);
  if (!to) { toast(T(S_EVOS_NOT_NOW)); return; }
  esStart(1, e.speciesId, to, e.shiny);
}

// la transformacion de verdad, en el fogonazo (una sola vez). En la granja conserva todo menos la especie
static void esApply() {
  if (esApplied) return;
  esApplied = true;
  if (esSrc == 0) {
    pet.evolveTo(esTo);
    pet.endEvolveFx();  // la escena ya hizo la animacion: sin el efecto viejo de la pantalla principal
    return;
  }
  PetRec r;
  if (esFrom < 1 || !farmPeek(esFrom, r) || !farmTake(pet, esFrom, r)) return;
  r.speciesId = esTo;
  if (r.evoCount < 255) ++r.evoCount;
  if (!farmPut(pet, r)) {  // no se pudo: que no se pierda, vuelve como estaba
    r.speciesId = esFrom;
    farmPut(pet, r);
    esTo = esFrom;
    return;
  }
  pet.registerSpecies(esTo, r.shiny);
  pet.markDirty();
  farmSceneReset();  // la granja va ordenada por especie: los indices cambian
}

void renderEvoScene() {
  const uint32_t ms = millis() - esT0;
  const uint8_t ph = esPhase(ms);
  if (ph >= ES_BURST) esApply();
  const int cx = CX, foot = 330, s = 5, cy = 235;
  const bool sparkle = ph == ES_FLASH || ph == ES_BURST;
  gfx->fillScreen(ph == ES_DONE ? C565(0x18, 0x20, 0x48) : C565(0x04, 0x04, 0x10));
  if (ph == ES_DONE) {  // fondo de fiesta: haces que giran suave y confeti
    for (int i = 0; i < 8; i++)
      artDraw(ART_CONFETTI[(i + ms / 140) % 8], 30 + (i * 61 + ms / 18) % 420, 120 + (i * 97 + ms / 12) % 260, 3);
  }
  if (ph == ES_FLASH) {  // el aire se carga: anillos y chispas, mas intensos hacia el final
    const uint32_t fm = ms - ES_INTRO_MS;
    for (int i = 0; i < 14; i++) {
      const float a = i * (float)(PI / 7) + fm * 0.0009f;
      const int d = 120 + (int)((fm / 9 + i * 41) % 180);
      gfx->fillRect(cx + (int)(cosf(a) * d) - 2, cy + (int)(sinf(a) * d) - 2, 5, 5, (i & 1) ? C565(0xff, 0xe0, 0x70) : UI_WHITE);
    }
    artDraw(ART_RING[1 + (fm / 140) % 5], cx - 144, cy - 144, 3);
  }
  // el bicho
  if (ph == ES_INTRO) {
    esDrawThumb(esFrom, esShiny, cx, foot, s, 0);
  } else if (ph == ES_FLASH) {
    esDrawThumb(esShowNew(ms - ES_INTRO_MS) ? esTo : esFrom, esShiny, cx, foot, s, UI_WHITE);
  } else if (ph == ES_BURST) {
    const uint32_t bm = ms - ES_INTRO_MS - ES_FLASH_MS;
    esDrawThumb(esTo, esShiny, cx, foot, s, bm < ES_BURST_MS / 2 ? UI_WHITE : 0);  // blanco hasta el pico del fogonazo; luego se revela
  } else {
    esDrawThumb(esTo, esShiny, cx, foot - (int)(6 * sinf(ms * 0.006f)), s, 0);
  }
  if (ph == ES_BURST) {
    const uint32_t bm = ms - ES_INTRO_MS - ES_FLASH_MS;
    const int r = esBurstRadius(bm, 360);
    if (r > 0) gfx->fillCircle(cx, cy, r, UI_WHITE);
    artDraw(ART_FLASH[min(5, (int)(bm * 6 / ES_BURST_MS))], cx - 128, cy - 128, 4);
  }
  // textos
  char line[48];
  gfx->setTextColor(UI_WHITE);
  if (ph == ES_INTRO || ph == ES_FLASH) {
    setSize(3);
    setCur(centerX(T(S_EVOS_WHAT), 3), 52);
    printT(T(S_EVOS_WHAT));
    snprintf(line, sizeof(line), T(S_EVOS_IS_FMT), esFromName);
    const int ts = textW(line, 3) <= UI_TEXT_W ? 3 : 2;
    setSize(ts);
    setCur(centerX(line, ts), 96);
    printT(line);
    if (esCancelable(ms)) {
      gfx->setTextColor(C565(0x90, 0x98, 0xb8));
      setSize(2);
      setCur(centerX(T(S_EVOS_TAP_CANCEL), 2), 410);
      printT(T(S_EVOS_TAP_CANCEL));
    }
  } else if (ph == ES_DONE) {
    gfx->setTextColor(C565(0xff, 0xe0, 0x70));
    setSize(3);
    setCur(centerX(T(S_EVOS_DONE), 3), 52);
    printT(T(S_EVOS_DONE));
    gfx->setTextColor(UI_WHITE);
    snprintf(line, sizeof(line), T(S_FARM_EVOLVED_FMT), esFromName, esToName);
    const int ts = textW(line, 3) <= UI_TEXT_W ? 3 : 2;
    setSize(ts);
    setCur(centerX(line, ts), 96);
    printT(line);
    gfx->setTextColor(C565(0x90, 0x98, 0xb8));
    setSize(2);
    setCur(centerX(T(S_EVOS_TAP_OK), 2), 410);
    printT(T(S_EVOS_TAP_OK));
  }
  (void)sparkle;
  drawToast();
  gfx->flush();
}

void evoSceneTap() {
  const uint32_t ms = millis() - esT0;
  if (esCancelable(ms)) {  // cancelar: nada cambia (el icono sigue ahi)
    evoSceneOn = false;
    sfxPlay(SFX_DENY);
    return;
  }
  if (esPhase(ms) == ES_DONE) {
    evoSceneOn = false;
    if (esSrc == 0) { evoPmd.unload(); }  // ensureMon carga la forma nueva
  }
}
