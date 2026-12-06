// Texto: tamano, cursor y medida.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)
//
// Solo ingles y portugues: los dos usan la fuente clasica 5x7 de Arduino_GFX (CP437), que ancla el
// cursor en la esquina superior y avanza 6 px por caracter a tamano 1. (Los otros idiomas y su
// fuente china se quitaron en 2026-12; estan en el historial de git.)

void setSize(uint8_t n) {
  gTextSize = n;
  gfx->setTextSize(n);
}

void setCur(int x, int y) { gfx->setCursor(x, y); }

// fuente clasica, CP437: la Y ya es el borde superior
void applyLangFont() {
  gfx->setFont();
}

// ancho de un texto: 6 px por caracter a tamano 1
uint16_t textW(const char *s, uint8_t size) { return (uint16_t)strlen(s) * 6 * size; }

// x del cursor para dejar el texto centrado en CX
int centerX(const char *s, uint8_t size) { return CX - textW(s, size) / 2; }

void printT(char c) { gfx->print(c); }

void printT(const char *s) { gfx->print(s); }

// Pantallas que solo cambian con un toque (o con un dato que cambia muy de vez en cuando):
// mientras su "clave" no cambie no se repintan ni se vuelcan por QSPI.
static bool staticScreen() {
  if (evoSceneOn) return false;  // 8.21: la escena de evolucion se anima
  if (pet.awaitingStarter()) return true;
  if (galleryOpen || farmOpen || hubOpen || gymsOpen || funOpen || shopOpen || bagOpen || movePickOpen) return false;  // gestionan su propio repintado
  if (kbOpen || clockOpen) return true;
  return cardOpen && cardPage != 0;  // la pagina 0 tiene el retrato animado
}
static uint32_t mixKey(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t screenKey() {
  uint32_t h = 2166136261u;
  h = mixKey(h, pet.awaitingStarter() ? 1 : kbOpen ? 2 : clockOpen ? 3 + statsOpen * 100 : 4 + cardPage);
  h = mixKey(h, sdEpoch);
  if (kbOpen) {
    h = mixKey(h, nameLen);
    for (int i = 0; i < nameLen; i++) h = mixKey(h, (uint8_t)nameBuf[i]);
  } else if (clockOpen) {
    h = mixKey(h, pet.lastSeenEpoch / 60);  // la hora que se enseña
    h = mixKey(h, audioEnabled());
    h = mixKey(h, audioVolume());  // alto/medio/bajo: sin esto el boton no cambiaba hasta el minuto siguiente
    h = mixKey(h, userDim);
    h = mixKey(h, restOpen ? 1 + restOpt : 0);
    h = mixKey(h, tempF);
    h = mixKey(h, clock12);  // 24 h / 12 h: sin esto no cambiaba hasta el minuto siguiente
    h = mixKey(h, gLang);
    // el menu de la copia y su aviso: sin esto salian (y se iban) solo al cambiar el minuto
    h = mixKey(h, backupAsk);
    h = mixKey(h, bootAsk);
    h = mixKey(h, toastMsg && timeLeft(toastUntil) ? (uint32_t)(uintptr_t)toastMsg : 0);
  } else if (cardOpen) {
    for (uint32_t v : { (uint32_t)pet.speciesId, (uint32_t)pet.shiny, (uint32_t)pet.ageMinutes, (uint32_t)pet.streak,
                        (uint32_t)pet.bestStreak, (uint32_t)pet.bond, (uint32_t)pet.medals, (uint32_t)pet.weight,
                        (uint32_t)pet.trAtk, (uint32_t)pet.trDef, (uint32_t)pet.trSpe, (uint32_t)pet.geneAtk,
                        (uint32_t)pet.geneDef, (uint32_t)pet.geneSpe, (uint32_t)pet.careMistakes,
                        (uint32_t)pet.fullness, (uint32_t)pet.joy, (uint32_t)pet.energy, (uint32_t)pet.hygiene,
                        (uint32_t)pet.stepsToday, (uint32_t)gLang, (uint32_t)pet.supportSel,
                        (uint32_t)pet.passiveSel, (uint32_t)pet.skillDisc, (uint32_t)pet.bag[ITEM_ABILITY_DISC],
                        (uint32_t)pet.moves[0], (uint32_t)pet.moves[1], (uint32_t)pet.moves[2], (uint32_t)pet.moves[3] })
      h = mixKey(h, v);
    for (const char *c = pet.nick; *c; c++) h = mixKey(h, (uint8_t)*c);
  }
  return h;
}
