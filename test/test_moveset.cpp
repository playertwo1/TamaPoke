#include "framework.h"
#include "../battle_moveset.h"

static uint8_t idxDe(const char* nombre) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (strcmp(BMOVE_NAME_EN[i], nombre) == 0) return i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + nombre);
  return BATTLE_MOVE_STD;
}

static bool golpeDeDano(uint8_t move) {
  return move < BMOVE_COUNT && BMOVES[move].cat != 2 && BMOVES[move].power > 0;
}

TEST(moveset, lista_golpes_en_orden_de_aprendizaje_hasta_el_nivel) {
  uint8_t learned[40];
  CHECK_EQ(battleLearned(0, 100, learned), 0);
  CHECK_EQ(battleLearned(BMOVE_SPECIES + 1, 100, learned), 0);
  CHECK_EQ(battleLearned(6, 29, learned), 7);
  CHECK_EQ(battleLearned(6, 30, learned), 8);
  CHECK_EQ(learned[0], idxDe("Tackle"));
  CHECK_EQ(learned[6], idxDe("Slash"));
  CHECK_EQ(learned[7], idxDe("Flamethrower"));
}

TEST(moveset, auto_de_charizard_prioriza_stab_y_cobertura) {
  uint8_t moves[4];
  battleAutoMoves(6, 36, 0, moves);
  CHECK_EQ(moves[0], idxDe("Flamethrower"));
  CHECK_EQ(moves[1], idxDe("Air Slash"));
  CHECK_EQ(moves[2], idxDe("Fire Fang"));
  CHECK_EQ(moves[3], idxDe("Dragon Claw"));
}

TEST(moveset, sin_aprendidos_usa_el_golpe_mas_flojo_del_tipo_principal) {
  uint8_t learned[40], moves[4];
  CHECK_EQ(battleLearned(52, 1, learned), 0);  // Meowth
  battleAutoMoves(52, 1, 0, moves);
  CHECK_EQ(moves[0], idxDe("Pound"));
  CHECK(golpeDeDano(moves[0]));
  battleAutoMoves(0, 1, 0, moves);
  CHECK_EQ(moves[0], idxDe("Tackle"));
}

TEST(moveset, descarta_golpes_invalidos_y_duplicados_y_compacta_el_save) {
  const uint8_t flamethrower = idxDe("Flamethrower"), airSlash = idxDe("Air Slash");
  const uint8_t original[] = {idxDe("Dragon Rush"), airSlash, airSlash, flamethrower};
  uint8_t saved[4], moves[4];
  battleEncodeMoves(original, saved);
  battleResolveMoves(6, 36, saved, 0, moves);
  CHECK_EQ(moves[0], airSlash);
  CHECK_EQ(moves[1], flamethrower);
  CHECK_EQ(moves[2], BATTLE_MOVE_STD);
  CHECK_EQ(moves[3], BATTLE_MOVE_STD);

  battleEncodeMoves(moves, saved);
  CHECK_EQ(saved[0], airSlash + 1);
  CHECK_EQ(saved[1], flamethrower + 1);
  CHECK_EQ(saved[2], 0);
  CHECK_EQ(saved[3], 0);
  saved[0] = 255;
  battleResolveMoves(6, 36, saved, 0, moves);
  CHECK_EQ(moves[0], flamethrower);
  CHECK_EQ(moves[1], BATTLE_MOVE_STD);
}

TEST(moveset, repone_un_ataque_si_el_save_no_tiene_dano) {
  const uint8_t status[] = {idxDe("Growth"), idxDe("Poison Powder"), idxDe("Sleep Powder"), idxDe("Amnesia")};
  uint8_t saved[4], moves[4], automatic[4];
  battleEncodeMoves(status, saved);
  battleAutoMoves(1, 50, 0, automatic);
  battleResolveMoves(1, 50, saved, 0, moves);
  CHECK_EQ(moves[0], status[0]);
  CHECK_EQ(moves[1], status[1]);
  CHECK_EQ(moves[2], status[2]);
  CHECK_EQ(moves[3], automatic[0]);

  const uint8_t unlearned[] = {255, 0, 0, 0};
  battleResolveMoves(1, 50, unlearned, 0, moves);
  CHECK_EQ(moves[0], automatic[0]);
  CHECK_EQ(moves[1], BATTLE_MOVE_STD);
}

TEST(moveset, auto_y_validacion_aceptan_el_apoyo_elegido_del_save_viejo) {
  const uint8_t protect = idxDe("Protect");
  const uint8_t supportSel = EFF_PROTECT + 1;
  const uint8_t empty[4] = {};
  uint8_t moves[4], automatic[4];
  battleAutoMoves(6, 36, supportSel, automatic);
  CHECK_EQ(automatic[3], protect);
  CHECK_EQ(BMOVES[protect].cat, 2);
  battleResolveMoves(6, 36, empty, supportSel, moves);
  CHECK(memcmp(moves, automatic, sizeof(moves)) == 0);

  const uint8_t original[] = {protect, BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};
  uint8_t saved[4];
  battleEncodeMoves(original, saved);
  battleResolveMoves(6, 36, saved, supportSel, moves);
  CHECK_EQ(moves[0], protect);
  CHECK_EQ(moves[1], automatic[0]);
  battleResolveMoves(6, 36, saved, 0, moves);
  CHECK_EQ(moves[0], automatic[0]);
  CHECK_EQ(moves[1], BATTLE_MOVE_STD);

  battleAutoMoves(1, 50, 0, moves);
  CHECK_EQ(moves[3], idxDe("Sleep Powder"));  // ultimo apoyo aprendido que la IA sabe usar
}

TEST(moveset, cicla_por_aprendidos_apoyo_y_vacio_sin_repetir) {
  const uint8_t tackle = idxDe("Tackle"), dragonClaw = idxDe("Dragon Claw");
  const uint8_t airSlash = idxDe("Air Slash"), protect = idxDe("Protect");
  const uint8_t supportSel = EFF_PROTECT + 1;
  uint8_t moves[] = {tackle, BATTLE_MOVE_STD, airSlash, BATTLE_MOVE_STD};
  const uint8_t expected[] = {dragonClaw, protect, BATTLE_MOVE_STD, dragonClaw};
  for (uint8_t move : expected) {
    moves[1] = battleNextMove(6, 1, moves, 1, supportSel);
    CHECK_EQ(moves[1], move);
  }
  moves[0] = protect;
  CHECK_EQ(battleNextMove(6, 1, moves, 0, supportSel), tackle);
}

TEST(moveset, el_ciclo_conserva_el_unico_ataque) {
  uint8_t moves[] = {BATTLE_MOVE_STD, idxDe("Air Slash"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
  const uint8_t expected[] = {idxDe("Tackle"), idxDe("Dragon Claw"), idxDe("Air Slash")};
  for (uint8_t move : expected) {
    moves[1] = battleNextMove(6, 1, moves, 1, EFF_PROTECT + 1);
    CHECK_EQ(moves[1], move);
    CHECK(golpeDeDano(moves[1]));
  }
  battleAutoMoves(52, 1, 0, moves);
  CHECK_EQ(battleNextMove(52, 1, moves, 0, EFF_PROTECT + 1), moves[0]);
}

TEST(moveset, auto_es_determinista_y_siempre_tiene_un_ataque_valido) {
  const uint16_t levels[] = {1, 5, 20, 50, 100};
  for (uint16_t dex = 1; dex <= BMOVE_SPECIES; ++dex) {
    for (uint16_t level : levels) {
      uint8_t moves[4], same[4];
      battleAutoMoves(dex, level, 0, moves);
      battleAutoMoves(dex, level, 0, same);
      CHECK(memcmp(moves, same, sizeof(moves)) == 0);
      CHECK(golpeDeDano(moves[0]));
      for (int slot = 0; slot < 4; ++slot) {
        if (moves[slot] == BATTLE_MOVE_STD) continue;
        CHECK(moves[slot] < BMOVE_COUNT);
        for (int prev = 0; prev < slot; ++prev) CHECK(moves[slot] != moves[prev]);
      }
    }
  }
}

TEST(moveset, battle_init_decodifica_el_save_y_respeta_los_huecos) {
  Athlete team[2][3] = {{athleteOf(6)}, {athleteOf(9)}};
  const uint8_t lv[2][3] = {{36}, {36}};
  team[0][0].moves[0] = 1;
  team[0][0].moves[2] = BMOVE_COUNT;
  team[0][0].moves[3] = BMOVE_COUNT + 1;
  BattleState s;
  battleInit(s, team, lv, 42);
  const BattleMon& m = s.side[0].mon[0];
  CHECK_EQ(m.moves[0], 0);
  CHECK_EQ(m.moves[1], BATTLE_MOVE_STD);
  CHECK_EQ(m.moves[2], BMOVE_COUNT - 1);
  CHECK_EQ(m.moves[3], BATTLE_MOVE_STD);
}

TEST(moveset, battle_init_con_cuatro_ceros_conserva_el_log_y_rng_legados) {
  Athlete oldTeam[2][3] = {{athleteOf(6), athleteOf(3), athleteOf(25)},
                          {athleteOf(9), athleteOf(94), athleteOf(76)}};
  oldTeam[0][0].supportSel = EFF_PROTECT + 1;
  oldTeam[1][1].supportSel = EFF_SLEEP + 1;
  Athlete emptyTeam[2][3];
  memcpy(emptyTeam, oldTeam, sizeof(oldTeam));
  for (auto& side : emptyTeam)
    for (Athlete& a : side)
      for (uint8_t& move : a.moves) move = 0;

  const uint8_t lv[2][3] = {{36, 38, 30}, {37, 35, 34}};
  for (uint32_t seed = 1; seed <= 16; ++seed) {
    BattleState before, after;
    battleInit(before, oldTeam, lv, seed);
    battleInit(after, emptyTeam, lv, seed);
    for (int slot = 0; slot < 6; ++slot)
      for (uint8_t move : battleSlot(before, slot).moves) CHECK_EQ(move, BATTLE_MOVE_STD);
    BattleLog a = {}, b = {};
    CHECK_EQ(battleRun(before, a), battleRun(after, b));
    CHECK(a.n > 0 && !a.overflow);
    CHECK(a.n == b.n && a.overflow == b.overflow && memcmp(a.ev, b.ev, a.n * sizeof(BattleEvent)) == 0);
    CHECK_EQ(before.rng, after.rng);
  }
}

TEST(moveset, athleteApplyMoves_monta_el_padrao_y_respeta_lo_guardado) {
  Athlete a = {};
  a.dex = 6;
  const uint8_t vacio[4] = {0, 0, 0, 0};
  athleteApplyMoves(a, 36, vacio);
  uint8_t aut[4];
  battleAutoMoves(6, 36, 0, aut);
  uint8_t codificado[4];
  battleEncodeMoves(aut, codificado);
  CHECK(!memcmp(a.moves, codificado, 4));
  // lo guardado y valido se conserva; el no aprendido se descarta
  Athlete b = {};
  b.dex = 6;
  uint8_t guardado[4] = {(uint8_t)(aut[1] + 1), (uint8_t)(BMOVE_COUNT), 0, 0};  // el 2do del padrao y uno fuera de rango
  athleteApplyMoves(b, 36, guardado);
  CHECK_EQ((int)b.moves[0], (int)guardado[0]);
}

// ---------- 8.8: aviso de golpe nuevo al subir de nivel ----------

TEST(moveset88, un_golpe_nuevo_en_el_nivel_exacto) {
  uint8_t nm[40];
  CHECK_EQ(battleNewMoves(4, 23, 24, nm), 1);  // Charmander aprende Slash al 24
  CHECK_EQ(nm[0], idxDe("Slash"));
  CHECK_EQ(battleNewMoves(4, 24, 25, nm), 0);
}

TEST(moveset88, sin_golpe_nuevo_o_sin_subida) {
  uint8_t nm[40];
  CHECK_EQ(battleNewMoves(4, 5, 6, nm), 0);
  CHECK_EQ(battleNewMoves(4, 30, 30, nm), 0);   // mismo nivel
  CHECK_EQ(battleNewMoves(4, 30, 20, nm), 0);   // nivel que baja: nada
  CHECK_EQ(battleNewMoves(4, 100, 100, nm), 0);
}

TEST(moveset88, varios_golpes_y_nivel_saltado) {
  uint8_t nm[40];
  CHECK_EQ(battleNewMoves(4, 29, 31, nm), 1);  // salto 29 -> 31 cruza el 30
  CHECK_EQ(nm[0], idxDe("Flamethrower"));
  CHECK_EQ(battleNewMoves(4, 11, 30, nm), 4);  // en orden de aprendizaje
  CHECK_EQ(nm[0], idxDe("Dragon Breath"));
  CHECK_EQ(nm[1], idxDe("Fire Fang"));
  CHECK_EQ(nm[2], idxDe("Slash"));
  CHECK_EQ(nm[3], idxDe("Flamethrower"));
  CHECK_EQ(battleNewMoves(4, 0, 1, nm), 1);    // el nivel 1 trae Tackle
  CHECK_EQ(nm[0], idxDe("Tackle"));
}

TEST(moveset88, nivel_100_y_especie_sin_tabla) {
  uint8_t nm[40];
  CHECK_EQ(battleNewMoves(4, 41, 100, nm), 1);
  CHECK_EQ(nm[0], idxDe("Dragon Rush"));
  CHECK_EQ(battleNewMoves(4, 99, 100, nm), 0);
  CHECK_EQ(battleNewMoves(0, 1, 100, nm), 0);                  // dex invalido
  CHECK_EQ(battleNewMoves(BMOVE_SPECIES + 1, 1, 100, nm), 0);
  CHECK_EQ(battleNewMoves(52, 1, 1, nm), 0);                   // Meowth: sin golpes al nivel 1
}

TEST(moveset88, coincide_con_la_diferencia_de_la_ficha_en_todas_las_especies) {
  // para cualquier especie y salto: lo nuevo = lo de battleLearned(nuevo) que no estaba en battleLearned(viejo)
  for (int dex = 1; dex <= BMOVE_SPECIES; dex += 7) {
    for (int from = 1; from <= 99; from += 11) {
      uint8_t nm[40], a[40], b[40];
      const int n = battleNewMoves(dex, from, from + 1, nm);
      const int nb = battleLearned(dex, from, a), na = battleLearned(dex, from + 1, b);
      CHECK(n <= na);
      CHECK(na - nb <= n);
      for (int i = 0; i < n; ++i) {
        bool inNew = false, inOld = false;
        for (int j = 0; j < na; ++j) inNew |= b[j] == nm[i];
        for (int j = 0; j < nb; ++j) inOld |= a[j] == nm[i];
        CHECK(inNew);
        CHECK(!inOld);
      }
    }
  }
}

TEST(moveset88, texto_dos_primeros_y_mas_n) {
  char t[64];
  const uint8_t m[] = {(uint8_t)idxDe("Slash"), (uint8_t)idxDe("Flamethrower"), (uint8_t)idxDe("Fire Fang"), (uint8_t)idxDe("Tackle")};
  battleNewMovesText(t, sizeof(t), m, 0, false);
  CHECK_EQ(std::string(t), std::string(""));
  battleNewMovesText(t, sizeof(t), m, 1, false);
  CHECK_EQ(std::string(t), std::string("Slash"));
  battleNewMovesText(t, sizeof(t), m, 2, false);
  CHECK_EQ(std::string(t), std::string("Slash, Flamethrower"));
  battleNewMovesText(t, sizeof(t), m, 4, false);
  CHECK_EQ(std::string(t), std::string("Slash, Flamethrower +2"));
  battleNewMovesText(t, sizeof(t), m, 4, false, 1);
  CHECK_EQ(std::string(t), std::string("Slash +3"));
  battleNewMovesText(t, sizeof(t), m, 1, true);
  CHECK_EQ(std::string(t), std::string("Talho"));
  char pequeno[8];  // buffer corto: corta sin desbordar
  battleNewMovesText(pequeno, sizeof(pequeno), m, 4, false);
  CHECK(strlen(pequeno) < sizeof(pequeno));
}

TEST(moveset88, el_registro_de_la_ficha_marca_sin_repetir_y_da_la_vuelta) {
  BNewMoveLog &log = battleNewMoveLog();
  log = BNewMoveLog{};
  uint8_t nm[40];
  CHECK_EQ(battleNoteNewMoves(4, 23, 24, nm), 1);
  CHECK(battleIsNewMove(4, idxDe("Slash")));
  CHECK(!battleIsNewMove(6, idxDe("Slash")));       // otra especie no
  CHECK(!battleIsNewMove(4, idxDe("Flamethrower")));
  CHECK_EQ(battleNoteNewMoves(4, 23, 24, nm), 1);  // repetir no duplica
  CHECK_EQ((int)log.count, 1);
  CHECK_EQ(battleNoteNewMoves(4, 29, 31, nm), 1);
  CHECK(battleIsNewMove(4, idxDe("Flamethrower")));
  CHECK(battleIsNewMove(4, idxDe("Slash")));
  for (int dex = 1; dex <= 40; ++dex) battleNoteNewMoves(dex, 0, 100, nm);  // desborda los 16: no revienta
  CHECK_EQ((int)log.count, 16);
  log = BNewMoveLog{};
}
