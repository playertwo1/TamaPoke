// VFX de golpes e estados no replay 3v3 (/mons/vfx.bin carregado em PSRAM durante a luta).
// Todas as funcoes de nivel de arquivo usam apenas tipos primitivos (sim/gen_sketch.py e arduino-cli).

static uint8_t *gyVfxBuf = nullptr;
static bool gyVfxOk = false;

static bool gymVfxLoaded() {
  return gyVfxOk && gyVfxBuf != nullptr;
}

static void gymVfxFree() {
  if (gyVfxBuf) {
    free(gyVfxBuf);
    gyVfxBuf = nullptr;
  }
  gyVfxOk = false;
}

static bool gymVfxLoad() {
  gymVfxFree();
  File f = SD_MMC.open("/mons/vfx.bin", FILE_READ);
  if (!f || f.size() != VFX_FILE_SIZE) {
    if (f) f.close();
    return false;
  }
  gyVfxBuf = (uint8_t *)ps_malloc(VFX_FILE_SIZE);
  if (!gyVfxBuf) {
    f.close();
    return false;
  }
  const size_t got = f.read(gyVfxBuf, VFX_FILE_SIZE);
  f.close();
  if (got != VFX_FILE_SIZE || !vfxPackValid(gyVfxBuf, VFX_FILE_SIZE)) {
    gymVfxFree();
    return false;
  }
  gyVfxOk = true;
  return true;
}

static void gymVfxDrawAction(uint16_t head, int actor, int target, unsigned progress) {
  if (!gymVfxLoaded() || actor < 0 || actor >= 6) return;
  const uint8_t actorType1 = battleSlot(gyBattleState, actor).type1;
  const VfxSpec spec = vfxForAction(gyBattleLog, head, actorType1);
  if (spec.id == VFX_NONE || spec.id >= VFX_COUNT) return;

  const int tSlot = (target >= 0 && target < 6) ? target : actor;
  const int ax = (2 * (actor % 3) + 1) * SCR_W / 6;
  const int ay = (actor < 3 ? 270 : 60) + GY_REPLAY_CELL / 2;
  const int tx = (2 * (tSlot % 3) + 1) * SCR_W / 6;
  const int ty = (tSlot < 3 ? 270 : 60) + GY_REPLAY_CELL / 2;
  const uint32_t dur = ((uint32_t)gyReplayActionMs * 3u) / 4u;

  int outX = 0, outY = 0;
  uint8_t frame = 0;
  if (!vfxEvalPos(spec.style, ax, ay, tx, ty, progress, dur, outX, outY, frame)) return;
  if (frame >= VFX_FRAMES) return;

  const size_t recOff = (size_t)VFX_HEAD_SIZE + (size_t)spec.id * VFX_REC_SIZE;
  const uint8_t *pal = gyVfxBuf + recOff;
  const uint8_t *px = pal + VFX_PAL_BYTES + (size_t)frame * VFX_FRAME_BYTES;
  const int x0 = outX - 32;
  const int y0 = outY - 32;

  for (int row = 0; row < VFX_H; ++row) {
    const int sy = y0 + row * 2;
    const int cy0 = sy < 0 ? 0 : sy;
    const int cy1 = sy + 2 > SCR_H ? SCR_H : sy + 2;
    const int ch = cy1 - cy0;
    if (ch <= 0) continue;

    int col = 0;
    while (col < VFX_W) {
      const size_t idx0 = (size_t)row * VFX_W + col;
      const uint8_t b0 = px[idx0 >> 1];
      const uint8_t key = (idx0 & 1) ? (b0 & 0x0F) : (b0 >> 4);
      if (key == 0) {
        ++col;
        continue;
      }
      const int start = col++;
      while (col < VFX_W) {
        const size_t idx = (size_t)row * VFX_W + col;
        const uint8_t b = px[idx >> 1];
        const uint8_t k = (idx & 1) ? (b & 0x0F) : (b >> 4);
        if (k != key) break;
        ++col;
      }
      int rx0 = x0 + start * 2;
      int rx1 = x0 + col * 2;
      if (rx0 < 0) rx0 = 0;
      if (rx1 > SCR_W) rx1 = SCR_W;
      if (rx1 > rx0) {
        const size_t po = (size_t)key * 2;
        const uint16_t rgb = (uint16_t)pal[po] | ((uint16_t)pal[po + 1] << 8);
        gfx->fillRect(rx0, cy0, rx1 - rx0, ch, rgb);
      }
    }
  }
}
