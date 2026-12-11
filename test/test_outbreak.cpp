#include "framework.h"
#include "../daypart.h"
#include "../outbreak.h"
#include "Preferences.h"
#include <cstring>

static const uint32_t OB_T0 = 20000u * 86400u;
static const uint32_t OB_HORA = 3600u;
static const uint32_t OB_DIA = 86400u;

TEST(outbreak, faixa_limites_horarios_e_epoch_zero) {
  CHECK_EQ(dpOf(0), (uint8_t)DP_DAY);

  const struct {
    uint8_t h;
    uint8_t expected;
  } casos[] = {
    {0, DP_NIGHT},
    {4, DP_NIGHT},
    {5, DP_NIGHT},
    {6, DP_MORNING},
    {11, DP_MORNING},
    {12, DP_DAY},
    {17, DP_DAY},
    {18, DP_DUSK},
    {20, DP_DUSK},
    {21, DP_NIGHT},
    {23, DP_NIGHT},
  };
  for (const auto& c : casos) {
    CHECK_EQ(dpOf(OB_T0 + (uint32_t)c.h * OB_HORA), c.expected);
  }
}

TEST(outbreak, faixa_dp_day_nao_altera_foes) {
  int16_t foes[3] = {25, 1, 7};
  const int16_t orig[3] = {25, 1, 7};
  for (uint8_t r = 0; r < REGION_COUNT; ++r) {
    for (int8_t b = -1; b < 6; ++b) {
      dpApply(DP_DAY, r, b, 12345u + r * 31u + (uint32_t)(b + 1), foes);
      CHECK_EQ(memcmp(foes, orig, sizeof(orig)), 0);
    }
  }
}

TEST(outbreak, faixa_dpApply_3_distintos_validos_e_deterministico) {
  for (uint8_t dp : {DP_MORNING, DP_DUSK, DP_NIGHT}) {
    for (uint8_t r = 0; r < REGION_COUNT; ++r) {
      int16_t base[3];
      idleTrainer(r, 777u + r, base, -1);

      int16_t a[3] = {base[0], base[1], base[2]};
      int16_t b[3] = {base[0], base[1], base[2]};
      dpApply(dp, r, -1, 999u + r * 17u + dp, a);
      dpApply(dp, r, -1, 999u + r * 17u + dp, b);
      CHECK_EQ(memcmp(a, b, sizeof(a)), 0);

      CHECK(a[0] != a[1] && a[0] != a[2] && a[1] != a[2]);
      for (int i = 0; i < 3; ++i) CHECK(idleTrainerOk(r, a[i]));
    }
  }

  // Slots zerados (1v1 / 2v2) nao sao preenchidos
  int16_t one[3] = {25, 0, 0};
  dpApply(DP_NIGHT, 0, -1, 42u, one);
  CHECK(idleTrainerOk(0, one[0]));
  CHECK_EQ(one[1], (int16_t)0);
  CHECK_EQ(one[2], (int16_t)0);
}

TEST(outbreak, faixa_dpRegionWx_deterministico_e_proporcoes) {
  CHECK_EQ(dpRegionWx(0, 0), (uint8_t)BW_NONE);

  const uint32_t day0 = OB_T0 / OB_DIA;
  CHECK_EQ(dpRegionWx(2, day0), dpRegionWx(2, day0));

  int cnt[BW_COUNT] = {};
  const int N = 2000;
  for (int i = 0; i < N; ++i) {
    const uint8_t w = dpRegionWx((uint8_t)(i % REGION_COUNT), day0 + (uint32_t)i);
    CHECK(w == BW_NONE || w == BW_SUN || w == BW_RAIN || w == BW_SNOW);
    ++cnt[w];
  }
  // Esperado: NONE 60% (1200), SUN 20% (400), RAIN 15% (300), SNOW 5% (100)
  CHECK_RANGE(cnt[BW_NONE], 1080, 1320);
  CHECK_RANGE(cnt[BW_SUN], 320, 480);
  CHECK_RANGE(cnt[BW_RAIN], 220, 380);
  CHECK_RANGE(cnt[BW_SNOW], 55, 155);
}

TEST(outbreak, surto_obRoll_deterministico_e_nao_resorteia_mesmo_bloco) {
  uint8_t farm[129] = {};
  ObState a, b;
  obDefaults(a, 12345u);
  obDefaults(b, 12345u);

  const uint32_t ep = OB_T0;
  CHECK(obRoll(a, ep, 3, farm, 25));
  CHECK(obRoll(b, ep, 3, farm, 25));
  CHECK_EQ(memcmp(&a, &b, sizeof(ObState)), 0);

  CHECK(a.region < 3);
  CHECK(idleTrainerOk(a.region, a.dex));
  CHECK_EQ(DEX_TBL[a.dex].rarity, (uint8_t)R_RARO);
  CHECK(!obHasPrev(a.dex));
  CHECK(a.dex != 25);

  // Nao re-sorteia no mesmo bloco (mesmo com outro dia ou unlocked diferente)
  a.seen = 1;
  CHECK(!obRoll(a, ep + 2u * OB_DIA, 5, farm, 25));
  CHECK_EQ(a.seen, (uint8_t)1);

  // epoch 0 ou unlocked 0 nao sorteia
  ObState z;
  obDefaults(z, 99u);
  CHECK(!obRoll(z, 0, 3, farm, 25));
  CHECK(!obRoll(z, ep, 0, farm, 25));
}

TEST(outbreak, surto_aviso_e_duracao_em_200_blocos) {
  ObState s;
  obDefaults(s, 0xCAFEBABEu);
  CHECK_EQ(obPhase(s, OB_T0), (uint8_t)OB_NONE);
  CHECK_EQ(obDays(s, OB_T0), (uint8_t)0);

  const uint32_t startDay = (OB_T0 / OB_DIA / OB_BLOCK_DAYS) * OB_BLOCK_DAYS;
  for (uint32_t b = 0; b < 200; ++b) {
    const uint32_t blkEpoch = (startDay + b * OB_BLOCK_DAYS) * OB_DIA;
    CHECK(obRoll(s, blkEpoch, REGION_COUNT, nullptr, 0));
    CHECK(obValid(s));

    int nWarn = 0, nActive = 0;
    for (uint32_t d = 0; d < OB_BLOCK_DAYS; ++d) {
      const uint32_t e = blkEpoch + d * OB_DIA;
      const uint8_t ph = obPhase(s, e);
      const uint8_t days = obDays(s, e);
      if (ph == OB_WARN) {
        ++nWarn;
        CHECK(days >= 1 && days <= 2);
      } else if (ph == OB_ACTIVE) {
        ++nActive;
        CHECK(days >= 1 && days <= 2);
      } else {
        CHECK_EQ(days, (uint8_t)0);
      }
    }
    CHECK(nWarn >= 1 && nWarn <= 2);
    CHECK(nActive >= 1 && nActive <= 2);

    // Epoch de outro bloco ou 0 -> OB_NONE
    CHECK_EQ(obPhase(s, 0), (uint8_t)OB_NONE);
    CHECK_EQ(obPhase(s, blkEpoch + OB_BLOCK_DAYS * OB_DIA), (uint8_t)OB_NONE);
  }
}

TEST(outbreak, surto_bonus_1_por_bloco_e_relogio_voltando) {
  ObState s;
  obDefaults(s, 777u);
  const uint32_t blk0Day = (OB_T0 / OB_DIA / OB_BLOCK_DAYS) * OB_BLOCK_DAYS;
  const uint32_t ep10 = (blk0Day + 10u * OB_BLOCK_DAYS) * OB_DIA;
  CHECK(obRoll(s, ep10, 4, nullptr, 0));
  const uint32_t active10 = ep10 + (uint32_t)s.start * OB_DIA;
  CHECK_EQ(obPhase(s, active10), (uint8_t)OB_ACTIVE);
  CHECK(obBonusFree(s, active10));

  obMarkBonus(s);
  CHECK(!obBonusFree(s, active10));

  // Relogio volta ate 4 blocos: nao devolve a vaga
  for (uint32_t back = 1; back <= 4; ++back) {
    const uint32_t epBack = (blk0Day + (10u - back) * OB_BLOCK_DAYS) * OB_DIA;
    CHECK(obRoll(s, epBack, 4, nullptr, 0));
    const uint32_t activeBack = epBack + (uint32_t)s.start * OB_DIA;
    CHECK_EQ(obPhase(s, activeBack), (uint8_t)OB_ACTIVE);
    CHECK(!obBonusFree(s, activeBack));
  }

  // Bloco seguinte (11): vaga livre de novo
  const uint32_t ep11 = (blk0Day + 11u * OB_BLOCK_DAYS) * OB_DIA;
  CHECK(obRoll(s, ep11, 4, nullptr, 0));
  const uint32_t active11 = ep11 + (uint32_t)s.start * OB_DIA;
  CHECK(obBonusFree(s, active11));
}

TEST(outbreak, surto_blob_ida_volta_e_migracao) {
  CHECK_EQ(sizeof(ObState), (size_t)20);

  ObState src, dst;
  obDefaults(src, 0x12345678u);
  CHECK(obRoll(src, OB_T0, 4, nullptr, 0));
  src.seen = 2;

  uint8_t buf[sizeof(ObState)] = {};
  CHECK_EQ(obSaveBlob(src, buf, sizeof(buf)), sizeof(ObState));

  bool migrated = true;
  CHECK(obLoadBlob(dst, buf, sizeof(buf), &migrated));
  CHECK(!migrated);
  CHECK_EQ(memcmp(&src, &dst, sizeof(ObState)), 0);

  // Tamanho errado -> defaults + migrated=true
  migrated = false;
  CHECK(!obLoadBlob(dst, buf, sizeof(buf) - 1, &migrated));
  CHECK(migrated);
  CHECK(obValid(dst));
  CHECK_EQ(dst.region, (uint8_t)0xFF);

  // Versao errada e valores fora da faixa -> defaults + migrated=true
  for (int caso = 0; caso < 6; ++caso) {
    ObState bad = src;
    if (caso == 0) bad.ver = 99;
    if (caso == 1) bad.start = 1;
    if (caso == 2) bad.len = 3;
    if (caso == 3) bad.warn = 0;
    if (caso == 4) bad.region = REGION_COUNT;
    if (caso == 5) bad.dex = 1;  // Bulbasaur nao e R_RARO
    migrated = false;
    CHECK(!obLoadBlob(dst, &bad, sizeof(bad), &migrated));
    CHECK(migrated);
    CHECK(obValid(dst));
    CHECK_EQ(dst.region, (uint8_t)0xFF);
  }
}

TEST(outbreak, surto_preferences_preserva_chaves_antigas) {
  mockNvsReset();

  uint8_t sentSt[36];
  uint8_t sentEn[20];
  uint8_t sentVs[56];
  for (size_t i = 0; i < sizeof(sentSt); ++i) sentSt[i] = (uint8_t)(0xA0u + i);
  for (size_t i = 0; i < sizeof(sentEn); ++i) sentEn[i] = (uint8_t)(0x50u + i);
  for (size_t i = 0; i < sizeof(sentVs); ++i) sentVs[i] = (uint8_t)(0x10u + i);

  {
    Preferences p;
    CHECK(p.begin("tpidle", false));
    CHECK_EQ(p.putBytes("st", sentSt, sizeof(sentSt)), sizeof(sentSt));
    CHECK_EQ(p.putBytes("en", sentEn, sizeof(sentEn)), sizeof(sentEn));
    CHECK_EQ(p.putBytes("vs", sentVs, sizeof(sentVs)), sizeof(sentVs));
    p.end();
  }

  ObState st;
  bool migrated = false;
  {
    Preferences p;
    CHECK(p.begin("tpidle", false));
    CHECK(!p.isKey("ob"));
    uint8_t raw[sizeof(ObState)] = {};
    const size_t got = p.getBytes("ob", raw, sizeof(raw));
    CHECK_EQ(got, (size_t)0);
    CHECK(!obLoadBlob(st, raw, got, &migrated));
    CHECK(migrated);
    CHECK(obValid(st));

    uint8_t out[sizeof(ObState)] = {};
    CHECK_EQ(obSaveBlob(st, out, sizeof(out)), sizeof(out));
    CHECK_EQ(p.putBytes("ob", out, sizeof(out)), sizeof(out));
    p.end();
  }

  {
    Preferences p;
    CHECK(p.begin("tpidle", true));
    CHECK_EQ(p.getBytesLength("ob"), (size_t)20);
    uint8_t gotSt[36] = {}, gotEn[20] = {}, gotVs[56] = {};
    CHECK_EQ(p.getBytes("st", gotSt, sizeof(gotSt)), sizeof(gotSt));
    CHECK_EQ(p.getBytes("en", gotEn, sizeof(gotEn)), sizeof(gotEn));
    CHECK_EQ(p.getBytes("vs", gotVs, sizeof(gotVs)), sizeof(gotVs));
    CHECK_EQ(memcmp(gotSt, sentSt, sizeof(sentSt)), 0);
    CHECK_EQ(memcmp(gotEn, sentEn, sizeof(sentEn)), 0);
    CHECK_EQ(memcmp(gotVs, sentVs, sizeof(sentVs)), 0);
    p.end();
  }
}
