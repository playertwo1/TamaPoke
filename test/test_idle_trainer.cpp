#include "framework.h"
#include "../idle_trainer.h"

TEST(idle_trainer, hash_reference_values) {
  // seed 0: 0x9e3779b9 -> mix1 0x936dd45a -> mix2 0x92cabdc4 -> 0x92ca2f0e
  CHECK_EQ(idleHash(0), 0x92ca2f0eu);
  CHECK_EQ(idleHash(1), 0x96a0f96bu);
  CHECK(idleHash(0) != idleHash(1));
}

TEST(idle_trainer, three_distinct_eligible_dex_in_region) {
  for (uint8_t region = 0; region < REGION_COUNT; ++region) {
    for (uint32_t seed = 1; seed <= 500; ++seed) {
      int16_t out[3];
      idleTrainer(region, seed, out);
      for (int i = 0; i < 3; ++i) {
        CHECK(out[i] >= REGIONS[region].first && out[i] <= REGIONS[region].last);
        CHECK(idleTrainerOk(region, out[i]));
      }
      CHECK(out[0] != out[1] && out[0] != out[2] && out[1] != out[2]);
    }
  }
}

TEST(idle_trainer, same_region_and_seed_give_same_trainer) {
  for (uint8_t region = 0; region < REGION_COUNT; ++region) {
    for (uint32_t seed = 1; seed <= 500; ++seed) {
      int16_t a[3], b[3];
      idleTrainer(region, seed, a);
      idleTrainer(region, seed, b);
      CHECK(a[0] == b[0] && a[1] == b[1] && a[2] == b[2]);
    }
  }
}

TEST(idle_trainer, different_seeds_give_different_trainers) {
  for (uint8_t region = 0; region < REGION_COUNT; ++region) {
    int16_t first[3];
    idleTrainer(region, 1, first);
    bool varied = false;
    for (uint32_t seed = 2; seed <= 500 && !varied; ++seed) {
      int16_t out[3];
      idleTrainer(region, seed, out);
      varied = out[0] != first[0] || out[1] != first[1] || out[2] != first[2];
    }
    CHECK(varied);
  }
}

TEST(idle_trainer, invalid_region_gives_zeros) {
  int16_t out[3] = {7, 7, 7};
  idleTrainer(REGION_COUNT, 42, out);
  CHECK_EQ(out[0], 0);
  CHECK_EQ(out[1], 0);
  CHECK_EQ(out[2], 0);
  idleTrainer(0xFF, 42, out);
  CHECK_EQ(out[0], 0);
  CHECK_EQ(out[1], 0);
  CHECK_EQ(out[2], 0);
}
