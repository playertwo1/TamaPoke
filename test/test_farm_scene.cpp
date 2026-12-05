// Fase 8.19: la logica pura de la escena de la granja (farm_scene.h): paginas, paseo, direccion, separacion y toque.
#include "framework.h"
#include "../farm_scene.h"

namespace {

void initAll(FsMover *a, int n, uint32_t seed) {
  for (int i = 0; i < n; i++) fsInit(a[i], i, n, seed);
}
bool inside(const FsMover &m) {
  return m.x >= FS_X0 * FS_FP && m.x <= FS_X1 * FS_FP && m.y >= FS_Y0 * FS_FP && m.y <= FS_Y1 * FS_FP;
}

}  // namespace

TEST(farm_scene, paginas_y_cuantos_hay_en_cada_una) {
  CHECK_EQ(fsPages(0), 1);
  CHECK_EQ(fsPages(1), 1);
  CHECK_EQ(fsPages(FS_PER_PAGE), 1);
  CHECK_EQ(fsPages(FS_PER_PAGE + 1), 2);
  CHECK_EQ(fsPages(3 * FS_PER_PAGE), 3);
  CHECK_EQ(fsPageCount(25, 0), FS_PER_PAGE);
  CHECK_EQ(fsPageCount(25, 1), FS_PER_PAGE);
  CHECK_EQ(fsPageCount(25, 2), 5);
  CHECK_EQ(fsPageCount(25, 3), 0);
  CHECK_EQ(fsPageCount(0, 0), 0);
  CHECK_EQ(fsPageFirst(2), 2 * FS_PER_PAGE);
  // cada indice de la granja cae en exactamente una pagina
  int total = 0;
  for (int p = 0; p < fsPages(37); p++) total += fsPageCount(37, p);
  CHECK_EQ(total, 37);
}

TEST(farm_scene, el_gramado_deja_sitio_sobre_los_botones_y_dentro_de_la_pantalla) {
  CHECK(FS_X0 - FS_HALF_W >= 0);
  CHECK(FS_X1 + FS_HALF_W <= 480);
  CHECK(FS_Y1 + 8 < 416);              // los botones ALBUM/CRIAR empiezan en y = 416
  CHECK(FS_Y0 - FS_SPR_H > 60);        // la cabecera (titulo) queda libre
}

TEST(farm_scene, nunca_sale_del_gramado_ni_de_la_pantalla) {
  for (int n : { 1, 2, 6, 10 }) {
    for (uint32_t seed : { 1u, 7u, 12345u, 0xFFFFFFFFu }) {
      FsMover a[FS_PER_PAGE];
      initAll(a, n, seed);
      for (int i = 0; i < n; i++) CHECK(inside(a[i]));
      for (int t = 0; t < 6000; t++) {  // 10 min a 100 ms
        fsStep(a, n, 100);
        for (int i = 0; i < n; i++) CHECK(inside(a[i]));
      }
    }
  }
}

TEST(farm_scene, un_hueco_largo_de_tiempo_no_es_un_salto) {
  FsMover a[1];
  initAll(a, 1, 3);
  a[0].timer = 0;
  fsStep(a, 1, 0);       // decide
  int32_t x0 = a[0].x, y0 = a[0].y;
  fsStep(a, 1, 600000);  // 10 min de golpe = un paso de FS_DT_MAX
  int dx = (a[0].x - x0) / FS_FP, dy = (a[0].y - y0) / FS_FP;
  CHECK(dx * dx + dy * dy <= 12 * 12);  // 26 px/s * 0,3 s = 7,8 px como mucho
}

TEST(farm_scene, para_y_vuelve_a_andar) {
  FsMover a[3];
  initAll(a, 3, 99);
  int walkedAny = 0, restedAny = 0, switches = 0;
  uint8_t prev = a[0].walking;
  for (int t = 0; t < 3000; t++) {  // 5 min
    fsStep(a, 3, 100);
    walkedAny |= a[0].walking;
    restedAny |= !a[0].walking;
    if (a[0].walking != prev) switches++;
    prev = a[0].walking;
  }
  CHECK(walkedAny);
  CHECK(restedAny);
  CHECK(switches >= 10);  // para y anda muchas veces en 5 min
}

TEST(farm_scene, mira_hacia_donde_anda_y_se_queda_mirando_al_parar) {
  FsMover a[1];
  initAll(a, 1, 5);
  for (int t = 0; t < 4000; t++) {
    int32_t x0 = a[0].x;
    fsStep(a, 1, 100);
    int32_t dx = a[0].x - x0;
    if (a[0].walking && dx > 2 * FS_FP / 10 * 10) CHECK_EQ((int)a[0].dir, 1);   // avanzo mas de 2 px a la derecha
    if (a[0].walking && dx < -2 * FS_FP / 10 * 10) CHECK_EQ((int)a[0].dir, -1);
    CHECK(a[0].dir == 1 || a[0].dir == -1);
  }
  // parado: no cambia de lado
  a[0].walking = 0;
  a[0].timer = 100000;
  int8_t d = a[0].dir;
  fsStep(a, 1, 100);
  CHECK_EQ((int)a[0].dir, (int)d);
}

TEST(farm_scene, es_determinista_misma_semilla_mismo_paseo) {
  FsMover a[6], b[6];
  initAll(a, 6, 42);
  initAll(b, 6, 42);
  for (int t = 0; t < 500; t++) {
    fsStep(a, 6, 90);
    fsStep(b, 6, 90);
  }
  for (int i = 0; i < 6; i++) {
    CHECK_EQ((int)a[i].x, (int)b[i].x);
    CHECK_EQ((int)a[i].y, (int)b[i].y);
    CHECK_EQ((int)a[i].dir, (int)b[i].dir);
  }
  FsMover c[6];
  initAll(c, 6, 43);  // otra semilla: otro paseo
  for (int t = 0; t < 500; t++) fsStep(c, 6, 90);
  int same = 0;
  for (int i = 0; i < 6; i++) same += a[i].x == c[i].x && a[i].y == c[i].y;
  CHECK(same < 6);
}

TEST(farm_scene, no_se_apilan_en_el_mismo_sitio) {
  // medio minuto tras el arranque con 10: se miden los pares casi encima (menos de media separacion en x y en y)
  FsMover a[FS_PER_PAGE];
  initAll(a, FS_PER_PAGE, 11);
  int worstFrames = 0;
  for (int t = 0; t < 6000; t++) {
    fsStep(a, FS_PER_PAGE, 100);
    int stacked = 0;
    for (int i = 0; i < FS_PER_PAGE; i++)
      for (int j = i + 1; j < FS_PER_PAGE; j++) {
        int dx = (a[i].x - a[j].x) / FS_FP, dy = (a[i].y - a[j].y) / FS_FP;
        if (dx < 0) dx = -dx;
        if (dy < 0) dy = -dy;
        if (dx < FS_MIN_DX / 2 && dy < FS_MIN_DY / 2) stacked++;
      }
    if (stacked) worstFrames++;
  }
  CHECK(worstFrames < 6000 / 20);  // casi nunca (menos del 5 % de los cuadros)
}

TEST(farm_scene, el_arranque_reparte_a_los_bichos) {
  FsMover a[FS_PER_PAGE];
  initAll(a, FS_PER_PAGE, 8);
  for (int i = 0; i < FS_PER_PAGE; i++)
    for (int j = i + 1; j < FS_PER_PAGE; j++) {
      int dx = (a[i].x - a[j].x) / FS_FP, dy = (a[i].y - a[j].y) / FS_FP;
      if (dx < 0) dx = -dx;
      if (dy < 0) dy = -dy;
      CHECK(dx >= 20 || dy >= 20);
    }
}

TEST(farm_scene, toque_acierta_al_de_delante_y_falla_fuera) {
  FsMover a[2];
  initAll(a, 2, 1);
  fsPlace(a[0], 200, 300);
  fsPlace(a[1], 210, 310);  // casi encima, el 1 mas abajo (delante)
  CHECK_EQ(fsHit(a, 2, 205, 305), 1);
  CHECK_EQ(fsHit(a, 2, 200, 240), 0);   // solo la parte alta del de atras
  CHECK_EQ(fsHit(a, 2, 100, 300), -1);  // lejos
  CHECK_EQ(fsHit(a, 2, 200, 200), -1);  // sobre la cabeza
  CHECK_EQ(fsHit(a, 2, 200, 330), -1);  // bajo los pies
  CHECK_EQ(fsHit(a, 0, 200, 300), -1);  // pagina vacia
  // el borde de la caja cuenta
  CHECK_EQ(fsHit(a, 1, 200 + FS_HALF_W, 300), 0);
  CHECK_EQ(fsHit(a, 1, 200 + FS_HALF_W + 1, 300), -1);
}

TEST(farm_scene, orden_de_dibujo_de_atras_adelante) {
  FsMover a[4];
  initAll(a, 4, 1);
  fsPlace(a[0], 100, 380);
  fsPlace(a[1], 150, 250);
  fsPlace(a[2], 200, 320);
  fsPlace(a[3], 250, 300);
  uint8_t o[4];
  fsDrawOrder(a, 4, o);
  CHECK_EQ((int)o[0], 1);
  CHECK_EQ((int)o[1], 3);
  CHECK_EQ((int)o[2], 2);
  CHECK_EQ((int)o[3], 0);
}

TEST(farm_scene, rebote_solo_andando_y_acotado) {
  FsMover m;
  fsInit(m, 0, 1, 1);
  m.walking = 0;
  for (uint32_t t = 0; t < 1000; t += 37) CHECK_EQ(fsBob(m, 0, t), 0);
  m.walking = 1;
  int mx = 0;
  for (uint32_t t = 0; t < 1000; t += 37) {
    int b = fsBob(m, 3, t);
    CHECK(b >= 0 && b <= 6);
    if (b > mx) mx = b;
  }
  CHECK(mx > 0);
}
