// Fase 11-B (docs/planos/2026-12-08-f11-b-revanche-passos.md): testes TDD da logica pura do Buscador (vs_seeker.h)
// e migracao NVS em shim/Preferences.h.
#include "framework.h"
#include "shim/Preferences.h"
#include "../vs_seeker.h"
#include <cstdint>
#include <cstring>

namespace {
const uint32_t T0 = 20000u * 86400u;
const uint32_t DIA = 86400u;
}  // namespace

TEST(vs_seeker, defaults_e_recarga_500_passos) {
  VsState st;
  vsDefaults(st);
  CHECK(vsValid(st));
  CHECK_EQ(st.ver, VS_VER);
  CHECK_EQ(st.charge, (uint8_t)0);
  CHECK_EQ(st.steps, (uint16_t)0);
  CHECK_EQ(st.ptsToday, (uint8_t)0);
  CHECK_EQ(st.xpFightsToday, (uint8_t)0);
  CHECK(!vsReady(st));
  CHECK_EQ(vsStepsLeft(st), (uint16_t)500);

  CHECK(!vsAddSteps(st, 499));
  CHECK(!vsReady(st));
  CHECK_EQ(st.charge, (uint8_t)0);
  CHECK_EQ(st.steps, (uint16_t)499);
  CHECK_EQ(vsStepsLeft(st), (uint16_t)1);

  CHECK(vsAddSteps(st, 1));
  CHECK(vsReady(st));
  CHECK_EQ(st.charge, (uint8_t)1);
  CHECK_EQ(st.steps, (uint16_t)500);
  CHECK_EQ(vsStepsLeft(st), (uint16_t)0);

  // Enquanto pronta, novos passos nao mudam estado e retornam false
  CHECK(!vsAddSteps(st, 100));
  CHECK_EQ(st.charge, (uint8_t)1);
  CHECK_EQ(st.steps, (uint16_t)500);
}

TEST(vs_seeker, trava_1_carga_em_salto_5000_passos_e_overflow) {
  VsState st;
  vsDefaults(st);

  CHECK(vsAddSteps(st, 5000));
  CHECK_EQ(st.charge, (uint8_t)1);
  CHECK_EQ(st.steps, (uint16_t)500);
  CHECK(vsReady(st));

  CHECK(vsConsumeCharge(st));
  CHECK_EQ(st.charge, (uint8_t)0);
  CHECK_EQ(st.steps, (uint16_t)0);
  CHECK(!vsReady(st));
  CHECK_EQ(vsStepsLeft(st), (uint16_t)500);
  CHECK(!vsConsumeCharge(st));

  // Salto extremo UINT32_MAX sem overflow em uint32_t
  CHECK(vsAddSteps(st, UINT32_MAX));
  CHECK_EQ(st.charge, (uint8_t)1);
  CHECK_EQ(st.steps, (uint16_t)500);
}

TEST(vs_seeker, cinco_niveis_crescentes_lider_e_rota) {
  VsState st;
  vsDefaults(st);

  CHECK_EQ(vsGymWins(st, 2, 5), (uint8_t)0);
  CHECK_EQ(vsNextTier(vsGymWins(st, 2, 5)), (uint8_t)1);

  // Derrota mantem wins == 0
  uint8_t pts = 99;
  bool xpOk = true;
  uint8_t tier = 0;
  CHECK(!vsApplyResult(st, true, 2, 5, false, T0, &pts, &xpOk, &tier));
  CHECK_EQ(vsGymWins(st, 2, 5), (uint8_t)0);
  CHECK_EQ(pts, (uint8_t)0);
  CHECK(!xpOk);
  CHECK_EQ(tier, (uint8_t)1);

  // 6 vitorias seguidas sobre lider (2, 5) -> wins 0..5..5, tier 1..5..5
  const uint8_t expectedWins[6] = {1, 2, 3, 4, 5, 5};
  const uint8_t expectedTier[6] = {1, 2, 3, 4, 5, 5};
  for (int i = 0; i < 6; ++i) {
    uint32_t epoch = T0 + (uint32_t)i * DIA;
    CHECK(vsApplyResult(st, true, 2, 5, true, epoch, &pts, &xpOk, &tier));
    CHECK_EQ(tier, expectedTier[i]);
    CHECK_EQ(vsGymWins(st, 2, 5), expectedWins[i]);
  }
  CHECK_EQ(vsGymWins(st, 2, 4), (uint8_t)0);
  CHECK_EQ(vsGymWins(st, 3, 5), (uint8_t)0);

  // Mesmo ciclo para rota regional (region = 4)
  CHECK_EQ(vsRouteWins(st, 4), (uint8_t)0);
  CHECK(!vsApplyResult(st, false, 4, 0, false, T0 + 10u * DIA, &pts, &xpOk, &tier));
  CHECK_EQ(vsRouteWins(st, 4), (uint8_t)0);
  for (int i = 0; i < 6; ++i) {
    uint32_t epoch = T0 + (uint32_t)(11 + i) * DIA;
    CHECK(vsApplyResult(st, false, 4, 0, true, epoch, &pts, &xpOk, &tier));
    CHECK_EQ(tier, expectedTier[i]);
    CHECK_EQ(vsRouteWins(st, 4), expectedWins[i]);
  }
  CHECK_EQ(vsRouteWins(st, 3), (uint8_t)0);
  CHECK_EQ(vsRouteWins(st, 5), (uint8_t)0);
}

TEST(vs_seeker, tetos_diarios_pontos_xp_e_virada_de_dia) {
  VsState st;
  vsDefaults(st);
  CHECK(vsAddSteps(st, 500));

  uint8_t pts = 0;
  bool xpOk = false;
  uint8_t tier = 0;

  // 1a vitoria lider (tier 1 -> bruto 5): paga 5, xp true
  CHECK(vsApplyResult(st, true, 0, 0, true, T0, &pts, &xpOk, &tier));
  CHECK_EQ(pts, (uint8_t)5);
  CHECK(xpOk);
  CHECK_EQ(st.ptsToday, (uint8_t)5);
  CHECK_EQ(st.xpFightsToday, (uint8_t)1);

  // 2a vitoria lider (tier 2 -> bruto 6): paga 5 (teto 10), xp true
  CHECK(vsApplyResult(st, true, 0, 0, true, T0, &pts, &xpOk, &tier));
  CHECK_EQ(pts, (uint8_t)5);
  CHECK(xpOk);
  CHECK_EQ(st.ptsToday, (uint8_t)10);
  CHECK_EQ(st.xpFightsToday, (uint8_t)2);

  // 3a vitoria lider (tier 3 -> bruto 7): paga 0, xp true
  CHECK(vsApplyResult(st, true, 0, 0, true, T0, &pts, &xpOk, &tier));
  CHECK_EQ(pts, (uint8_t)0);
  CHECK(xpOk);
  CHECK_EQ(st.ptsToday, (uint8_t)10);
  CHECK_EQ(st.xpFightsToday, (uint8_t)3);

  // 4a vitoria no mesmo dia: pts 0, xp false, mas sobe wins para 4
  CHECK(vsApplyResult(st, true, 0, 0, true, T0, &pts, &xpOk, &tier));
  CHECK_EQ(pts, (uint8_t)0);
  CHECK(!xpOk);
  CHECK_EQ(vsGymWins(st, 0, 0), (uint8_t)4);

  // Virada de dia (T0 + 86400) zera ptsToday e xpFightsToday mantendo wins, charge e steps
  vsRollDay(st, T0 + DIA);
  CHECK_EQ(st.ptsToday, (uint8_t)0);
  CHECK_EQ(st.xpFightsToday, (uint8_t)0);
  CHECK_EQ(vsGymWins(st, 0, 0), (uint8_t)4);
  CHECK_EQ(st.charge, (uint8_t)1);
  CHECK_EQ(st.steps, (uint16_t)500);
}

TEST(vs_seeker, escalonamento_nivel_genes_treino_monotonico) {
  for (uint8_t t = 1; t < VS_MAX_LEVEL; ++t) {
    CHECK(vsRouteFoeLevel(30, t) < vsRouteFoeLevel(30, t + 1));
    CHECK(vsRouteFoeGenes(t) < vsRouteFoeGenes(t + 1));
    CHECK(vsRouteFoeTrain(20, t) < vsRouteFoeTrain(20, t + 1));
    CHECK(vsGymFoeLevel(30, t) < vsGymFoeLevel(30, t + 1));
    CHECK(vsGymFoeTrain(20, t) < vsGymFoeTrain(20, t + 1));
  }
  // Saturacao em 100 quando base e 96
  CHECK_EQ(vsRouteFoeLevel(96, 5), (uint8_t)100);
  CHECK_EQ(vsRouteFoeTrain(96, 5), (uint8_t)100);
  CHECK_EQ(vsGymFoeLevel(96, 5), (uint8_t)100);
  CHECK_EQ(vsGymFoeTrain(96, 5), (uint8_t)100);
}

TEST(vs_seeker, desbloqueio_rota_e_mascara) {
  VsState st;
  vsDefaults(st);

  CHECK(!vsRouteUnlocked(st, 3, false));
  CHECK(vsRouteUnlocked(st, 3, true));

  CHECK(vsMarkRouteBeat(st, 3));
  CHECK(!vsMarkRouteBeat(st, 3));  // repeticao retorna false
  CHECK(vsRouteUnlocked(st, 3, false));
  CHECK(!vsRouteUnlocked(st, 2, false));
  CHECK(!vsRouteUnlocked(st, 4, false));
}

TEST(vs_seeker, serializacao_e_validacao_blob_56b) {
  VsState src;
  vsDefaults(src);
  vsAddSteps(src, 321);
  vsMarkRouteBeat(src, 1);
  vsApplyResult(src, true, 1, 2, true, T0);
  vsApplyResult(src, false, 8, 0, true, T0);

  uint8_t buf[sizeof(VsState)] = {};
  CHECK_EQ(vsSaveBlob(src, buf, sizeof(buf) - 1), (size_t)0);
  CHECK_EQ(vsSaveBlob(src, buf, sizeof(buf)), (size_t)56);

  VsState dst;
  bool migrated = true;
  CHECK(vsLoadBlob(dst, buf, sizeof(buf), &migrated));
  CHECK(!migrated);
  CHECK_EQ(memcmp(&src, &dst, sizeof(VsState)), 0);

  // Tamanho diferente (55)
  CHECK(!vsLoadBlob(dst, buf, 55, &migrated));
  CHECK(migrated);
  CHECK_EQ(dst.charge, (uint8_t)0);
  CHECK_EQ(dst.steps, (uint16_t)0);

  // ver != 1
  {
    VsState bad = src;
    bad.ver = 2;
    CHECK(!vsLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
  }
  // charge > 1
  {
    VsState bad = src;
    bad.charge = 2;
    bad.steps = 500;
    CHECK(!vsLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
  }
  // charge == 1 && steps != 500
  {
    VsState bad = src;
    bad.charge = 1;
    bad.steps = 499;
    CHECK(!vsLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
  }
  // steps >= 500 quando charge == 0
  {
    VsState bad = src;
    bad.charge = 0;
    bad.steps = 500;
    CHECK(!vsLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
  }
  // nibble de gymWins > 5
  {
    VsState bad = src;
    bad.gymWins[0] = 0x60;
    CHECK(!vsLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
  }
  // nibble de routeWins > 5
  {
    VsState bad = src;
    bad.routeWins[0] = 0x06;
    CHECK(!vsLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
  }
  // nibble superior do ultimo byte de routeWins != 0
  {
    VsState bad = src;
    bad.routeWins[VS_ROUTE_WIN_BYTES - 1] |= 0x10;
    CHECK(!vsLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
  }
  // bit fora de 0..8 em routeBeatMask
  {
    VsState bad = src;
    bad.routeBeatMask |= (uint16_t)(1u << 9);
    CHECK(!vsLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
  }
  // pad[] != 0
  {
    VsState bad = src;
    bad.pad[1] = 1;
    CHECK(!vsLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
  }
}

TEST(vs_seeker, migracao_save_antigo_nvs_sem_chave_vs) {
  mockNvsReset();

  uint8_t sentSt[36];
  uint8_t sentEn[20];
  for (size_t i = 0; i < sizeof(sentSt); ++i) sentSt[i] = (uint8_t)(0xA0u + i);
  for (size_t i = 0; i < sizeof(sentEn); ++i) sentEn[i] = (uint8_t)(0x50u + i);

  {
    Preferences p;
    CHECK(p.begin(VS_NVS_NS, false));
    CHECK_EQ(p.putBytes("st", sentSt, sizeof(sentSt)), sizeof(sentSt));
    CHECK_EQ(p.putBytes("en", sentEn, sizeof(sentEn)), sizeof(sentEn));
    p.end();
  }

  // Le "vs" ausente -> migra para defaults e grava "vs" (56 B)
  VsState st;
  bool migrated = false;
  {
    Preferences p;
    CHECK(p.begin(VS_NVS_NS, false));
    CHECK(!p.isKey(VS_NVS_KEY));
    uint8_t raw[sizeof(VsState)] = {};
    const size_t got = p.getBytes(VS_NVS_KEY, raw, sizeof(raw));
    CHECK_EQ(got, (size_t)0);
    CHECK(!vsLoadBlob(st, raw, got, &migrated));
    CHECK(migrated);
    CHECK(vsValid(st));

    uint8_t out[sizeof(VsState)] = {};
    CHECK_EQ(vsSaveBlob(st, out, sizeof(out)), sizeof(out));
    CHECK_EQ(p.putBytes(VS_NVS_KEY, out, sizeof(out)), sizeof(out));
    p.end();
  }

  // Confirma que "st" e "en" continuam intactos byte a byte e "vs" tem 56 B
  {
    Preferences p;
    CHECK(p.begin(VS_NVS_NS, true));
    CHECK_EQ(p.getBytesLength(VS_NVS_KEY), (size_t)56);
    uint8_t readSt[36] = {};
    uint8_t readEn[20] = {};
    CHECK_EQ(p.getBytes("st", readSt, sizeof(readSt)), sizeof(readSt));
    CHECK_EQ(p.getBytes("en", readEn, sizeof(readEn)), sizeof(readEn));
    CHECK_EQ(memcmp(sentSt, readSt, sizeof(sentSt)), 0);
    CHECK_EQ(memcmp(sentEn, readEn, sizeof(sentEn)), 0);
    p.end();
  }
}
