// Sprites animados (PMD/TPK2) de las luchas: el atacante hace Attack y quien recibe, Hurt (FASE6 apresentacao,
// questionario 2026-12-02-apresentacao-da-batalha D8). Se cargan los 6 de la SD al empezar el replay y se
// liberan al acabarlo (~100 KB de PSRAM cada uno). Sin archivo en la SD, vale la miniatura de siempre.

static PmdMon gySpr[6];

static void gymSpritesFree() {
  for (int slot = 0; slot < 6; ++slot) gySpr[slot].unload();
}

static void gymSpritesLoad() {
  gymSpritesFree();
  for (int slot = 0; slot < 6; ++slot) {
    const BattleMon &m = battleSlot(gyBattleState, slot);
    if (m.maxHp > 0 && m.dex >= 1 && m.dex <= BATTLE_COUNT) gySpr[slot].load((uint16_t)m.dex);
  }
}

// dibuja el puesto animado; false = sin sprite (el llamador usa la miniatura).
// act: PMD_IDLE (en bucle), PMD_ATTACK o PMD_HURT (una vez, comprimidos a ms de la accion del replay)
static bool gymSpriteDraw(int slot, uint8_t act, int cx, int groundY, uint32_t progress, uint32_t ms, bool sil) {
  PmdMon &m = gySpr[slot];
  if (!m.has(PMD_IDLE)) return false;
  if (!m.has(act)) act = PMD_IDLE;
  const bool once = act != PMD_IDLE;
  const uint32_t t = once ? progress * pmdActTotalMs(m.acts[act]) / (ms ? ms : 1) : millis();
  drawPmdActM(m, act, cx, groundY, t, !once, sil, 3);
  return true;
}

// ---------- piloto del lider de Piedra (Kanto, gimnasio 0) ----------

static bool f10RockPilot() { return gyMode == GM_GYMS && !gyLeague && gyRegion == 0 && gySel == 0; }

// pose del lider detras de su equipo, pies (24,46 de la imagen) en (x, footY)
static void f10Leader(uint8_t pose, int x, int footY) { f10Art(F10_LEADER[pose], x - 48, footY - 92); }
