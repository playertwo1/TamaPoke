// Fase 10.D.1: indices de golpe en 16 bits (BMoveId), sentinela 0xFFFF, migracion NVS/granja/criacion y log.
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include "../battle_replay.h"
#include "../battle_moveset.h"
#include "../breed.h"
#include "../pet.h"
#include <string.h>
#include <vector>

namespace {

void startPet(Pet &p, int16_t dex) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  p.eggTap();
  p.eggTap();
  p.eggTap();
}

}  // namespace

TEST(moveid, catalogo_162_primeros_golpes_identicos) {
  CHECK(BMOVE_COUNT >= 162);  // 10.E: o catalogo cresce no FIM; os 162 primeiros nao se movem
  CHECK_EQ((int)sizeof(BMoveId), 2);
  CHECK_EQ((int)sizeof(BLearn::move), 2);
  CHECK_STREQ(BMOVE_NAME_EN[0], "Pound");
  CHECK_STREQ(BMOVE_NAME_PT[0], "Pancada");
  CHECK_STREQ(BMOVE_NAME_EN[8], "Tackle");
  CHECK_STREQ(BMOVE_NAME_EN[13], "Flamethrower");
  CHECK_STREQ(BMOVE_NAME_EN[28], "Thunderbolt");
  CHECK_STREQ(BMOVE_NAME_EN[150], "Hyper Beam");
  CHECK(battleIsRechargeMove(150));
  CHECK_STREQ(BMOVE_NAME_EN[158], "Electric Terrain");
  CHECK_STREQ(BMOVE_NAME_EN[161], "Psychic Terrain");

  BMoveId lv30[40];
  const int n = battleLearned(6, 30, lv30);
  CHECK_EQ(n, 8);
  CHECK_EQ((int)lv30[0], 8);   // Tackle
  CHECK_EQ((int)lv30[7], 13);  // Flamethrower
}

TEST(moveid, sentinela_std_no_colisiona_con_indices_validos) {
  CHECK_EQ((int)BATTLE_MOVE_STD, 0xFFFF);
  CHECK(BATTLE_MOVE_STD > 0xFFFE);
  CHECK(BMOVE_COUNT <= 0xFFFE);
  CHECK(500u < BATTLE_MOVE_STD);

  BattleMon m;
  CHECK_EQ(m.move, BATTLE_MOVE_STD);
  for (BMoveId mv : m.moves) CHECK_EQ(mv, BATTLE_MOVE_STD);

  Athlete team[2][3] = {{athleteOf(6)}, {athleteOf(9)}};
  const uint8_t lv[2][3] = {{30}, {30}};
  BattleState s;
  battleInit(s, team, lv, 7);
  for (int k = 0; k < 4; ++k) CHECK_EQ(battleSlot(s, 0).moves[k], BATTLE_MOVE_STD);
  CHECK_EQ(battleSlot(s, 0).move, BATTLE_MOVE_STD);
}

TEST(moveid, roundtrip_16_bits_en_pet_nvs_ficha_y_athlete) {
  const BMoveId altos[4] = {300, 499, 256, 500};
  const BMoveId altoEgg = 450;

  Pet p;
  startPet(p, 25);
  memcpy(p.moves, altos, sizeof(p.moves));
  p.eggMove = altoEgg;
  p.markDirty();
  p.flushSave();

  Pet nvs;
  nvs.begin();
  for (int k = 0; k < 4; ++k) CHECK_EQ(nvs.moves[k], altos[k]);
  CHECK_EQ(nvs.eggMove, altoEgg);

  PetRec r;
  nvs.exportRec(r);
  for (int k = 0; k < 4; ++k) CHECK_EQ(r.moves[k], altos[k]);
  CHECK_EQ(r.eggMove, altoEgg);

  const PetRec escrita = petRecForWrite(r);
  CHECK_EQ((int)escrita.ver, (int)PET_REC_VER);
  PetRec leida;
  CHECK(petRecFromBytes(reinterpret_cast<const uint8_t *>(&escrita), sizeof(escrita), leida));
  for (int k = 0; k < 4; ++k) CHECK_EQ(leida.moves[k], altos[k]);
  CHECK_EQ(leida.eggMove, altoEgg);

  Pet imp;
  imp.begin();
  imp.importRec(leida);
  for (int k = 0; k < 4; ++k) CHECK_EQ(imp.moves[k], altos[k]);
  CHECK_EQ(imp.eggMove, altoEgg);

  Athlete a = athleteOf(25);
  a.statusSel = 350;
  memcpy(a.moves, altos, sizeof(a.moves));
  CHECK_EQ(a.statusSel, (BMoveId)350);
  for (int k = 0; k < 4; ++k) CHECK_EQ(a.moves[k], altos[k]);
}

TEST(moveid, roundtrip_16_bits_en_breed_y_log_replay) {
  BreedState s;
  breedStateInit(s);
  s.active = 1;
  s.stockN = 1;
  s.start = 1700000000u;
  s.a.dex = 25; s.a.nat = 3;
  s.b.dex = 74; s.b.nat = 5;
  for (int i = 0; i < BREED_GENES; ++i) s.a.gene[i] = s.b.gene[i] = 100;
  s.a.mv[0] = 300; s.a.mv[1] = BMOVE_COUNT + 50;
  s.stock[0].dex = 172; s.stock[0].nat = 4; s.stock[0].mask = 0x07;
  s.stock[0].gene[0] = s.stock[0].gene[1] = s.stock[0].gene[2] = 100;
  s.stock[0].mv = BMOVE_COUNT + 10;

  Preferences pr;
  CHECK(pr.begin("tamapoke", false));
  CHECK_EQ((int)pr.putBytes("brd", &s, sizeof(s)), (int)sizeof(BreedState));
  pr.end();

  BreedState loaded;
  uint8_t buf[sizeof(BreedState)];
  CHECK(pr.begin("tamapoke", true));
  const size_t n = pr.getBytes("brd", buf, sizeof(buf));
  pr.end();
  CHECK_EQ(n, sizeof(BreedState));
  // breedStateLoad valida rango contra BMOVE_COUNT actual; comprobamos persistencia cruda + limites
  BreedState raw;
  memcpy(&raw, buf, sizeof(raw));
  CHECK_EQ(raw.a.mv[0], (BMoveId)300);
  CHECK_EQ(raw.a.mv[1], (BMoveId)(BMOVE_COUNT + 50));
  CHECK_EQ(raw.stock[0].mv, (BMoveId)(BMOVE_COUNT + 10));
  CHECK(!breedStateLoad(buf, n, loaded));  // rechazado por superar BMOVE_COUNT actual

  // BattleEvent / BattleLog / Replay preservan valores >= 256 sin truncar a 8 bits
  BattleLog log = {};
  BattleState st = {};
  st.turn = 1;
  battleEmit(st, log, 0, 3, BE_ATTACK + 4, 180);
  battleEmit(st, log, 0, 3, BE_MOVE, 300);
  st.turn = 2;
  battleEmit(st, log, 0, BATTLE_NO_SLOT, BE_RECHARGE, 499);
  battleEmit(st, log, BATTLE_NO_SLOT, BATTLE_NO_SLOT, BE_END, 0);
  CHECK_EQ((int)log.ev[1].value, 300);
  CHECK_EQ((int)log.ev[2].value, 499);

  const bool present[6] = {true, false, false, true, false, false};
  Replay rep;
  replayInit(rep, log, present);
  CHECK_EQ((int)rep.actions, 3);
  uint16_t head = 0;
  CHECK(replayNext(rep, head));
  CHECK_EQ((int)head, 0);
  CHECK_EQ((int)log.ev[head + 1].value, 300);
  CHECK(replayNext(rep, head));
  CHECK_EQ((int)head, 2);
  CHECK_EQ((int)log.ev[head].value, 499);
}

TEST(moveid, migracion_nvs_save_antigo_uint8_para_uint16) {
  const uint8_t antigos[4] = {4, 14, 29, 151};
  const uint8_t antigoEgg = 77;

  Pet p;
  startPet(p, 6);
  Preferences pr;
  CHECK(pr.begin("tamapoke", false));
  const char *nuevas[] = {"mw0", "mw1", "mw2", "mw3", "mwx"};
  for (const char *k : nuevas) pr.remove(k);
  pr.putUChar("mv0", antigos[0]);
  pr.putUChar("mv1", antigos[1]);
  pr.putUChar("mv2", antigos[2]);
  pr.putUChar("mv3", antigos[3]);
  pr.putUChar("mvx", antigoEgg);
  pr.end();

  Pet cargado;
  cargado.begin();
  for (int k = 0; k < 4; ++k) CHECK_EQ(cargado.moves[k], (BMoveId)antigos[k]);
  CHECK_EQ(cargado.eggMove, (BMoveId)antigoEgg);

  // Graba siempre en el formato nuevo ("mw0".."mw3", "mwx")
  cargado.markDirty();
  cargado.flushSave();
  CHECK(pr.begin("tamapoke", true));
  CHECK(pr.isKey("mw0") && pr.isKey("mw1") && pr.isKey("mw2") && pr.isKey("mw3") && pr.isKey("mwx"));
  for (int k = 0; k < 4; ++k) {
    char key[4] = {'m', 'w', char('0' + k), 0};
    CHECK_EQ(pr.getUShort(key, 0), (uint16_t)antigos[k]);
  }
  CHECK_EQ(pr.getUShort("mwx", 0), (uint16_t)antigoEgg);
  pr.end();

  // Cambios posteriores >255 no quedan tapados por las claves viejas
  cargado.moves[0] = 300;
  cargado.eggMove = 499;
  cargado.markDirty();
  cargado.flushSave();
  Pet recargado;
  recargado.begin();
  CHECK_EQ(recargado.moves[0], (BMoveId)300);
  CHECK_EQ(recargado.moves[1], (BMoveId)antigos[1]);
  CHECK_EQ(recargado.eggMove, (BMoveId)499);
}

TEST(moveid, migracion_ficha_granja_v9_y_v10_e_ida_e_volta) {
  const uint8_t antigos[4] = {4, 14, 29, 151};
  const uint8_t antigoEgg = 77;

  Pet p;
  startPet(p, 25);
  PetRec base;
  p.exportRec(base);
  memcpy(base.moves8, antigos, sizeof(antigos));
  base.eggMove8 = antigoEgg;
  memset(base.moves, 0, sizeof(base.moves));
  base.eggMove = 0;

  // v9 (84 B)
  base.ver = 9;
  const std::vector<uint8_t> buf9(reinterpret_cast<const uint8_t *>(&base),
                                  reinterpret_cast<const uint8_t *>(&base) + PET_REC_V9_SIZE);
  PetRec r9;
  CHECK(petRecFromBytes(buf9.data(), buf9.size(), r9));
  CHECK_EQ((int)r9.ver, 9);
  for (int k = 0; k < 4; ++k) CHECK_EQ(r9.moves[k], (BMoveId)antigos[k]);
  CHECK_EQ(r9.eggMove, (BMoveId)0);
  Pet imp9;
  imp9.begin();
  imp9.importRec(r9);
  for (int k = 0; k < 4; ++k) CHECK_EQ(imp9.moves[k], (BMoveId)antigos[k]);
  CHECK_EQ(imp9.eggMove, (BMoveId)0);

  // v10 (88 B)
  base.ver = 10;
  const std::vector<uint8_t> buf10(reinterpret_cast<const uint8_t *>(&base),
                                   reinterpret_cast<const uint8_t *>(&base) + PET_REC_V10_SIZE);
  PetRec r10;
  CHECK(petRecFromBytes(buf10.data(), buf10.size(), r10));
  CHECK_EQ((int)r10.ver, 10);
  for (int k = 0; k < 4; ++k) CHECK_EQ(r10.moves[k], (BMoveId)antigos[k]);
  CHECK_EQ(r10.eggMove, (BMoveId)antigoEgg);

  // Regrabacion en v11 (100 B) conserva los golpes y permite >255
  const PetRec v11 = petRecForWrite(r10);
  CHECK_EQ((int)v11.ver, (int)PET_REC_VER);
  PetRec r11;
  CHECK(petRecFromBytes(reinterpret_cast<const uint8_t *>(&v11), sizeof(v11), r11));
  for (int k = 0; k < 4; ++k) CHECK_EQ(r11.moves[k], (BMoveId)antigos[k]);
  CHECK_EQ(r11.eggMove, (BMoveId)antigoEgg);
}

TEST(moveid, migracion_breed_v2_para_v3_conserva_golpes) {
  BreedStateV2 o = {};
  o.ver = 2;
  o.active = 1;
  o.stockN = 1;
  o.start = 1700000000u;
  o.a.dex = 25; o.a.nat = 3;
  o.b.dex = 74; o.b.nat = 5;
  for (int i = 0; i < BREED_GENES; ++i) o.a.gene[i] = o.b.gene[i] = 100;
  o.a.mv[0] = 9; o.a.mv[1] = 14;
  o.stock[0].dex = 172; o.stock[0].nat = 4; o.stock[0].mask = 0x07;
  o.stock[0].gene[0] = o.stock[0].gene[1] = o.stock[0].gene[2] = 100;
  o.stock[0].mv = 29;

  BreedState s;
  CHECK(breedStateLoad(&o, sizeof(o), s));
  CHECK_EQ((int)s.ver, (int)BREED_STATE_VER);
  CHECK_EQ(s.a.mv[0], (BMoveId)9);
  CHECK_EQ(s.a.mv[1], (BMoveId)14);
  CHECK_EQ(s.stock[0].mv, (BMoveId)29);

  BredEgg egg;
  CHECK(breedEggLoad(&o.stock[0], sizeof(o.stock[0]), egg));
  CHECK_EQ(egg.mv, (BMoveId)29);
}
