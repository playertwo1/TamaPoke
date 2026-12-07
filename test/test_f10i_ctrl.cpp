// Fatia I.2d: testes unitarios para battle_moves_ctrl.h
// Cobre: hazards, Substitute, Leech Seed, Wish, Protect/Endure, Encore/Disable/Taunt,
// Haze/Belly Drum, Perish Song/Destiny Bond/Curse, confusao, Knock Off/Trick e adaptacoes 3v3.
#include "framework.h"
#include "../battle_moves_ctrl.h"

TEST(f10i_ctrl, hazards_aplicacao_limpeza_e_ativacao) {
  uint8_t hazards = 0;
  CHECK(bmcApplyHazard(hazards, BMC_STEALTH_ROCK));
  CHECK(!bmcApplyHazard(hazards, BMC_STEALTH_ROCK));  // idempotente

  CHECK(bmcApplyHazard(hazards, BMC_SPIKES));
  CHECK(bmcApplyHazard(hazards, BMC_SPIKES));
  CHECK(bmcApplyHazard(hazards, BMC_SPIKES));
  CHECK(!bmcApplyHazard(hazards, BMC_SPIKES));        // maximo 3 camadas

  CHECK(bmcApplyHazard(hazards, BMC_TOXIC_SPIKES));
  CHECK(bmcApplyHazard(hazards, BMC_TOXIC_SPIKES));
  CHECK(!bmcApplyHazard(hazards, BMC_TOXIC_SPIKES));  // maximo 2 camadas

  CHECK(bmcApplyHazard(hazards, BMC_STICKY_WEB));
  CHECK(!bmcApplyHazard(hazards, BMC_STICKY_WEB));

  BmcSideHazards h = bmcUnpackHazards(hazards);
  CHECK_EQ(h.spikes, 3);
  CHECK_EQ(h.toxicSpikes, 2);
  CHECK(h.stealthRock);
  CHECK(h.stickyWeb);

  // Dano Stealth Rock: 1x (4/32 = 1/8), 2x (8/32 = 1/4), 4x (16/32 = 1/2)
  CHECK_EQ(bmcStealthRockDamage(160, 4), (uint16_t)20);
  CHECK_EQ(bmcStealthRockDamage(160, 8), (uint16_t)40);
  CHECK_EQ(bmcStealthRockDamage(160, 16), (uint16_t)80);

  // Spikes: 3 camadas = 1/4, Voador e imune
  CHECK_EQ(bmcSpikesDamage(160, 3, BMC_TY_NORMAL, BMC_TY_NONE), (uint16_t)40);
  CHECK_EQ(bmcSpikesDamage(160, 3, BMC_TY_FLYING, BMC_TY_NONE), (uint16_t)0);

  // Ativacao no alvo normal (160 HP, Stealth Rock 1x = 20 + Spikes 3 = 40 -> 60 dmg, veneno, -1 Vel)
  uint16_t hp = 160;
  int8_t spe = 0;
  BmcHazardTriggerResult res = bmcTriggerHazards(hazards, hp, 160, BMC_TY_NORMAL, BMC_TY_NONE, 4, BMC_BS_NONE, spe);
  CHECK_EQ(res.damage, (uint16_t)60);
  CHECK_EQ(hp, (uint16_t)100);
  CHECK_EQ(res.appliedStatus, BMC_BS_POISON);
  CHECK_EQ(res.speDelta, (int8_t)-1);
  CHECK_EQ(spe, (int8_t)-1);

  // Tipo Veneno absorve Toxic Spikes ao pisar
  uint16_t poisonHp = 160;
  int8_t poisonSpe = 0;
  BmcHazardTriggerResult absRes = bmcTriggerHazards(hazards, poisonHp, 160, BMC_TY_POISON, BMC_TY_NONE, 4, BMC_BS_NONE, poisonSpe);
  CHECK(absRes.absorbedToxic);
  CHECK_EQ(absRes.appliedStatus, BMC_BS_NONE);
  CHECK_EQ(bmcUnpackHazards(hazards).toxicSpikes, 0);

  // Rapid Spin / Defog limpa hazards preservando telas
  bmcApplyHazard(hazards, BMC_MIST);
  CHECK(bmcClearHazards(hazards, true));
  BmcSideHazards cleared = bmcUnpackHazards(hazards);
  CHECK_EQ(cleared.spikes, 0);
  CHECK(!cleared.stealthRock);
  CHECK(!cleared.stickyWeb);
  CHECK(cleared.mist);

  // Court Change troca lados completos
  BmcSideField sideA{hazards, 3, 4, 2};
  BmcSideField sideB{0, 0, 0, 0};
  bmcCourtChange(sideA, sideB);
  CHECK_EQ(sideA.reflectT, 0);
  CHECK_EQ(sideB.reflectT, 3);
  CHECK_EQ(sideB.lightScreenT, 4);
  CHECK_EQ(sideB.tailwindT, 2);
}

TEST(f10i_ctrl, substitute_e_shed_tail) {
  uint16_t hp = 100, maxHp = 100, subHp = 0;
  // Cria substituto com 25 HP custando 25 HP
  CHECK(bmcCreateSubstitute(hp, maxHp, subHp));
  CHECK_EQ(hp, (uint16_t)75);
  CHECK_EQ(subHp, (uint16_t)25);

  // Nao pode criar outro enquanto ja tem substituto
  CHECK(!bmcCreateSubstitute(hp, maxHp, subHp));

  // Absorve dano parcial sem passar para o HP
  bool broke = false;
  CHECK_EQ(bmcAbsorbSubstitute(subHp, 10, broke), (uint16_t)0);
  CHECK(!broke);
  CHECK_EQ(subHp, (uint16_t)15);
  CHECK_EQ(hp, (uint16_t)75);

  // Dano maior que o restante quebra o substituto sem vazar excesso
  CHECK_EQ(bmcAbsorbSubstitute(subHp, 90, broke), (uint16_t)0);
  CHECK(broke);
  CHECK_EQ(subHp, (uint16_t)0);
  CHECK_EQ(hp, (uint16_t)75);

  // Falha se hp <= maxHp / 4
  uint16_t lowHp = 25;
  CHECK(!bmcCreateSubstitute(lowHp, maxHp, subHp));
  CHECK_EQ(subHp, (uint16_t)0);

  // Shed Tail (custa 50%, cria boneco de 25%)
  uint16_t stHp = 100, stSub = 0;
  CHECK(bmcCreateSubstitute(stHp, maxHp, stSub, 2));
  CHECK_EQ(stHp, (uint16_t)50);
  CHECK_EQ(stSub, (uint16_t)25);
}

TEST(f10i_ctrl, leech_seed_wish_rest_e_pain_split) {
  // Leech Seed: Planta e imune
  uint8_t leechBy = 0;
  CHECK(!bmcApplyLeechSeed(leechBy, 1, BMC_TY_GRASS, BMC_TY_NONE));
  CHECK_EQ(leechBy, 0);

  // Alvo valido recebe Leech Seed e perde 1/8 por turno
  CHECK(bmcApplyLeechSeed(leechBy, 1, BMC_TY_WATER, BMC_TY_NONE));
  uint16_t targetHp = 160, casterHp = 90;
  uint16_t drained = bmcTickLeechSeed(leechBy, targetHp, 160, casterHp, 120);
  CHECK_EQ(drained, (uint16_t)20);
  CHECK_EQ(targetHp, (uint16_t)140);
  CHECK_EQ(casterHp, (uint16_t)110);

  // Wish: cura maxHp / 2 apos 2 turnos
  uint8_t wishT = 0;
  uint16_t wishHeal = 0;
  CHECK(bmcStartWish(wishT, wishHeal, 160));
  CHECK_EQ(wishT, 2);
  CHECK_EQ(wishHeal, (uint16_t)80);
  uint16_t activeHp = 50;
  CHECK_EQ(bmcTickWish(wishT, wishHeal, activeHp, 160), (uint16_t)0);  // turno 1: ainda nao cura
  CHECK_EQ(wishT, 1);
  CHECK_EQ(bmcTickWish(wishT, wishHeal, activeHp, 160), (uint16_t)80); // turno 2: cura 80
  CHECK_EQ(activeHp, (uint16_t)130);
  CHECK_EQ(wishT, 0);

  // Rest: cura 100% e dorme por 2 turnos
  uint8_t st = BMC_BS_NONE, stT = 0;
  CHECK(bmcUseRest(activeHp, 160, st, stT));
  CHECK_EQ(activeHp, (uint16_t)160);
  CHECK_EQ(st, BMC_BS_SLEEP);
  CHECK_EQ(stT, 2);

  // Pain Split: media dos dois HPs
  uint16_t hpA = 40, hpB = 140;
  bmcPainSplit(hpA, 100, hpB, 200);
  CHECK_EQ(hpA, (uint16_t)90);
  CHECK_EQ(hpB, (uint16_t)90);
}

TEST(f10i_ctrl, protecao_variantes_e_endure) {
  uint8_t consec = 0;
  uint32_t rng = 0x12345678u;
  // Primeiro uso sempre acerta (100%)
  CHECK_EQ(bmcProtectSuccessPct(0), 100);
  CHECK(bmcTryProtect(consec, rng));
  CHECK_EQ(consec, 1);
  // Probabilidades decrescem
  CHECK(bmcProtectSuccessPct(1) < bmcProtectSuccessPct(0));
  CHECK(bmcProtectSuccessPct(2) < bmcProtectSuccessPct(1));
  CHECK(bmcProtectSuccessPct(3) < bmcProtectSuccessPct(2));

  // Spiky Shield: -1/8 maxHp no atacante de contato
  uint16_t atkHp = 160;
  int8_t atkS = 0, defS = 0, speS = 0;
  uint8_t atkSt = BMC_BS_NONE;
  BmcProtectPunish p1 = bmcResolveProtectContact(BMC_SPIKY_SHIELD, true, atkHp, 160, atkS, defS, speS, atkSt, BMC_TY_NORMAL, BMC_TY_NONE);
  CHECK_EQ(p1.recoilDmg, (uint16_t)20);
  CHECK_EQ(atkHp, (uint16_t)140);

  // King's Shield: -1 Atq
  BmcProtectPunish p2 = bmcResolveProtectContact(BMC_KINGS_SHIELD, true, atkHp, 160, atkS, defS, speS, atkSt, BMC_TY_NORMAL, BMC_TY_NONE);
  CHECK_EQ(p2.atkDelta, (int8_t)-1);
  CHECK_EQ(atkS, (int8_t)-1);

  // Baneful Bunker: envenena (exceto Veneno/Aco)
  BmcProtectPunish p3 = bmcResolveProtectContact(BMC_BANEFUL_BUNKER, true, atkHp, 160, atkS, defS, speS, atkSt, BMC_TY_NORMAL, BMC_TY_NONE);
  CHECK_EQ(p3.statusApplied, BMC_BS_POISON);
  CHECK_EQ(atkSt, BMC_BS_POISON);

  // Sem contato nao pune
  BmcProtectPunish pNo = bmcResolveProtectContact(BMC_SPIKY_SHIELD, false, atkHp, 160, atkS, defS, speS, atkSt, BMC_TY_NORMAL, BMC_TY_NONE);
  CHECK_EQ(pNo.recoilDmg, (uint16_t)0);

  // Endure segura em 1 HP diante de golpe letal
  CHECK_EQ(bmcApplyEndure(50, 120, true), (uint16_t)1);
  CHECK_EQ(bmcApplyEndure(50, 120, false), (uint16_t)0);
}

TEST(f10i_ctrl, encore_disable_e_taunt) {
  uint8_t encore = 0, disable = 0, taunt = 0;

  // Encore prende no slot 1 por 3 turnos
  CHECK(bmcApplyEncore(encore, 1, true));
  CHECK(!bmcIsMoveBlocked(encore, disable, taunt, 1, 0));
  CHECK(bmcIsMoveBlocked(encore, disable, taunt, 0, 0));
  CHECK(bmcIsMoveBlocked(encore, disable, taunt, 2, 0));

  // Disable bloqueia slot 2 por 4 turnos
  CHECK(bmcApplyDisable(disable, 2, true));
  CHECK(bmcIsMoveBlocked(0, disable, 0, 2, 0));
  CHECK(!bmcIsMoveBlocked(0, disable, 0, 3, 0));

  // Taunt bloqueia golpes de estado (cat == 2) por 3 turnos
  CHECK(bmcApplyTaunt(taunt));
  CHECK(bmcIsMoveBlocked(0, 0, taunt, 0, 2));
  CHECK(!bmcIsMoveBlocked(0, 0, taunt, 0, 0));

  // Ticks ate expirar Encore (3), Taunt (3) e Disable (4)
  for (int i = 0; i < 3; ++i) bmcTickActionControls(encore, disable, taunt);
  CHECK(!bmcUnpackMoveLock(encore).active);
  CHECK_EQ(taunt, 0);
  CHECK(bmcUnpackMoveLock(disable).active);  // ainda resta 1 turno
  bmcTickActionControls(encore, disable, taunt);
  CHECK(!bmcUnpackMoveLock(disable).active);
}

TEST(f10i_ctrl, haze_belly_drum_e_manipulacao_estagios) {
  int8_t stA[5] = {2, -1, 1, 0, 2};
  int8_t stB[5] = {-2, 1, 0, 2, -1};

  bmcTopsyTurvy(stA);
  CHECK_EQ(stA[0], (int8_t)-2);
  CHECK_EQ(stA[1], (int8_t)1);

  bmcHeartSwap(stA, stB);
  CHECK_EQ(stA[0], (int8_t)-2);
  CHECK_EQ(stB[0], (int8_t)-2);

  bmcResetStages(stA);
  for (int i = 0; i < 5; ++i) CHECK_EQ(stA[i], (int8_t)0);

  // Belly Drum: custa 50% HP e coloca Atq em +6
  uint16_t hp = 200;
  int8_t atk = 0;
  CHECK(bmcBellyDrum(hp, 200, atk, 6));
  CHECK_EQ(hp, (uint16_t)100);
  CHECK_EQ(atk, (int8_t)6);

  // Falha se HP <= 50% maxHp
  CHECK(!bmcBellyDrum(hp, 200, atk = 0, 6));
}

TEST(f10i_ctrl, perish_song_destiny_bond_e_curse) {
  uint8_t miscA = 0, miscB = 0;
  uint16_t hpA = 100, hpB = 100;

  CHECK(bmcStartPerishSong(miscA, hpA));
  CHECK(!bmcTickPerishSong(miscA, hpA));  // 3 -> 2
  CHECK_EQ(hpA, (uint16_t)100);
  CHECK(!bmcTickPerishSong(miscA, hpA));  // 2 -> 1
  CHECK_EQ(hpA, (uint16_t)100);
  CHECK(bmcTickPerishSong(miscA, hpA));   // 1 -> 0 (desmaia)
  CHECK_EQ(hpA, (uint16_t)0);

  // Destiny Bond: se defensor cai, atacante cai
  bmcSetDestinyBond(miscA, true);
  uint16_t defHp = 0, atkHp = 120;
  CHECK(bmcResolveDestinyBond(miscA, defHp, atkHp));
  CHECK_EQ(atkHp, (uint16_t)0);

  // Curse (Fantasma vs nao-Fantasma)
  int8_t stages[5] = {0, 0, 0, 0, 0};
  CHECK(bmcUseCurse(hpB, 100, BMC_TY_GHOST, BMC_TY_NONE, stages, miscB));
  CHECK_EQ(hpB, (uint16_t)50);
  CHECK(bmcUnpackMiscFlags(miscB).curse);

  uint16_t nonGhostHp = 100;
  uint8_t dummyMisc = 0;
  CHECK(bmcUseCurse(nonGhostHp, 100, BMC_TY_ROCK, BMC_TY_NONE, stages, dummyMisc));
  CHECK_EQ(stages[0], (int8_t)1);
  CHECK_EQ(stages[1], (int8_t)1);
  CHECK_EQ(stages[4], (int8_t)-1);
}

TEST(f10i_ctrl, confusao_e_auto_dano_deterministico) {
  uint32_t rng = 0xCAFEBABEu;
  uint8_t confT = 0;
  CHECK(bmcApplyConfusion(confT, rng));
  CHECK_RANGE(confT, 2, 5);
  CHECK(!bmcApplyConfusion(confT, rng));  // nao sobrescreve confusao ativa

  // Auto-dano poder 40 fisico tem valor > 0 e e deterministico
  uint16_t selfDmg = bmcConfusionSelfDamage(50, 100, 100);
  CHECK(selfDmg > 0);
  CHECK_EQ(selfDmg, (uint16_t)19);

  // Roda passos deterministicos com seed fixa ate observar auto-dano ou cura
  bool sawHit = false, sawCure = false;
  for (int trial = 0; trial < 20 && (!sawHit || !sawCure); ++trial) {
    uint32_t r = (uint32_t)(0x1000u + trial * 777u);
    uint8_t ct = 4;
    uint16_t hp = 200;
    for (int step = 0; step < 5; ++step) {
      BmcConfusionStep res = bmcStepConfusion(ct, hp, 50, 100, 100, r);
      if (res.hitSelf) sawHit = true;
      if (res.cured) { sawCure = true; break; }
    }
  }
  CHECK(sawHit);
  CHECK(sawCure);
}

TEST(f10i_ctrl, knock_off_trick_e_adaptacoes_3v3) {
  // Knock Off: 1.5x se alvo tem item e remove item
  CHECK_EQ(bmcKnockOffPower(65, 3), (uint16_t)97);
  CHECK_EQ(bmcKnockOffPower(65, 0), (uint16_t)65);
  uint8_t targetItem = 5;
  CHECK_EQ(bmcKnockOffRemove(targetItem), 5);
  CHECK_EQ(targetItem, 0);

  // Trick / Switcheroo: troca itens
  uint8_t itemA = 2, itemB = 7;
  CHECK(bmcTrickSwap(itemA, itemB));
  CHECK_EQ(itemA, 7);
  CHECK_EQ(itemB, 2);
  uint8_t noA = 0, noB = 0;
  CHECK(!bmcTrickSwap(noA, noB));

  // Phaze (Roar/Whirlwind em 3v3): limpa estagios positivos e cancela carga
  int8_t targetStages[5] = {2, -1, 1, 0, 2};
  uint16_t chargeMove = 42;
  bmcPhazeTarget(targetStages, chargeMove);
  CHECK_EQ(targetStages[0], (int8_t)0);
  CHECK_EQ(targetStages[1], (int8_t)-1);
  CHECK_EQ(targetStages[2], (int8_t)0);
  CHECK_EQ(targetStages[4], (int8_t)0);
  CHECK_EQ(chargeMove, (uint16_t)0xFFFF);

  // Baton Pass em 3v3: transfere estagios positivos para o aliado vivo
  int8_t userStages[5] = {2, -1, 1, 0, 2};
  int8_t allyStages[5] = {0, 0, 0, 0, 0};
  CHECK(bmcBatonPass(userStages, allyStages, 100, -2, 2));
  CHECK_EQ(allyStages[0], (int8_t)2);
  CHECK_EQ(allyStages[1], (int8_t)0);
  CHECK_EQ(allyStages[2], (int8_t)1);
  CHECK_EQ(allyStages[4], (int8_t)2);
}
