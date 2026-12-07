#include "framework.h"
#include "../battle_moves_var.h"

TEST(F10I_Var, WeightTableRealValues) {
  CHECK_EQ(BATTLE_WEIGHT_HG[0], (uint16_t)0);
  CHECK_EQ(bmvWeightHg(92), (uint16_t)1);      // Gastly = 0.1 kg = 1 hg
  CHECK_EQ(bmvWeightHg(143), (uint16_t)4600);  // Snorlax = 460.0 kg = 4600 hg
  CHECK_EQ(bmvWeightHg(790), (uint16_t)9999);  // Cosmoem = 999.9 kg = 9999 hg
  CHECK_EQ(bmvWeightHg(797), (uint16_t)9999);  // Celesteela = 999.9 kg = 9999 hg
  CHECK_EQ(bmvWeightHg(0), (uint16_t)0);
  CHECK_EQ(bmvWeightHg(DEX_COUNT + 1), (uint16_t)0);
}

TEST(F10I_Var, WeightMoves) {
  // Grass Knot / Low Kick
  CHECK_EQ(bmvPowerWeightTarget(bmvWeightHg(92)), 20);    // Gastly (1 hg < 100)
  CHECK_EQ(bmvPowerWeightTarget(100), 40);
  CHECK_EQ(bmvPowerWeightTarget(250), 60);
  CHECK_EQ(bmvPowerWeightTarget(500), 80);
  CHECK_EQ(bmvPowerWeightTarget(1000), 100);
  CHECK_EQ(bmvPowerWeightTarget(bmvWeightHg(143)), 120);  // Snorlax (4600 hg >= 2000)
  CHECK_EQ(bmvPowerWeightTarget(bmvWeightHg(797)), 120);  // Celesteela (9999 hg >= 2000)

  // Heavy Slam / Heat Crash
  CHECK_EQ(bmvPowerWeightRatio(500, 100), 120);  // 5x
  CHECK_EQ(bmvPowerWeightRatio(400, 100), 100);  // 4x
  CHECK_EQ(bmvPowerWeightRatio(300, 100), 80);   // 3x
  CHECK_EQ(bmvPowerWeightRatio(200, 100), 60);   // 2x
  CHECK_EQ(bmvPowerWeightRatio(199, 100), 40);   // < 2x
  CHECK_EQ(bmvPowerWeightRatio(500, 0), 40);     // div-by-zero guard
}

TEST(F10I_Var, RemainingHpMoves) {
  // Flail / Reversal (6 faixas: 200, 150, 100, 80, 40, 20)
  CHECK_EQ(bmvPowerFlail(1, 100), 200);    // p = 0
  CHECK_EQ(bmvPowerFlail(10, 100), 150);   // p = 4
  CHECK_EQ(bmvPowerFlail(20, 100), 100);   // p = 9
  CHECK_EQ(bmvPowerFlail(35, 100), 80);    // p = 16
  CHECK_EQ(bmvPowerFlail(50, 100), 40);    // p = 24
  CHECK_EQ(bmvPowerFlail(100, 100), 20);   // p = 48
  CHECK_EQ(bmvPowerFlail(50, 0), 20);

  // Eruption / Water Spout
  CHECK_EQ(bmvPowerEruption(100, 100), 150);
  CHECK_EQ(bmvPowerEruption(50, 100), 75);
  CHECK_EQ(bmvPowerEruption(1, 500), 1);
  CHECK_EQ(bmvPowerEruption(0, 100), 1);

  // Crush Grip / Wring Out
  CHECK_EQ(bmvPowerCrushGrip(100, 100), 120);
  CHECK_EQ(bmvPowerCrushGrip(50, 100), 60);
  CHECK_EQ(bmvPowerCrushGrip(1, 500), 1);
}

TEST(F10I_Var, SpeedMoves) {
  // Gyro Ball
  CHECK_EQ(bmvPowerGyroBall(50, 100), 50);
  CHECK_EQ(bmvPowerGyroBall(10, 100), 150);  // capped at 150
  CHECK_EQ(bmvPowerGyroBall(200, 5), 1);     // floored at 1
  CHECK_EQ(bmvPowerGyroBall(0, 100), 150);

  // Electro Ball
  CHECK_EQ(bmvPowerElectroBall(400, 100), 150);
  CHECK_EQ(bmvPowerElectroBall(300, 100), 120);
  CHECK_EQ(bmvPowerElectroBall(200, 100), 80);
  CHECK_EQ(bmvPowerElectroBall(100, 100), 60);
  CHECK_EQ(bmvPowerElectroBall(99, 100), 40);
  CHECK_EQ(bmvPowerElectroBall(100, 0), 150);
}

TEST(F10I_Var, StatusAndHpConditionMoves) {
  CHECK_EQ(bmvPowerStatus(BMV_FACADE, 70, BS_BURN, BS_NONE, 100, 100), 140);
  CHECK_EQ(bmvPowerStatus(BMV_FACADE, 70, BS_POISON, BS_NONE, 100, 100), 140);
  CHECK_EQ(bmvPowerStatus(BMV_FACADE, 70, BS_PARALYSIS, BS_NONE, 100, 100), 140);
  CHECK_EQ(bmvPowerStatus(BMV_FACADE, 70, BS_SLEEP, BS_NONE, 100, 100), 70);
  CHECK_EQ(bmvPowerStatus(BMV_FACADE, 70, BS_NONE, BS_NONE, 100, 100), 70);

  CHECK_EQ(bmvPowerStatus(BMV_HEX, 65, BS_NONE, BS_SLEEP, 100, 100), 130);
  CHECK_EQ(bmvPowerStatus(BMV_HEX, 65, BS_NONE, BS_NONE, 100, 100), 65);

  CHECK_EQ(bmvPowerStatus(BMV_VENOSHOCK, 65, BS_NONE, BS_POISON, 100, 100), 130);
  CHECK_EQ(bmvPowerStatus(BMV_VENOSHOCK, 65, BS_NONE, BS_BURN, 100, 100), 65);

  CHECK_EQ(bmvPowerStatus(BMV_BRINE, 65, BS_NONE, BS_NONE, 50, 100), 130);
  CHECK_EQ(bmvPowerStatus(BMV_BRINE, 65, BS_NONE, BS_NONE, 51, 100), 65);

  CHECK_EQ(bmvPowerStatus(BMV_SMELLING_SALTS, 70, BS_NONE, BS_PARALYSIS, 100, 100), 140);
  CHECK_EQ(bmvPowerStatus(BMV_WAKE_UP_SLAP, 70, BS_NONE, BS_SLEEP, 100, 100), 140);
  CHECK_EQ(bmvPowerStatus(BMV_DREAM_EATER, 100, BS_NONE, BS_SLEEP, 100, 100), 100);
  CHECK_EQ(bmvPowerStatus(BMV_DREAM_EATER, 100, BS_NONE, BS_NONE, 100, 100), 0);
  CHECK_EQ(bmvPowerStatus(BMV_SNORE, 50, BS_SLEEP, BS_NONE, 100, 100), 50);
  CHECK_EQ(bmvPowerStatus(BMV_SNORE, 50, BS_NONE, BS_NONE, 100, 100), 0);
}

TEST(F10I_Var, WeatherAndTerrainMoves) {
  CHECK_EQ(bmvWeatherBallType(BMV_WX_NONE), (uint8_t)TY_NORMAL);
  CHECK_EQ(bmvWeatherBallPower(BMV_WX_NONE), 50);
  CHECK_EQ(bmvWeatherBallType(BMV_WX_RAIN), (uint8_t)TY_WATER);
  CHECK_EQ(bmvWeatherBallPower(BMV_WX_RAIN), 100);
  CHECK_EQ(bmvWeatherBallType(BMV_WX_SUN), (uint8_t)TY_FIRE);
  CHECK_EQ(bmvWeatherBallType(BMV_WX_SNOW), (uint8_t)TY_ICE);
  CHECK_EQ(bmvWeatherBallType(BMV_WX_STORM), (uint8_t)TY_ELECTRIC);

  CHECK_EQ(bmvTerrainPulseType(BMV_TERRAIN_NONE), (uint8_t)TY_NORMAL);
  CHECK_EQ(bmvTerrainPulsePower(BMV_TERRAIN_NONE), 50);
  CHECK_EQ(bmvTerrainPulseType(BMV_TERRAIN_ELECTRIC), (uint8_t)TY_ELECTRIC);
  CHECK_EQ(bmvTerrainPulsePower(BMV_TERRAIN_ELECTRIC), 100);
  CHECK_EQ(bmvTerrainPulseType(BMV_TERRAIN_GRASSY), (uint8_t)TY_GRASS);
  CHECK_EQ(bmvTerrainPulseType(BMV_TERRAIN_MISTY), (uint8_t)TY_FAIRY);
  CHECK_EQ(bmvTerrainPulseType(BMV_TERRAIN_PSYCHIC), (uint8_t)TY_PSYCHIC);

  CHECK_EQ(bmvPowerRisingVoltage(BMV_TERRAIN_ELECTRIC, 70), 140);
  CHECK_EQ(bmvPowerRisingVoltage(BMV_TERRAIN_NONE, 70), 70);
  CHECK_EQ(bmvPowerExpandingForce(BMV_TERRAIN_PSYCHIC, 80), 120);
  CHECK_EQ(bmvPowerExpandingForce(BMV_TERRAIN_NONE, 80), 80);
  CHECK_EQ(bmvPowerPsyblade(BMV_TERRAIN_ELECTRIC, 80), 120);
  CHECK_EQ(bmvPowerHydroSteam(BMV_WX_SUN, 80), 120);
  CHECK_EQ(bmvPowerHydroSteam(BMV_WX_NONE, 80), 80);
}

TEST(F10I_Var, StagesAndAcrobatics) {
  int8_t st[5] = {2, -1, 1, 0, 2};
  CHECK_EQ(bmvPowerStoredPower(st, 20), 120);  // 20 + 20 * (2+1+2)
  CHECK_EQ(bmvPowerPunishment(st), 160);       // 60 + 20 * 5
  int8_t maxSt[5] = {2, 2, 2, 2, 2};
  CHECK_EQ(bmvPowerPunishment(maxSt), 200);    // capped at 200

  CHECK_EQ(bmvPowerAcrobatics(0, 55), 110);
  CHECK_EQ(bmvPowerAcrobatics(1, 55), 55);
}

TEST(F10I_Var, FixedAndFractionDamage) {
  // Fixed damage
  CHECK_EQ(bmvFixedDamage(BMV_FIXED_LEVEL, 50, 4, 0), 50);
  CHECK_EQ(bmvFixedDamage(BMV_FIXED_LEVEL, 50, 0, 0), 0);   // type immunity
  CHECK_EQ(bmvFixedDamage(BMV_FIXED_20, 50, 4, 0), 20);
  CHECK_EQ(bmvFixedDamage(BMV_FIXED_40, 50, 4, 0), 40);
  CHECK_EQ(bmvFixedDamage(BMV_PSYWAVE, 50, 4, 0), 25);      // 50 * 50 / 100
  CHECK_EQ(bmvFixedDamage(BMV_PSYWAVE, 50, 4, 100), 75);    // 50 * 150 / 100
  CHECK_EQ(bmvFixedDamage(BMV_PSYWAVE, 1, 4, 0), 1);        // min 1

  // Fraction of HP
  CHECK_EQ(bmvFractionDamage(BMV_HALF_HP, 100, 151, 4), 75);
  CHECK_EQ(bmvFractionDamage(BMV_HALF_HP, 100, 1, 4), 1);   // min 1
  CHECK_EQ(bmvFractionDamage(BMV_HALF_HP, 100, 100, 0), 0); // immune
  CHECK_EQ(bmvFractionDamage(BMV_THREE_QUARTER_HP, 100, 100, 4), 75);
  CHECK_EQ(bmvFractionDamage(BMV_ENDEAVOR, 30, 100, 4), 70);
  CHECK_EQ(bmvFractionDamage(BMV_ENDEAVOR, 100, 30, 4), 0);
  CHECK_EQ(bmvFractionDamage(BMV_FINAL_GAMBIT, 85, 100, 4), 85);
}

TEST(F10I_Var, CounterFalseSwipeAndOhko) {
  // Counter / Mirror Coat / Metal Burst
  CHECK_EQ(bmvCounterDamage(BMV_COUNTER, 45, false, 4), 90);
  CHECK_EQ(bmvCounterDamage(BMV_COUNTER, 45, true, 4), 0);
  CHECK_EQ(bmvCounterDamage(BMV_MIRROR_COAT, 45, true, 4), 90);
  CHECK_EQ(bmvCounterDamage(BMV_MIRROR_COAT, 45, false, 4), 0);
  CHECK_EQ(bmvCounterDamage(BMV_METAL_BURST, 40, true, 4), 60);
  CHECK_EQ(bmvCounterDamage(BMV_COUNTER, 0, false, 4), 0);
  CHECK_EQ(bmvCounterDamage(BMV_COUNTER, 45, false, 0), 0);

  // False Swipe
  CHECK_EQ(bmvClampFalseSwipe(120, 80), 79);
  CHECK_EQ(bmvClampFalseSwipe(80, 80), 79);
  CHECK_EQ(bmvClampFalseSwipe(50, 80), 50);
  CHECK_EQ(bmvClampFalseSwipe(10, 1), 0);
  CHECK_EQ(bmvClampFalseSwipe(10, 0), 0);

  // OHKO accuracy
  CHECK_EQ(bmvOhkoAcc(50, 50, EFF_NONE, 4), 30);
  CHECK_EQ(bmvOhkoAcc(70, 50, EFF_NONE, 4), 50);
  CHECK_EQ(bmvOhkoAcc(49, 50, EFF_NONE, 4), 0);
  CHECK_EQ(bmvOhkoAcc(70, 50, EFF_STURDY, 4), 0);
  CHECK_EQ(bmvOhkoAcc(70, 50, EFF_NONE, 0), 0);
  CHECK_EQ(bmvOhkoAcc(100, 1, EFF_NONE, 4), 100);
}
