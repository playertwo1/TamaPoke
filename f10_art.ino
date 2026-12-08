// F10-H.3: arte de Rotas, Ginasios e Lazer (docs/arte/fase10). Iconos en flash (fase10_art.h) a 2x;
// fondos en la SD (/mons/fight8..18.bin, TPFB): sin ellos queda el dibujo de siempre.
#include <SD_MMC.h>

// GYM1: paleta RGB565 + idle/ataque/dano/busto + emblema, cacheado por tipo.
static constexpr size_t GYM_SD_SIZE = 4580;
static uint8_t gymSdCache[GYM_SD_SIZE];
static int8_t gymSdCachedType = -1;
static bool gymSdCachedOk = false;

static bool gymSdLoad(uint8_t type) {
  if (type >= TY_COUNT) return false;
  if (gymSdCachedType == (int8_t)type) return gymSdCachedOk;
  gymSdCachedType = (int8_t)type;
  gymSdCachedOk = false;
  char path[24];
  snprintf(path, sizeof(path), "/mons/gym%02u.bin", (unsigned)type);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f || f.size() != GYM_SD_SIZE || f.read(gymSdCache, GYM_SD_SIZE) != GYM_SD_SIZE) {
    if (f) f.close();
    return false;
  }
  f.close();
  gymSdCachedOk = memcmp(gymSdCache, "GYM1", 4) == 0;
  return gymSdCachedOk;
}

static uint8_t gymSdPixel(const uint8_t *data, size_t index) {
  const uint8_t packed = data[index >> 1];
  return (index & 1) ? (packed & 15) : (packed >> 4);
}

static void gymSdDraw(uint8_t type, uint8_t image, int x, int y, int scale) {
  if (image > 4 || scale < 1 || !gymSdLoad(type)) return;
  const int w = image == 4 ? 16 : 48, h = image == 4 ? 16 : image == 3 ? 46 : 46;
  const uint8_t *pixels = gymSdCache + 36 + (image == 4 ? 4 * 1104 : (size_t)image * 1104);
  for (int row = 0; row < h; ++row) {
    int col = 0;
    while (col < w) {
      uint8_t key = gymSdPixel(pixels, (size_t)row * w + col);
      if (!key) { ++col; continue; }
      const int start = col++;
      while (col < w && gymSdPixel(pixels, (size_t)row * w + col) == key) ++col;
      const size_t po = 4 + (size_t)key * 2;
      const uint16_t rgb = (uint16_t)gymSdCache[po] | ((uint16_t)gymSdCache[po + 1] << 8);
      gfx->fillRect(x + start * scale, y + row * scale, (col - start) * scale, scale, rgb);
    }
  }
}

#define F10_BG_KANTO 8
#define F10_BG_LAZER 9
#define F10_BG_ARENA 10

static uint8_t f10RegionBg(uint8_t region) { return region == 0 ? F10_BG_KANTO : (uint8_t)(10 + region); }

static void f10Art(const ArtImg &a, int x, int y, int s = 2) { artDrawP(a, F10_PAL, x, y, s); }

// fondo de lista: el arte o, sin el, el de dia. Devuelve true si hay arte (el texto suelto pide una pastilla)
static bool f10Bg(uint8_t id) {
  if (drawBattleBgArt(id)) return true;
  uiBg(UI_BG_DAY);
  return false;
}
// pastilla clara detras de un texto centrado en cx, para leerlo sobre el arte
static void f10Pill(int cx, int y, int w, int h) { gfx->fillRoundRect(cx - w / 2 - 8, y, w + 16, h, 10, UI_WHITE); }

// franja de 240x32 dentro de una tarjeta redondeada (a 2x): las filas de abajo, centrada y sin salirse de las esquinas
static void f10Strip(const ArtImg &a, int x, int y, int w, int h, int radius) {
  const int rows = min((int)a.h, h / 2), top = y + h - 2 * rows;
  const int off = (2 * a.w - w) / 2;  // columnas de pantalla recortadas a cada lado
  for (int r = 0; r < rows; ++r) {
    const uint8_t *row = a.px + (a.h - rows + r) * a.w;
    const int sy = top + 2 * r;
    const int edge = min(sy - y, y + h - 2 - sy);  // distancia al borde de arriba/abajo
    const int in = edge >= radius ? 1 : radius - (int)sqrtf((float)(radius * radius - (radius - edge) * (radius - edge))) + 1;
    forRuns(a.w, [&](int c) { return row[c] ? (int)row[c] : -1; }, [&](int c0, int len, int key) {
      const int x0 = max(x + 2 * c0 - off, x + in), x1 = min(x + 2 * (c0 + len) - off, x + w - in);
      if (x1 > x0) gfx->fillRect(x0, sy, x1 - x0, 2, F10_PAL[key]);
    });
  }
}

// terreno del catalogo de rutas (biome de dex.h; -1 = mixto) -> indice de F10_TERRAIN/F10_STRIP
static int f10Terrain(int8_t biome) {
  static const int8_t IDX[6] = { 5, 2, 1, 4, 3, 6 };  // pradera, playa, bosque, volcan, montana, nieve
  return biome < 0 ? 0 : biome < 6 ? IDX[biome] : -1;
}
