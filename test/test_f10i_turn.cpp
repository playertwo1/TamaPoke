// Fatia I.2c: testes unitarios para battle_moves_turn.h
// Cobre: auto-KO, golpes de 2 turnos/carga, ataques futuros, aprisionamento e multigolpes especiais.
#include "framework.h"
#include "../battle_moves_turn.h"

TEST(f10i_turn, autoko_misty_explosion_bonus_e_sacrificio) {
  CHECK(bmtIsAutoKo(BMT_AUTOKO));
  CHECK(bmtIsAutoKo(BMT_AUTOKO_MISTY));
  CHECK(!bmtIsAutoKo(BMT_CHARGE_BASIC));

  // Explosion / Self-Destruct nao ganham bonus de Misty Terrain
  CHECK_EQ(bmtAutoKoPower(BMT_AUTOKO, 250, BMT_TERRAIN_MISTY), 250);
  // Misty Explosion ganha 1,5x em BMT_TERRAIN_MISTY e mantem 100 fora dele
  CHECK_EQ(bmtAutoKoPower(BMT_AUTOKO_MISTY, 100, BMT_TERRAIN_NONE), 100);
  CHECK_EQ(bmtAutoKoPower(BMT_AUTOKO_MISTY, 100, BMT_TERRAIN_ELECTRIC), 100);
  CHECK_EQ(bmtAutoKoPower(BMT_AUTOKO_MISTY, 100, BMT_TERRAIN_MISTY), 150);

  // Sacrificio zera HP mesmo se errar, exceto se bloqueado por Protect
  uint16_t hp = 180;
  CHECK(!bmtAutoKoSelfSacrifice(hp, true));
  CHECK_EQ(hp, 180);
  CHECK(bmtAutoKoSelfSacrifice(hp, false));
  CHECK_EQ(hp, 0);
  CHECK(!bmtAutoKoSelfSacrifice(hp, false)); // ja caido

  // Regra de empate: lado 0 perde se ambos caem
  CHECK_EQ(bmtAutoKoBothFaintedWinner(0, 0), 1);
  CHECK_EQ(bmtAutoKoBothFaintedWinner(0, 1), 1);
  CHECK_EQ(bmtAutoKoBothFaintedWinner(1, 0), 0);
  CHECK_EQ(bmtAutoKoBothFaintedWinner(1, 1), 2);
}

TEST(f10i_turn, dois_turnos_semi_invulnerabilidade) {
  CHECK_EQ(bmtInvulnOf(BMT_CHARGE_FLY), BMT_INV_AIR);
  CHECK_EQ(bmtInvulnOf(BMT_CHARGE_DIG), BMT_INV_GROUND);
  CHECK_EQ(bmtInvulnOf(BMT_CHARGE_DIVE), BMT_INV_WATER);
  CHECK_EQ(bmtInvulnOf(BMT_CHARGE_SHADOW), BMT_INV_SHADOW);
  CHECK_EQ(bmtInvulnOf(BMT_CHARGE_BASIC), BMT_INV_NONE);

  CHECK(bmtCanHitInvuln(BMT_INV_NONE, false));
  CHECK(!bmtCanHitInvuln(BMT_INV_AIR, false));
  CHECK(!bmtCanHitInvuln(BMT_INV_GROUND, false));
  CHECK(!bmtCanHitInvuln(BMT_INV_WATER, false));
  CHECK(!bmtCanHitInvuln(BMT_INV_SHADOW, false));
  CHECK(bmtCanHitInvuln(BMT_INV_AIR, true));

  BmtChargeState cs = { 0xFFFFu, BMT_NONE, BMT_INV_NONE };
  int8_t stage[5] = {};
  CHECK(!bmtStartCharge(cs, 42, BMT_CHARGE_FLY, BMT_WX_NONE, stage));
  CHECK_EQ(cs.move, 42);
  CHECK_EQ(cs.invuln, BMT_INV_AIR);
  CHECK(!bmtCanHitInvuln(cs.invuln, false));

  CHECK_EQ(bmtResolveCharge(cs, stage), 42);
  CHECK_EQ(cs.move, 0xFFFFu);
  CHECK_EQ(cs.invuln, BMT_INV_NONE);
}

TEST(f10i_turn, dois_turnos_solar_beam_e_clima) {
  BmtChargeState cs = { 0xFFFFu, BMT_NONE, BMT_INV_NONE };
  int8_t stage[5] = {};

  // Clima normal: carrega no turno 1 e resolve no turno 2
  CHECK(!bmtStartCharge(cs, 76, BMT_CHARGE_SOLAR, BMT_WX_NONE, stage));
  CHECK_EQ(cs.move, 76);
  CHECK_EQ(bmtResolveCharge(cs, stage), 76);

  // Sol (BMT_WX_SUN): dispara imediato no turno 1
  CHECK(bmtStartCharge(cs, 76, BMT_CHARGE_SOLAR, BMT_WX_SUN, stage));
  CHECK_EQ(cs.move, 0xFFFFu);

  // Meia forca na chuva, neve ou tempestade/areia
  CHECK_EQ(bmtChargeWeatherPower(BMT_CHARGE_SOLAR, 120, BMT_WX_NONE), 120);
  CHECK_EQ(bmtChargeWeatherPower(BMT_CHARGE_SOLAR, 120, BMT_WX_SUN), 120);
  CHECK_EQ(bmtChargeWeatherPower(BMT_CHARGE_SOLAR, 120, BMT_WX_RAIN), 60);
  CHECK_EQ(bmtChargeWeatherPower(BMT_CHARGE_SOLAR, 120, BMT_WX_SNOW), 60);
  CHECK_EQ(bmtChargeWeatherPower(BMT_CHARGE_SOLAR, 120, BMT_WX_STORM), 60);
}

TEST(f10i_turn, dois_turnos_bonus_carga_e_resolucao) {
  BmtChargeState cs = { 0xFFFFu, BMT_NONE, BMT_INV_NONE };

  // Skull Bash: +1 Def na carga
  int8_t s1[5] = {};
  CHECK(!bmtStartCharge(cs, 100, BMT_CHARGE_SKULL_BASH, BMT_WX_NONE, s1));
  CHECK_EQ(s1[1], 1);
  CHECK_EQ(bmtResolveCharge(cs, s1), 100);
  CHECK_EQ(s1[1], 1);

  // Meteor Beam: +1 SpA na carga
  int8_t s2[5] = {};
  CHECK(!bmtStartCharge(cs, 101, BMT_CHARGE_METEOR, BMT_WX_NONE, s2));
  CHECK_EQ(s2[2], 1);
  CHECK_EQ(bmtResolveCharge(cs, s2), 101);

  // Electro Shot: +1 SpA na carga; instantaneo na chuva (BMT_WX_RAIN)
  int8_t s3[5] = {};
  CHECK(!bmtStartCharge(cs, 102, BMT_CHARGE_ELECTRO, BMT_WX_NONE, s3));
  CHECK_EQ(s3[2], 1);
  CHECK_EQ(bmtResolveCharge(cs, s3), 102);
  int8_t s3Rain[5] = {};
  CHECK(bmtStartCharge(cs, 102, BMT_CHARGE_ELECTRO, BMT_WX_RAIN, s3Rain));
  CHECK_EQ(s3Rain[2], 1);
  CHECK_EQ(cs.move, 0xFFFFu);

  // Geomancy: sem bonus na carga; +2 SpA/SpD/Spe na resolucao (teto +2)
  int8_t s4[5] = {};
  CHECK(!bmtStartCharge(cs, 103, BMT_CHARGE_GEOMANCY, BMT_WX_NONE, s4));
  CHECK_EQ(s4[2], 0);
  CHECK_EQ(s4[3], 0);
  CHECK_EQ(s4[4], 0);
  CHECK_EQ(bmtResolveCharge(cs, s4), 103);
  CHECK_EQ(s4[2], 2);
  CHECK_EQ(s4[3], 2);
  CHECK_EQ(s4[4], 2);
}

TEST(f10i_turn, ataques_futuros_future_sight_doom_desire) {
  BmtFutureSlot fs = { 0, 0, 0xFFFFu };
  CHECK(bmtFutureStart(fs, 2, 248));
  CHECK_EQ(fs.turns, 2);
  CHECK_EQ(fs.srcSlot, 3);
  // Nao permite empilhar outro enquanto pendente
  CHECK(!bmtFutureStart(fs, 1, 353));

  uint16_t outMove = 0xFFFFu;
  uint8_t outSlot = 0;
  // Turno 1: decrementa para 1, ainda nao atinge
  CHECK(!bmtFutureTick(fs, outMove, outSlot));
  CHECK_EQ(fs.turns, 1);
  // Turno 2: atinge e limpa estado
  CHECK(bmtFutureTick(fs, outMove, outSlot));
  CHECK_EQ(outMove, 248);
  CHECK_EQ(outSlot, 2);
  CHECK_EQ(fs.turns, 0);
  CHECK_EQ(fs.srcSlot, 0);
}

TEST(f10i_turn, aprisionamento_duracao_e_dano_residual) {
  uint32_t rng = 12345u;
  int seen4 = 0, seen5 = 0;
  for (int i = 0; i < 40; ++i) {
    const uint8_t d = bmtTrapDuration(rng);
    CHECK(d == 4 || d == 5);
    if (d == 4) ++seen4;
    if (d == 5) ++seen5;
  }
  CHECK(seen4 > 0 && seen5 > 0);

  // Dano minimo 1 mesmo com maxHp < 8
  CHECK_EQ(bmtTrapDamage(5), 1);
  CHECK_EQ(bmtTrapDamage(160), 20);

  uint8_t trap = 0;
  uint32_t seed = 9u;
  CHECK(bmtTrapApply(trap, 1, seed));
  const uint8_t totalTurns = bmtTrapTurns(trap);
  CHECK(totalTurns == 4 || totalTurns == 5);
  CHECK_EQ(bmtTrapBy(trap), 2);
  // Nao sobrescreve se ja preso
  CHECK(!bmtTrapApply(trap, 2, seed));

  uint16_t hp = 160;
  for (uint8_t t = 0; t < totalTurns; ++t) {
    const uint16_t dealt = bmtTrapTick(trap, hp, 160, true);
    CHECK_EQ(dealt, 20);
  }
  CHECK_EQ(hp, uint16_t(160 - totalTurns * 20));
  CHECK_EQ(trap, 0);

  // Encerra se o lancador cair
  uint8_t trap2 = bmtTrapPack(4, 0);
  uint16_t hp2 = 160;
  CHECK_EQ(bmtTrapTick(trap2, hp2, 160, false), 0);
  CHECK_EQ(hp2, 160);
  CHECK_EQ(trap2, 0);
}

TEST(f10i_turn, multigolpes_especiais_triple_surging_population) {
  uint32_t rng = 777u;

  // Triple Kick: 10/20/30 com precisao 100%
  const BmtMultiHitResult tk = bmtRollMultiHits(BMT_TRIPLE_KICK, 10, 100, rng);
  CHECK_EQ(tk.hits, 3);
  CHECK_EQ(tk.hitPowers[0], 10);
  CHECK_EQ(tk.hitPowers[1], 20);
  CHECK_EQ(tk.hitPowers[2], 30);
  CHECK(!tk.crits[0]);

  // Triple Axel: 20/40/60 com precisao 100%
  const BmtMultiHitResult ta100 = bmtRollMultiHits(BMT_TRIPLE_AXEL, 20, 100, rng);
  CHECK_EQ(ta100.hits, 3);
  CHECK_EQ(ta100.hitPowers[0], 20);
  CHECK_EQ(ta100.hitPowers[1], 40);
  CHECK_EQ(ta100.hitPowers[2], 60);

  // Triple Axel com precisao 90%: pode parar antes de 3 acertos de forma deterministica
  int partial = 0;
  for (uint32_t s = 1; s <= 100; ++s) {
    uint32_t sr = s;
    const BmtMultiHitResult ta90 = bmtRollMultiHits(BMT_TRIPLE_AXEL, 20, 90, sr);
    CHECK(ta90.hits <= 3);
    if (ta90.hits < 3) ++partial;
    for (uint8_t i = 0; i < ta90.hits; ++i) {
      CHECK_EQ(ta90.hitPowers[i], uint16_t(20 * (i + 1)));
    }
  }
  CHECK(partial > 0);

  // Surging Strikes: 3 acertos com critico garantido
  const BmtMultiHitResult ss = bmtRollMultiHits(BMT_SURGING_STRIKES, 25, 100, rng);
  CHECK_EQ(ss.hits, 3);
  for (uint8_t i = 0; i < 3; ++i) {
    CHECK_EQ(ss.hitPowers[i], 25);
    CHECK(ss.crits[i]);
  }

  // Population Bomb: ate 10 acertos com precisao 100%, ou para no primeiro erro com 90%
  const BmtMultiHitResult pb100 = bmtRollMultiHits(BMT_POPULATION_BOMB, 20, 100, rng);
  CHECK_EQ(pb100.hits, 10);
  CHECK_EQ(pb100.hitPowers[9], 20);

  int pbStoppedEarly = 0;
  for (uint32_t s = 1; s <= 50; ++s) {
    uint32_t sr = s;
    const BmtMultiHitResult pb90 = bmtRollMultiHits(BMT_POPULATION_BOMB, 20, 90, sr);
    CHECK(pb90.hits <= 10);
    if (pb90.hits < 10) ++pbStoppedEarly;
  }
  CHECK(pbStoppedEarly > 0);
}
