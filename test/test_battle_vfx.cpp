#include "framework.h"
#include "../battle_vfx.h"
#include <vector>

TEST(battle_vfx, all_920_moves_map_to_valid_id) {
  for (BMoveId id = 0; id < BMOVE_COUNT; ++id) {
    const VfxSpec spec = vfxForMove(id, TY_NORMAL);
    CHECK(spec.id < VFX_COUNT);
    const BMove &m = BMOVES[id];
    if (m.cat == 0) {
      if (spec.id < 48) {
        CHECK_EQ(spec.style, VFX_STYLE_IMPACT);
        CHECK(spec.id < 18);
      }
    } else if (m.cat == 1) {
      if (spec.id < 48) {
        CHECK_EQ(spec.style, VFX_STYLE_PROJECTILE);
        CHECK(spec.id >= 18 && spec.id < 36);
      }
    } else {
      CHECK_EQ(spec.style, VFX_STYLE_AURA);
      CHECK(spec.id >= 36 && spec.id <= 47);
    }
  }
}

TEST(battle_vfx, signature_moves_use_dedicated_ids) {
  struct SigCase { BMoveId moveId; uint8_t expectedId; VfxStyle expectedStyle; };
  const SigCase cases[] = {
    {13,  VFX_SIG_FLAMETHROWER,  VFX_STYLE_PROJECTILE},
    {186, VFX_SIG_FLAMETHROWER,  VFX_STYLE_PROJECTILE},
    {28,  VFX_SIG_THUNDERBOLT,   VFX_STYLE_IMPACT},
    {180, VFX_SIG_THUNDERBOLT,   VFX_STYLE_IMPACT},
    {15,  VFX_SIG_HYDRO_PUMP,    VFX_STYLE_PROJECTILE},
    {175, VFX_SIG_HYDRO_PUMP,    VFX_STYLE_PROJECTILE},
    {16,  VFX_SIG_ICE_BEAM,      VFX_STYLE_PROJECTILE},
    {176, VFX_SIG_ICE_BEAM,      VFX_STYLE_PROJECTILE},
    {335, VFX_SIG_SOLAR_BEAM,    VFX_STYLE_PROJECTILE},
    {179, VFX_SIG_RAZOR_LEAF,    VFX_STYLE_PROJECTILE},
    {31,  VFX_SIG_EARTHQUAKE,    VFX_STYLE_IMPACT},
    {34,  VFX_SIG_PSYCHIC,       VFX_STYLE_IMPACT},
    {150, VFX_SIG_HYPER_BEAM,    VFX_STYLE_PROJECTILE},
    {63,  VFX_SIG_SHADOW_BALL,   VFX_STYLE_PROJECTILE},
    {94,  VFX_SIG_SHADOW_BALL,   VFX_STYLE_PROJECTILE},
    {193, VFX_SIG_ROCK_SLIDE,    VFX_STYLE_IMPACT},
    {530, VFX_SIG_DRAGON_METEOR, VFX_STYLE_IMPACT},
    {80,  VFX_SIG_DRAGON_METEOR, VFX_STYLE_IMPACT},
  };
  for (const auto &c : cases) {
    const VfxSpec s = vfxForMove(c.moveId, TY_NORMAL);
    CHECK_EQ(s.id, c.expectedId);
    CHECK_EQ(s.style, c.expectedStyle);
  }
}

TEST(battle_vfx, standard_attack_and_non_move_events) {
  const VfxSpec stdFire = vfxForMove(BATTLE_MOVE_STD, TY_FIRE);
  CHECK_EQ(stdFire.id, (uint8_t)(VFX_PHYS_BASE + TY_FIRE));
  CHECK_EQ(stdFire.style, VFX_STYLE_IMPACT);

  const VfxSpec stdBad = vfxForMove(BATTLE_MOVE_STD, TY_COUNT + 5);
  CHECK_EQ(stdBad.id, (uint8_t)VFX_PHYS_BASE);
  CHECK_EQ(stdBad.style, VFX_STYLE_IMPACT);

  BattleLog log = {};
  log.ev[0] = {0, 0xff, BE_START, 0};
  log.ev[1] = {0, 0xff, BE_WEATHER, BW_RAIN};
  log.ev[2] = {1, 0x00, BE_WEATHER, BW_SUN};
  log.ev[3] = {1, 0x01, BE_TERRAIN, BT_ELECTRIC};
  log.ev[4] = {1, 0x30, BE_BLOCK, EFF_PROTECT};
  log.ev[5] = {1, 0x00, BE_HEAL, 120};
  log.ev[6] = {1, 0x30, BE_STATUS, BS_POISON};
  log.ev[7] = {1, 0x30, BE_STATUS, BS_FREEZE};
  log.ev[8] = {1, 0x00, BE_STATUS_SKIP, BS_PARALYSIS};
  log.ev[9] = {1, 0x00, BE_RECHARGE, 150};
  log.ev[10] = {1, 0xf0, BE_TIMER_END, EFF_RAIN};
  log.ev[11] = {2, 0x30, BE_ATTACK + 4, 80};
  log.ev[12] = {2, 0x30, BE_MOVE, 13};
  log.ev[13] = {2, 0xff, BE_END, 0};
  log.n = 14;

  CHECK_EQ(vfxForAction(log, 0, TY_NORMAL).id, VFX_NONE);
  CHECK_EQ(vfxForAction(log, 1, TY_NORMAL).id, VFX_NONE);
  CHECK_EQ(vfxForAction(log, 2, TY_NORMAL).id, VFX_WEATHER);
  CHECK_EQ(vfxForAction(log, 3, TY_NORMAL).id, VFX_TERRAIN);
  CHECK_EQ(vfxForAction(log, 4, TY_NORMAL).id, VFX_SHIELD);
  CHECK_EQ(vfxForAction(log, 5, TY_NORMAL).id, VFX_HEAL);
  CHECK_EQ(vfxForAction(log, 6, TY_NORMAL).id, VFX_ST_POISON);
  CHECK_EQ(vfxForAction(log, 7, TY_NORMAL).id, VFX_ST_FREEZE);
  CHECK_EQ(vfxForAction(log, 8, TY_NORMAL).id, VFX_NONE);
  CHECK_EQ(vfxForAction(log, 9, TY_NORMAL).id, VFX_NONE);
  CHECK_EQ(vfxForAction(log, 10, TY_NORMAL).id, VFX_NONE);
  const VfxSpec atk = vfxForAction(log, 11, TY_NORMAL);
  CHECK_EQ(atk.id, VFX_SIG_FLAMETHROWER);
  CHECK_EQ(atk.style, VFX_STYLE_PROJECTILE);
  CHECK_EQ(vfxForAction(log, 13, TY_NORMAL).id, VFX_NONE);
  CHECK_EQ(vfxForAction(log, 99, TY_NORMAL).id, VFX_NONE);
}

TEST(battle_vfx, pack_header_validation) {
  std::vector<uint8_t> buf(VFX_FILE_SIZE, 0);
  buf[0] = 'V'; buf[1] = 'F'; buf[2] = 'X'; buf[3] = '1';
  buf[4] = VFX_COUNT & 0xFF;
  buf[5] = (VFX_COUNT >> 8) & 0xFF;
  buf[6] = VFX_W;
  buf[7] = VFX_H;
  buf[8] = VFX_FRAMES;
  buf[9] = 4;

  CHECK(vfxPackValid(buf.data(), buf.size()));
  CHECK(!vfxPackValid(nullptr, buf.size()));
  CHECK(!vfxPackValid(buf.data(), buf.size() - 1));
  CHECK(!vfxPackValid(buf.data(), buf.size() + 1));

  buf[0] = 'X';
  CHECK(!vfxPackValid(buf.data(), buf.size()));
  buf[0] = 'V';

  buf[4] = 59;
  CHECK(!vfxPackValid(buf.data(), buf.size()));
  buf[4] = VFX_COUNT;

  buf[9] = 8;
  CHECK(!vfxPackValid(buf.data(), buf.size()));
  buf[9] = 4;
  CHECK(vfxPackValid(buf.data(), buf.size()));
}

TEST(battle_vfx, eval_pos_interpolates_and_guards_bounds) {
  int x = -1, y = -1;
  uint8_t frame = 99;

  CHECK(!vfxEvalPos(VFX_STYLE_PROJECTILE, 10, 20, 110, 120, 0, 0, x, y, frame));
  CHECK(!vfxEvalPos(VFX_STYLE_PROJECTILE, 10, 20, 110, 120, 500, 500, x, y, frame));

  CHECK(vfxEvalPos(VFX_STYLE_PROJECTILE, 10, 20, 110, 120, 0, 1000, x, y, frame));
  CHECK_EQ(x, 10);
  CHECK_EQ(y, 20);
  CHECK_EQ(frame, (uint8_t)0);

  CHECK(vfxEvalPos(VFX_STYLE_PROJECTILE, 10, 20, 110, 120, 350, 1000, x, y, frame));
  CHECK(x > 10 && x < 110);
  CHECK(y > 20 && y < 120);
  CHECK(frame <= 2);

  CHECK(vfxEvalPos(VFX_STYLE_PROJECTILE, 10, 20, 110, 120, 700, 1000, x, y, frame));
  CHECK_EQ(x, 110);
  CHECK_EQ(y, 120);
  CHECK_EQ(frame, (uint8_t)3);

  CHECK(vfxEvalPos(VFX_STYLE_PROJECTILE, 50, 60, 50, 60, 200, 1000, x, y, frame));
  CHECK_EQ(x, 50);
  CHECK_EQ(y, 60);

  CHECK(vfxEvalPos(VFX_STYLE_IMPACT, 10, 20, 110, 120, 0, 400, x, y, frame));
  CHECK_EQ(x, 110);
  CHECK_EQ(y, 120);
  CHECK_EQ(frame, (uint8_t)0);

  CHECK(vfxEvalPos(VFX_STYLE_AURA, 10, 20, 110, 120, 350, 400, x, y, frame));
  CHECK_EQ(x, 110);
  CHECK_EQ(y, 120);
  CHECK_EQ(frame, (uint8_t)3);
}

TEST(battle_vfx, action_ms_applies_500ms_floor_only_when_loaded) {
  CHECK_EQ(vfxReplayActionMs(1000, false), (uint16_t)120);
  CHECK_EQ(vfxReplayActionMs(1000, true),  (uint16_t)500);
  CHECK_EQ(vfxReplayActionMs(40, true),    (uint16_t)600);
  CHECK_EQ(vfxReplayActionMs(10, true),    (uint16_t)1200);
}
