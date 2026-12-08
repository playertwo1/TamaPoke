// Repouso visual da tela (PET_ONLY) em power.h.
#include "framework.h"
#include "shim/Preferences.h"
#include "../power.h"

static PowerCtx restCtx(uint32_t idle, uint8_t opt = REST_DEFAULT) {
  PowerCtx c = {};
  c.idleMs = idle;
  c.batPct = 80;
  c.restOpt = opt;
  return c;
}

TEST(rest, quatro_limites_exatos_acordado_no_limite_e_repouso_1ms_depois) {
  const uint32_t expected[REST_OPTS] = { 3000UL, 60000UL, 600000UL, 3600000UL };
  for (uint8_t opt = 0; opt < REST_OPTS; opt++) {
    uint32_t lim = expected[opt];
    CHECK_EQ((int)restTimeoutMs(opt), (int)lim);
    CHECK(!isRestTimeout(lim, opt));
    CHECK(isRestTimeout(lim + 1, opt));
    CHECK(!restActive(restCtx(lim, opt)));
    CHECK(restActive(restCtx(lim + 1, opt)));
  }

  PowerCtx off = restCtx(4000000UL, 0);
  off.screenOff = true;
  CHECK(!restActive(off));  // PWR apagado sempre manda
}

TEST(rest, opcoes_10min_e_1h_seguram_atenuacao_relogio_e_auto_off) {
  // Com 10 min (opt=2), em 5 min (300s) a tela continua totalmente acesa
  PowerCtx c10 = restCtx(300000UL, 2);
  CHECK_EQ((int)dimStageFor(c10), (int)DIM_AWAKE);
  CHECK(!autoScreenOff(c10, 60000UL));
  CHECK(!lightSleepAllowed(c10));
  c10.usb = true;
  CHECK(!standbyClock(c10));

  // Com 1 h (opt=3), em 30 min (1800s) continua totalmente acesa; apos 1h entra em repouso
  PowerCtx c1h = restCtx(1800000UL, 3);
  CHECK_EQ((int)dimStageFor(c1h), (int)DIM_AWAKE);
  CHECK(!restActive(c1h));
  CHECK(!autoScreenOff(c1h, 60000UL));
  c1h.usb = true;
  CHECK(!standbyClock(c1h));

  PowerCtx c1hAfter = restCtx(3600001UL, 3);
  CHECK(restActive(c1hAfter));
  CHECK_EQ((int)dimStageFor(c1hAfter), (int)DIM_LOW);
  CHECK(!autoScreenOff(c1hAfter, 60000UL));

  PowerCtx c1hOff = restCtx(3600000UL + 210001UL, 3);
  CHECK_EQ((int)dimStageFor(c1hOff), (int)DIM_OFF);
  CHECK(autoScreenOff(c1hOff, 60000UL));
}

TEST(rest, so_na_tela_inicial_e_nunca_mais_claro_que_sem_repouso) {
  PowerCtx menu = restCtx(5000, 0);
  menu.restBlocked = true;
  CHECK(!restActive(menu));

  for (uint32_t idle : { 5000UL, 120000UL, 400000UL, 4000000UL }) {
    PowerCtx c = restCtx(idle, 0), n = c;
    n.restBlocked = true;
    CHECK(brightnessFor(c) <= brightnessFor(n));
  }
}

TEST(rest, rollover_de_millis_via_idleSince) {
  uint32_t last = 0xFFFFFFF0u;
  // 0xFFFFFFF0 -> 0xFFFFFFFF (16 ticks) + 0..2984 = 3000 ms exatos
  uint32_t atLimit = idleSince(2984u, last);
  CHECK_EQ((int)atLimit, 3000);
  CHECK(!isRestTimeout(atLimit, 0));

  uint32_t oneMsAfter = idleSince(2985u, last);
  CHECK_EQ((int)oneMsAfter, 3001);
  CHECK(isRestTimeout(oneMsAfter, 0));

  // toque atendido poucos ms depois da leitura do relogio nao entra em repouso
  CHECK_EQ((int)idleSince(1000u, 1002u), 0);
  CHECK(!isRestTimeout(idleSince(1000u, 1002u), 0));
}

TEST(rest, usb_vs_bateria_e_brilho_baixo) {
  PowerCtx bat = restCtx(3001, 0);
  PowerCtx usb = restCtx(3001, 0);
  usb.usb = true;

  CHECK(restActive(bat));
  CHECK(restActive(usb));

  uint8_t bBat = brightnessFor(bat);
  uint8_t bUsb = brightnessFor(usb);
  CHECK(bBat > 0 && bBat < 30);
  CHECK(bUsb > 0 && bUsb <= 30);
  CHECK(bUsb > bBat);
  CHECK_EQ((int)bBat, (int)restBrightness(bat));
  CHECK_EQ((int)bUsb, (int)restBrightness(usb));
}

TEST(rest, bateria_critica_e_userDim_no_repouso) {
  PowerCtx norm = restCtx(5000, 0);
  PowerCtx crit = restCtx(5000, 0);
  crit.batPct = 5;  // < 10%, !usb, !charging

  CHECK(restBrightness(crit) < restBrightness(norm));

  PowerCtx chg = crit;
  chg.charging = true;
  CHECK_EQ((int)restBrightness(chg), (int)restBrightness(norm));

  // userDim escala o brilho de repouso sem nunca zerar (>= 2)
  PowerCtx d1 = norm;
  d1.userDim = 1;
  PowerCtx d2 = norm;
  d2.userDim = 2;
  CHECK(restBrightness(d1) < restBrightness(norm));
  CHECK(restBrightness(d2) <= restBrightness(d1));
  CHECK(restBrightness(d2) >= 2);

  PowerCtx critSleepDim = crit;
  critSleepDim.sleeping = true;
  critSleepDim.userDim = 2;
  CHECK(restBrightness(critSleepDim) >= 2);

  PowerCtx off = norm;
  off.screenOff = true;
  CHECK_EQ((int)restBrightness(off), 0);
}

TEST(rest, deslocamento_deterministico_dentro_da_tela_redonda_e_variando) {
  bool moved = false;
  RestOffset prev = restSpriteOffset(0);
  for (uint32_t t = 0; t <= 24 * REST_SHIFT_MS; t += REST_SHIFT_MS / 2) {
    RestOffset o = restSpriteOffset(t);
    // dentro do limite seguro para sprite ~160x160 na tela redonda 480x480 (raio 240)
    CHECK(o.dx >= -48 && o.dx <= 48);
    CHECK(o.dy >= -48 && o.dy <= 48);
    int cx = 240 + (o.dx < 0 ? -o.dx : o.dx) + 80;
    int cy = 240 + (o.dy < 0 ? -o.dy : o.dy) + 80;
    int dx = cx - 240, dy = cy - 240;
    CHECK(dx * dx + dy * dy < 240 * 240);
    if (t > 0 && (o.dx != prev.dx || o.dy != prev.dy)) moved = true;
    prev = o;
  }
  CHECK(moved);
  // determinismo e mudanca a cada 60 s
  RestOffset a = restSpriteOffset(0);
  RestOffset b = restSpriteOffset(REST_SHIFT_MS - 1);
  RestOffset c = restSpriteOffset(REST_SHIFT_MS);
  CHECK(a.dx == b.dx && a.dy == b.dy);
  CHECK(a.dx != c.dx || a.dy != c.dy);
}

TEST(rest, chave_nvs_ausente_usa_padrao_10_min) {
  Preferences p;
  p.begin("tamapoke", false);
  p.remove("rest");
  p.end();

  p.begin("tamapoke", true);
  uint8_t opt = restOptSanitize(p.getUChar("rest", REST_DEFAULT));
  p.end();

  CHECK_EQ((int)opt, (int)REST_DEFAULT);
  CHECK_EQ((int)restTimeoutMs(opt), 600000);
  CHECK_EQ((int)restOptSanitize(4), (int)REST_DEFAULT);
  CHECK_EQ((int)restOptSanitize(255), (int)REST_DEFAULT);

  // gravando indice 0 (3 s) e lendo de volta
  p.begin("tamapoke", false);
  p.putUChar("rest", 0);
  p.end();
  p.begin("tamapoke", true);
  uint8_t saved = restOptSanitize(p.getUChar("rest", REST_DEFAULT));
  p.end();
  CHECK_EQ((int)saved, 0);
  CHECK_EQ((int)restTimeoutMs(saved), 3000);
}
