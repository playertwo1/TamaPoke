// Arte pixel-art del XP y la comemoracion de nivel (docs/arte/xp, empaquetada por tools/gen_xp_art.py en xp_art.h).
// Las imagenes son mapas de indices; los tramos del mismo color van en un solo fillRect (blit.h).

// dibuja la imagen con esquina (x, y) y ampliacion entera s; los pixeles transparentes no se tocan
static void artDrawP(const ArtImg &a, const uint16_t *pal, int x, int y, int s) {
  if (!a.px) return;
  for (int r = 0; r < a.h; ++r) {
    const uint8_t *row = a.px + r * a.w;
    forRuns(a.w, [&](int c) { return row[c] ? (int)row[c] : -1; },
            [&](int c0, int len, int key) { gfx->fillRect(x + c0 * s, y + r * s, len * s, s, pal[key]); });
  }
}
static void artDraw(const ArtImg &a, int x, int y, int s) { artDrawP(a, ART_PAL, x, y, s); }

// cuadro que toca a los ms transcurridos: una vez (el ultimo se queda) o en bucle
static const ArtImg &artFrame(const ArtImg *frames, int n, uint32_t ms, uint32_t perMs, bool loop) {
  uint32_t i = ms / perMs;
  if (loop) i %= (uint32_t)n;
  else if (i >= (uint32_t)n) i = n - 1;
  return frames[i];
}

// barra de XP (moldura 64x7 + relleno cortado en 9 px por punta y estirado en el centro, XP.md):
// pct 0..100; up = quien subio de nivel (relleno dorado); desde 75%, el relleno "casi lleno"
static void artXpBar(int x, int y, int pct, bool up) {
  artDraw(ART_BAR[0], x, y, 1);
  const int total = 64 * pct / 100;
  if (total < 1) return;
  const ArtImg &f = up ? ART_BAR[3] : pct >= 75 ? ART_BAR[2] : ART_BAR[1];
  const int vis = up ? 64 : pct >= 75 ? 48 : 26;  // largo visible de la imagen
  for (int d = 0; d < total; ++d) {
    const int sc = d < 9 ? d : d >= total - 9 ? vis - (total - d) : vis / 2;
    if (sc < 0) continue;
    for (int r = 0; r < f.h; ++r) {
      const uint8_t v = f.px[r * f.w + sc];
      if (v) gfx->drawPixel(x + d, y + r, ART_PAL[v]);
    }
  }
}

// salto del sprite al subir de nivel: 6 cuadros de 150 ms y una pausa hasta cumplir 2 s; devuelve el desplazamiento vertical
static int artJumpDy(uint32_t ms) {
  static const int8_t DY[6] = {0, -3, -8, -10, -6, -1};
  const uint32_t f = (ms % 2000) / 150;
  return f < 6 ? DY[f] : 0;
}
