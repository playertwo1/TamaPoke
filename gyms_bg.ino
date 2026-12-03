// Fundos das lutas (rotas por bioma, ginasio e copa): ceu em faixas, chao com detalhes e plataformas.
// A escolha da paleta e logica pura em battle_bg.h; aqui so o desenho. Um fundo custa ~30 retangulos.

static uint16_t bgRgb(uint32_t c) { return C565((c >> 16) & 255, (c >> 8) & 255, c & 255); }

// biome do rival: DEX_TBL[].biome do primeiro puesto rival
static uint8_t battleBgFor() {
  const int dex = battleSlot(gyBattleState, 3).dex;
  const int biome = dex >= 1 && dex <= BATTLE_COUNT ? DEX_TBL[dex].biome : -1;
  return battleBgPick(gyLeague, gyMode == GM_ROUTES, biome);
}

// el fondo de arte (/mons/fightN.bin): cada pixel de 240x240 pasa a 2x2 de la pantalla, una linea
// de origen por vez (480x2 pixeles en un bufer pequeno, sin segunda imagen de 480x480). false = sin fondo
static bool drawBattleBgArt(uint8_t id) {
  if (!fightBg.load(id)) return false;
  static uint16_t rows[2 * SCR_W];
  for (int y = 0; y < FB_H; ++y) {
    fbRow2x(fightBg.idx + y * FB_W, fightBg.pal, rows);
    gfx->draw16bitRGBBitmap(0, 2 * y, rows, 2 * FB_W, 2);
  }
  return true;
}

// reemplaza uiBg(UI_BG_DAY) en las pantallas de lucha: el arte aprobado y, sin SD o con el fichero
// ausente o corrupto, el fondo dibujado en codigo
static void drawBattleBg() {
  if (drawBattleBgArt(battleBgFor())) return;
  const BattleBg &bg = BATTLE_BG[battleBgFor()];
  constexpr int BBG_HORIZON = 250;
  for (int band = 0; band < 10; ++band) {  // ceu: 10 franjas del tope al horizonte
    const int y0 = band * BBG_HORIZON / 10, y1 = (band + 1) * BBG_HORIZON / 10;
    gfx->fillRect(0, y0, SCR_W, y1 - y0, bgRgb(battleBgMix(bg.sky0, bg.sky1, (uint8_t)(band * 255 / 9))));
  }
  gfx->fillRect(0, BBG_HORIZON, SCR_W, SCR_H - BBG_HORIZON, bgRgb(bg.ground));
  gfx->fillRect(0, BBG_HORIZON, SCR_W, 3, bgRgb(bg.plat));  // linea del horizonte
  uint32_t r = 0xB16B00B5u + battleBgFor();  // detalles del chao: posiciones fijas por fundo (sin parpadeo)
  for (int i = 0; i < 28; ++i) {
    r = r * 1664525u + 1013904223u;
    const int x = (int)((r >> 8) % SCR_W);
    r = r * 1664525u + 1013904223u;
    const int y = BBG_HORIZON + 10 + (int)((r >> 8) % (SCR_H - BBG_HORIZON - 20));
    gfx->fillRect(x, y, 6, 2, bgRgb(bg.accent));
  }
}

// plataforma elipse bajo el Pokemon de la casilla (x centro, y arriba de la casilla)
static void drawBattlePlatform(int x, int y) {
  const BattleBg &bg = BATTLE_BG[battleBgFor()];
  gfx->fillEllipse(x, y + GY_REPLAY_CELL - 30, 50, 10, bgRgb(bg.plat));
}
