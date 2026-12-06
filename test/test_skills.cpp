// Tests de skills.h (STATUS.md C1..C6): codificacion da escolha, mascaras e rodada, motor
// (battleInit com Athlete.supportSel/passiveSel), atributos da tela de estado, ficha PetRec v6
// (migracao por tamanho) e export/import/eclosao de Pet. Contra o codigo real, sem altera-lo.
#include "framework.h"
#include "shim/Arduino.h"
#include "../skills.h"
#include "../pet.h"
#include "../dex.h"
#include "../regions.h"
#include "../fun.h"
#include <cstddef>
#include <cstring>
#include <set>
#include <string>

static const uint16_t SK_LAST_DEX = 1025;
// ids validos por hueco, en el orden de los bits de la mascara (FASE6-EFEITOS.md 3.2)
static const uint8_t SK_SUP_IDS[23] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 14, 15, 16, 17, 18, 19, 24, 25, 26, 27, 28};
static const uint8_t SK_PAS_IDS[8] = {9, 10, 11, 20, 21, 22, 23, 29};

static std::string skDex(uint16_t dex) { return "dex " + std::to_string((int)dex); }

static int skBits(unsigned v) {
  int c = 0;
  for (; v; v >>= 1) c += v & 1;
  return c;
}

// primera especie sin pasiva (ni por defecto ni en la mascara), o 0
static uint16_t skSemPasiva() {
  for (uint16_t dex = 1; dex <= SK_LAST_DEX; ++dex)
    if (skillPassiveDefault(dex) == EFF_NONE && skillPassiveMask(dex, false) == 0) return dex;
  return 0;
}

// ---------- 1. codificacion (C1) ----------

TEST(skills, sel_es_efecto_mas_uno) {
  for (uint8_t id = 0; id <= EFF_MOXIE; ++id) CHECK_EQ(skillSelOf(id), (uint8_t)(id + 1));
}

TEST(skills, sel_0_es_el_padrao_de_la_especie) {
  // Clefairy (35): suporte padrao Isca (EFF_REDIRECT); Gyarados (130): pasiva Intimidar
  CHECK_EQ(skillResolveSupport(35, 0, false), (uint8_t)EFF_REDIRECT);
  CHECK_EQ(skillResolveSupport(35, 0, true), (uint8_t)EFF_REDIRECT);
  CHECK_EQ(skillResolvePassive(130, 0, false), (uint8_t)EFF_INTIMIDATE);
  CHECK_EQ(skillResolvePassive(130, 0, true), (uint8_t)EFF_INTIMIDATE);
  // especie sem pasiva: sel 0 devolve EFF_NONE
  const uint16_t sem = skSemPasiva();
  CHECK(sem != 0);
  if (sem) {
    CHECK_EQ(skillResolvePassive(sem, 0, false), (uint8_t)EFF_NONE);
    CHECK_EQ(skillResolvePassive(sem, 0, true), (uint8_t)EFF_NONE);
  }
}

TEST(skills, sel_valido_na_mascara_da_o_efeito_e_fora_vira_padrao) {
  const uint16_t dexes[] = {35, 130, 74, 437, 1, 25, 150};
  for (uint16_t dex : dexes) {
    const uint32_t smask = skillSupportMask(dex, false);
    const uint8_t sdef = skillSupportDefault(dex);
    for (uint8_t bit = 0; bit < 23; ++bit) {
      const uint8_t id = SK_SUP_IDS[bit];
      const uint8_t want = (smask >> bit & 1) ? id : sdef;
      CHECK_MSG(skillResolveSupport(dex, skillSelOf(id), false) == want,
                skDex(dex) + " apoio " + std::to_string((int)id));
    }
    const uint8_t pdef = skillPassiveDefault(dex);
    const uint8_t pmask = skillPassiveMask(dex, false);
    for (uint8_t k = 0; k < 8; ++k) {
      const uint8_t eff = SK_PAS_IDS[k];
      const uint8_t want = (pmask >> k & 1) ? eff : pdef;
      CHECK_MSG(skillResolvePassive(dex, skillSelOf(eff), false) == want,
                skDex(dex) + " pasiva " + std::to_string((int)eff));
    }
  }
}

TEST(skills, disco_libera_todo_apoio_0_9_y_toda_pasiva) {
  const uint16_t dexes[] = {35, 130, 1, 25, 1025};
  for (uint16_t dex : dexes) {
    for (uint8_t id : SK_SUP_IDS)
      CHECK_MSG(skillResolveSupport(dex, skillSelOf(id), true) == id, skDex(dex));
    for (uint8_t k = 0; k < 8; ++k) {
      const uint8_t eff = SK_PAS_IDS[k];
      CHECK_MSG(skillResolvePassive(dex, skillSelOf(eff), true) == eff, skDex(dex));
    }
  }
}

TEST(skills, sel_fora_da_faixa_vira_padrao) {
  const uint16_t dexes[] = {35, 130, 74, 437};
  for (uint16_t dex : dexes) {
    const uint8_t sdef = skillSupportDefault(dex);
    const uint8_t pdef = skillPassiveDefault(dex);
    // apoio: fora de 1..10
    CHECK_EQ(skillResolveSupport(dex, 11, false), sdef);
    CHECK_EQ(skillResolveSupport(dex, 255, false), sdef);
    CHECK_EQ(skillResolveSupport(dex, 11, true), sdef);
    CHECK_EQ(skillResolveSupport(dex, 0, true), sdef);
    // pasiva: fora de 10..12 (sel 1..9 e 13 ou mais)
    CHECK_EQ(skillResolvePassive(dex, 0, false), pdef);
    CHECK_EQ(skillResolvePassive(dex, 5, false), pdef);
    CHECK_EQ(skillResolvePassive(dex, 9, false), pdef);
    CHECK_EQ(skillResolvePassive(dex, 9, true), pdef);
    CHECK_EQ(skillResolvePassive(dex, 13, true), pdef);
    CHECK_EQ(skillResolvePassive(dex, 255, true), pdef);
  }
}

TEST(skills, casos_de_DATA_md) {
  // DATA.md: #35 Clefairy suporte Isca; #130 Gyarados pasiva Intimidar; #74 Geodude pasiva
  // Resistente; #437 Bronzong suporte Sala inversa
  CHECK_EQ(skillSupportDefault(35), (uint8_t)EFF_REDIRECT);
  CHECK_EQ(skillPassiveDefault(130), (uint8_t)EFF_INTIMIDATE);
  CHECK_EQ(skillPassiveDefault(74), (uint8_t)EFF_STURDY);
  CHECK_EQ(skillSupportDefault(437), (uint8_t)EFF_TRICK_ROOM);
  CHECK((skillSupportMask(35, false) >> EFF_REDIRECT & 1) != 0);
  CHECK((skillPassiveMask(130, false) >> (EFF_INTIMIDATE - EFF_INTIMIDATE) & 1) != 0);
  CHECK((skillSupportMask(437, false) >> EFF_TRICK_ROOM & 1) != 0);
}

// ---------- 2. mascaras y opciones, para todas las especies (C2, C3) ----------

TEST(skills, padrao_efetivo_esta_en_la_mascara_para_todas_las_especies) {
  for (uint16_t dex = 1; dex <= SK_LAST_DEX; ++dex) {
    const uint8_t sdef = skillSupportDefault(dex);
    CHECK_MSG(skillSupportBit(sdef) >= 0 && sdef <= 9, skDex(dex) + " apoio padrao fora de 0..9 (los padrones no cambian)");
    CHECK_MSG((skillSupportMask(dex, false) >> skillSupportBit(sdef) & 1) != 0, skDex(dex) + " apoio padrao fora da mascara");
    const uint8_t pdef = skillPassiveDefault(dex);
    if (pdef != EFF_NONE)
      CHECK_MSG((skillPassiveMask(dex, false) >> skillPassiveBit(pdef) & 1) != 0,
                skDex(dex) + " pasiva padrao fora da mascara");
  }
}

TEST(skills, opciones_de_apoio_e_pasiva_para_todas_las_especies) {
  for (uint16_t dex = 1; dex <= SK_LAST_DEX; ++dex) {
    for (int disc = 0; disc < 2; ++disc) {
      const uint32_t smask = skillSupportMask(dex, disc);
      uint8_t so[SKILL_OPT_MAX] = {};
      const uint8_t sn = skillSupportOptions(dex, disc, so);
      CHECK_MSG(sn == skBits(smask), skDex(dex) + " tamanho apoio != popcount");
      if (sn) CHECK_MSG(so[0] == skillSupportDefault(dex), skDex(dex) + " padrao no primeiro lugar");
      for (uint8_t i = 0; i < sn; ++i) {
        CHECK_MSG(skillSupportBit(so[i]) >= 0 && ((smask >> skillSupportBit(so[i]) & 1) != 0), skDex(dex) + " apoio fora da mascara");
        for (uint8_t j = 0; j < i; ++j) CHECK_MSG(so[i] != so[j], skDex(dex) + " apoio repetido");
      }
      if (disc) CHECK_MSG(sn == 23, skDex(dex) + " con disco deberia tener 23 apoyos");

      uint8_t po[SKILL_OPT_MAX] = {};
      const uint8_t pn = skillPassiveOptions(dex, disc, po);
      const uint8_t pdef = skillPassiveDefault(dex);
      const uint8_t pmask = skillPassiveMask(dex, disc);
      const int esperado = 1 + skBits(pmask) - (pdef != EFF_NONE ? 1 : 0);
      CHECK_MSG(pn == esperado, skDex(dex) + " tamanho pasiva");
      if (pn) CHECK_MSG(po[0] == pdef, skDex(dex) + " padrao (ou nenhuma) primeiro");
      for (uint8_t i = 0; i < pn; ++i)
        for (uint8_t j = 0; j < i; ++j) CHECK_MSG(po[i] != po[j], skDex(dex) + " pasiva repetida");
      if (disc) CHECK_MSG(pn == (pdef != EFF_NONE ? 8 : 9), skDex(dex) + " con disco: 8 o 9 pasivas");
    }
  }
}

TEST(skills, dex_fora_de_1_a_1025_nao_tem_nada) {
  const uint16_t dexes[] = {0, 0xFFFF, 1026};
  for (uint16_t dex : dexes) {
    const int16_t d16 = (int16_t)dex;
    CHECK_EQ(skillSupportMask(dex, false), (uint32_t)0);
    CHECK_EQ(skillSupportMask(dex, true), (uint32_t)0);
    CHECK_EQ(skillPassiveMask(dex, false), (uint8_t)0);
    CHECK_EQ(skillPassiveMask(dex, true), (uint8_t)0);
    uint8_t so[SKILL_OPT_MAX] = {};
    uint8_t po[SKILL_OPT_MAX] = {};
    CHECK_EQ(skillSupportOptions(dex, true, so), (uint8_t)0);
    CHECK_EQ(skillPassiveOptions(dex, true, po), (uint8_t)0);
    CHECK_EQ(skillSupportDefault(dex), (uint8_t)EFF_NONE);
    CHECK_EQ(skillPassiveDefault(dex), (uint8_t)EFF_NONE);
    CHECK_EQ(skillNextSel(dex, 0, true, false), (uint8_t)0);
    CHECK_EQ(skillNextSel(dex, 0, true, true), (uint8_t)0);
    CHECK_EQ(skillAthleteSel(dex, 1, true, false), (uint8_t)0);
    const SkillStats k = skillStats(athleteOf(d16), 50);
    CHECK_EQ(k.hp, (uint16_t)0);
    CHECK_EQ(k.atk, (uint16_t)0);
  }
}

// ---------- 3. rueda (skillNextSel) y skillAthleteSel ----------

TEST(skills, rodada_volta_ao_padrao_y_solo_da_efectos_validos) {
  const uint8_t raws[] = {1, 2, 5, 9, 10, 11, 12, 13, 20, 21, 24, 25, 255};
  int pasivasUnicas = 0;
  for (uint16_t dex = 1; dex <= SK_LAST_DEX; ++dex) {
    for (int disc = 0; disc < 2; ++disc) {
      for (int passive = 0; passive < 2; ++passive) {
        uint8_t opt[SKILL_OPT_MAX] = {};
        const uint8_t n = passive ? skillPassiveOptions(dex, disc, opt) : skillSupportOptions(dex, disc, opt);
        const uint8_t def = passive ? skillPassiveDefault(dex) : skillSupportDefault(dex);
        std::set<uint8_t> vistos;
        uint8_t sel = 0;
        int passos = 0;
        do {
          sel = skillNextSel(dex, sel, disc, passive);
          ++passos;
          if (sel) {
            const uint8_t eff = passive ? skillResolvePassive(dex, sel, disc) : skillResolveSupport(dex, sel, disc);
            CHECK_MSG(eff == sel - 1 && eff != def, skDex(dex) + " sel da rueda cai no padrao o no valido");
            vistos.insert(sel);
          }
        } while (sel && passos <= 30);
        CHECK_MSG(sel == 0 && passos == (n < 2 ? 1 : n), skDex(dex) + " rodada nao volta ao padrao");
        CHECK_MSG(vistos.size() == (n < 2 ? 0u : (size_t)n - 1), skDex(dex) + " rodada repete opciones");
        if (n < 2) CHECK_MSG(skillNextSel(dex, 0, disc, passive) == 0, skDex(dex) + " una opcion");
        for (uint8_t raw : raws) {
          const uint8_t r = skillNextSel(dex, raw, disc, passive);
          if (r) {
            const uint8_t eff = passive ? skillResolvePassive(dex, r, disc) : skillResolveSupport(dex, r, disc);
            CHECK_MSG(eff == r - 1 && eff != def, skDex(dex) + " sel invalido: resultado invalido");
          }
        }
        if (!disc && passive && n == 1) ++pasivasUnicas;
      }
    }
  }
  // hay especies sin pasiva: su rueda tiene una sola opcion y devuelve 0
  CHECK(pasivasUnicas > 0);
}

TEST(skills, athlete_sel_solo_pasa_escolha_valida_y_distinta_del_padrao) {
  for (uint16_t dex = 1; dex <= SK_LAST_DEX; ++dex) {
    for (int disc = 0; disc < 2; ++disc) {
      const uint32_t smask = skillSupportMask(dex, disc);
      const uint8_t pmask = skillPassiveMask(dex, disc);
      const uint8_t sdef = skillSupportDefault(dex);
      const uint8_t pdef = skillPassiveDefault(dex);
      for (uint8_t bit = 0; bit < 23; ++bit) {
        const uint8_t id = SK_SUP_IDS[bit];
        const bool in = (smask >> bit & 1) != 0;
        const uint8_t want = (in && id != sdef) ? (uint8_t)(id + 1) : 0;
        CHECK_MSG(skillAthleteSel(dex, skillSelOf(id), disc, false) == want, skDex(dex) + " apoio athlete");
      }
      for (uint8_t k = 0; k < 8; ++k) {
        const uint8_t id = SK_PAS_IDS[k];
        const bool in = (pmask >> k & 1) != 0;
        const uint8_t want = (in && id != pdef) ? (uint8_t)(id + 1) : 0;
        CHECK_MSG(skillAthleteSel(dex, skillSelOf(id), disc, true) == want, skDex(dex) + " pasiva athlete");
      }
      CHECK_MSG(skillAthleteSel(dex, 0, disc, false) == 0, skDex(dex) + " sel 0 apoio");
      CHECK_MSG(skillAthleteSel(dex, 0, disc, true) == 0, skDex(dex) + " sel 0 pasiva");
      CHECK_MSG(skillAthleteSel(dex, 11, disc, false) == 0, skDex(dex) + " apoio 11");
      CHECK_MSG(skillAthleteSel(dex, 5, disc, true) == 0, skDex(dex) + " pasiva 5");
    }
  }
}

// ---------- 4. motor (battleInit con la escolha del Athlete) ----------

TEST(skills, battleInit_usa_la_escolha_del_athlete) {
  Athlete clef = athleteOf(35);
  clef.supportSel = skillSelOf(EFF_HELPING_HAND);  // Reforco en vez de Isca
  Athlete gyar = athleteOf(130);
  gyar.passiveSel = skillSelOf(EFF_MOXIE);         // Moxie en vez de Intimidar
  const Athlete team[2][3] = {{clef, gyar, athleteOf(1)}, {athleteOf(3), athleteOf(4), athleteOf(5)}};
  const uint8_t lv[2][3] = {{30, 30, 30}, {30, 30, 30}};
  BattleState s;
  battleInit(s, team, lv, 3);
  CHECK_EQ(battleSlot(s, 0).support, (uint8_t)EFF_HELPING_HAND);
  CHECK_EQ(battleSlot(s, 0).passive, battlePassive(35));
  CHECK_EQ(battleSlot(s, 1).passive, (uint8_t)EFF_MOXIE);
  CHECK_EQ(battleSlot(s, 1).support, battleSupportOf(130));
}

TEST(skills, battleInit_sel_fuera_de_faixa_es_ignorada) {
  Athlete a = athleteOf(35);
  a.supportSel = 11;   // fuera de 1..10
  Athlete g = athleteOf(130);
  g.passiveSel = 5;    // fuera de 10..12
  Athlete h = athleteOf(130);
  h.passiveSel = 9;    // id 8 (Fake Out): no es pasiva
  Athlete k = athleteOf(35);
  k.supportSel = 255;
  const Athlete team[2][3] = {{a, g, h}, {k, athleteOf(3), athleteOf(4)}};
  const uint8_t lv[2][3] = {{30, 30, 30}, {30, 30, 30}};
  BattleState s;
  battleInit(s, team, lv, 3);
  CHECK_EQ(battleSlot(s, 0).support, battleSupportOf(35));
  CHECK_EQ(battleSlot(s, 1).passive, battlePassive(130));
  CHECK_EQ(battleSlot(s, 2).passive, battlePassive(130));
  CHECK_EQ(battleSlot(s, 3).support, battleSupportOf(35));
}

TEST(skills, athleteOf_sin_escolha_da_lo_mismo_que_el_inicializador_antiguo) {
  // el Athlete de antes (sin supportSel/passiveSel) y athleteOf: mismo BattleMon y misma lucha
  const Athlete antes[2][3] = {{{35, 100, 100, 100, 0, 0, 0, false}, {130, 100, 100, 100, 0, 0, 0, false},
                                {1, 100, 100, 100, 0, 0, 0, false}},
                               {{3, 100, 100, 100, 0, 0, 0, false}, {4, 100, 100, 100, 0, 0, 0, false},
                                {5, 100, 100, 100, 0, 0, 0, false}}};
  const Athlete ahora[2][3] = {{athleteOf(35), athleteOf(130), athleteOf(1)},
                               {athleteOf(3), athleteOf(4), athleteOf(5)}};
  const uint8_t lv[2][3] = {{40, 40, 40}, {40, 40, 40}};
  BattleState a, b;
  battleInit(a, antes, lv, 21);
  battleInit(b, ahora, lv, 21);
  for (int slot = 0; slot < 6; ++slot) {
    const BattleMon& x = battleSlot(a, slot);
    const BattleMon& y = battleSlot(b, slot);
    CHECK_EQ(x.hp, y.hp);
    CHECK_EQ(x.support, y.support);
    CHECK_EQ(x.passive, y.passive);
    for (int st = 0; st < 5; ++st) CHECK_EQ(x.st[st], y.st[st]);
  }
  BattleLog la = {}, lb = {};
  battleRun(a, la);
  battleRun(b, lb);
  CHECK_EQ(la.n, lb.n);
  CHECK(!memcmp(la.ev, lb.ev, la.n * sizeof(BattleEvent)));
  CHECK_EQ(battleSlot(b, 0).support, battleSupportOf(35));
  CHECK_EQ(battleSlot(b, 1).passive, battlePassive(130));
}

static void skRun(BattleLog& log, const Athlete team[2][3], uint32_t seed) {
  const uint8_t lv[2][3] = {{30, 30, 30}, {30, 30, 30}};
  BattleState s;
  battleInit(s, team, lv, seed);
  battleRun(s, log);
}

TEST(skills, campo_escogido_cambia_la_lucha) {
  // Clefairy con Reforco (sel 1) en vez de Isca (por defecto): el log tiene que cambiar
  Athlete reforco = athleteOf(35);
  reforco.supportSel = skillSelOf(EFF_HELPING_HAND);
  const Athlete ta[2][3] = {{athleteOf(35), athleteOf(25), athleteOf(1)},
                            {athleteOf(130), athleteOf(3), athleteOf(65)}};
  const Athlete tb[2][3] = {{reforco, athleteOf(25), athleteOf(1)},
                            {athleteOf(130), athleteOf(3), athleteOf(65)}};
  int distintos = 0, usoReforco = 0;
  for (uint32_t seed = 1; seed <= 40; ++seed) {
    BattleLog la = {}, lb = {};
    skRun(la, ta, seed);
    skRun(lb, tb, seed);
    if (la.n != lb.n || memcmp(la.ev, lb.ev, la.n * sizeof(BattleEvent)) != 0) ++distintos;
    for (int i = 0; i < lb.n; ++i)
      if (lb.ev[i].type == BE_SUPPORT && (lb.ev[i].actor & 15) == 0 && lb.ev[i].value == EFF_HELPING_HAND)
        ++usoReforco;
  }
  CHECK_MSG(distintos > 0, "ninguna semilla cambia el log");
  CHECK_MSG(usoReforco > 0, "Clefairy nunca uso el Reforco elegido");
}

// ---------- 5. skillStats == BattleMon de battleInit ----------

TEST(skills, skillStats_igual_al_BattleMon_de_battleInit) {
  const uint8_t niveles[] = {1, 25, 50, 100};
  const uint8_t genes[] = {90, 100, 110};
  const uint8_t trs[] = {0, 50, 100};
  for (int i = 0; i < 42; ++i) {
    const int16_t dex = i < 41 ? (int16_t)(1 + 25 * i) : (int16_t)1025;
    for (uint8_t lv : niveles)
      for (uint8_t g : genes)
        for (uint8_t t : trs)
          for (int mega = 0; mega < 2; ++mega) {
            Athlete a = athleteOf(dex);
            a.geneAtk = a.geneDef = a.geneSpe = g;
            a.trAtk = a.trDef = a.trSpe = t;
            a.mega = mega != 0;
            const Athlete team[2][3] = {{a, athleteOf(1), athleteOf(2)}, {athleteOf(3), athleteOf(4), athleteOf(5)}};
            const uint8_t lvs[2][3] = {{lv, 1, 1}, {1, 1, 1}};
            BattleState s;
            battleInit(s, team, lvs, 9);
            const BattleMon& m = battleSlot(s, 0);
            const SkillStats k = skillStats(a, lv);
            CHECK_MSG(k.hp == m.maxHp && k.hp == m.hp, skDex((uint16_t)dex) + " hp");
            CHECK_MSG(k.atk == m.st[0] && k.def == m.st[1] && k.spa == m.st[2] && k.spd == m.st[3] &&
                          k.spe == m.st[4],
                      skDex((uint16_t)dex) + " atributos");
          }
  }
}

TEST(skills, nivel_fuera_de_1_a_100_se_limita) {
  Athlete a = athleteOf(130);
  a.geneAtk = 110;
  a.trAtk = 100;
  const uint8_t extremos[] = {0, 255};
  for (uint8_t raw : extremos) {
    const Athlete team[2][3] = {{a, athleteOf(1), athleteOf(2)}, {athleteOf(3), athleteOf(4), athleteOf(5)}};
    const uint8_t lvs[2][3] = {{raw, 1, 1}, {1, 1, 1}};
    BattleState s;
    battleInit(s, team, lvs, 9);
    const BattleMon& m = battleSlot(s, 0);
    CHECK_EQ(m.lv, (uint8_t)(raw == 0 ? 1 : 100));
    const SkillStats k = skillStats(a, raw);
    CHECK(k.atk == m.st[0] && k.def == m.st[1] && k.spa == m.st[2] && k.spd == m.st[3] && k.spe == m.st[4]);
    CHECK(k.hp == m.maxHp);
  }
  CHECK_EQ(skillStats(a, 0).hp, skillStats(a, 1).hp);
  CHECK_EQ(skillStats(a, 255).atk, skillStats(a, 100).atk);
}

// ---------- 6. PetRec v6 (C5, A1..A3) ----------

// ficha sintetica de la version ver, como la grabaria ese firmware (lo que no existe, a 0)
static void skSinteticaRec(PetRec &r, uint8_t ver) {
  memset(&r, 0, sizeof r);
  r.ver = ver;
  r.speciesId = 25;
  r.bond = 77;
  memcpy(r.nick, "PIKA", 5);
  if (ver >= 5) r.megaUntil = 123456;
}

// n bytes de src (como si el fichero fuera de ese largo) a una PetRec
static bool skDesdeBytes(const PetRec &src, size_t n, PetRec &r) {
  uint8_t buf[sizeof(PetRec)] = {};
  memcpy(buf, &src, n);
  return petRecFromBytes(buf, n, r);
}

TEST(skills, petrec_v9_tamanos_fijos_y_distintos) {
  CHECK_EQ(PET_REC_V8_SIZE, offsetof(PetRec, natReal) + 8);
  CHECK_EQ(PET_REC_V1_SIZE, (size_t)48);
  CHECK_EQ(PET_REC_V2_SIZE, (size_t)52);
  CHECK_EQ(PET_REC_V3_SIZE, (size_t)56);
  CHECK_EQ(PET_REC_V4_SIZE, (size_t)60);
  CHECK_EQ(PET_REC_V5_SIZE, (size_t)64);
  CHECK_EQ(PET_REC_V6_SIZE, (size_t)68);
  CHECK_EQ(PET_REC_V7_SIZE, (size_t)72);
  CHECK_EQ(PET_REC_V8_SIZE, (size_t)80);
  CHECK_EQ(PET_REC_V9_SIZE, (size_t)84);
  CHECK_EQ(PET_REC_V10_SIZE, (size_t)88);
  CHECK_EQ(sizeof(PetRec), (size_t)100);  // v11 (10.D1): golpes en 16 bits
  const size_t tams[11] = {PET_REC_V1_SIZE, PET_REC_V2_SIZE, PET_REC_V3_SIZE, PET_REC_V4_SIZE,
                           PET_REC_V5_SIZE, PET_REC_V6_SIZE, PET_REC_V7_SIZE, PET_REC_V8_SIZE, PET_REC_V9_SIZE, PET_REC_V10_SIZE, sizeof(PetRec)};
  std::set<size_t> distintos(tams, tams + 11);
  CHECK_EQ(distintos.size(), (size_t)11);
  for (uint8_t v = 1; v <= 11; ++v) CHECK_EQ(petRecVersionOfSize(tams[v - 1]), v);
  CHECK_EQ(petRecVersionOfSize(0), (uint8_t)0);
  CHECK_EQ(petRecVersionOfSize(63), (uint8_t)0);
  CHECK_EQ(petRecVersionOfSize(67), (uint8_t)0);
  CHECK_EQ(petRecVersionOfSize(69), (uint8_t)0);
  CHECK_EQ(petRecVersionOfSize(71), (uint8_t)0);
  CHECK_EQ(petRecVersionOfSize(73), (uint8_t)0);
  CHECK_EQ(petRecVersionOfSize(79), (uint8_t)0);
  CHECK_EQ(petRecVersionOfSize(81), (uint8_t)0);
  CHECK_EQ(petRecVersionOfSize(1000), (uint8_t)0);
}

TEST(skills, petrec_migra_v5_de_64_bytes) {
  PetRec src;
  skSinteticaRec(src, 5);
  PetRec r;
  CHECK(skDesdeBytes(src, 64, r));
  CHECK_EQ((int)r.ver, 5);
  CHECK_EQ(r.speciesId, (int16_t)25);
  CHECK_EQ(r.bond, (uint8_t)77);
  CHECK_EQ(r.megaUntil, (uint32_t)123456);
  CHECK_STREQ(r.nick, "PIKA");
  CHECK_EQ(r.supportSel, (uint8_t)0);
  CHECK_EQ(r.passiveSel, (uint8_t)0);
  CHECK_EQ(r.skillDisc, (uint8_t)0);
  CHECK_EQ(r.skillRsv, (uint8_t)0);
  CHECK(memcmp(&r, &src, sizeof(PetRec)) == 0);
}

TEST(skills, petrec_lee_v4_v3_v2_v1_sin_los_campos_nuevos) {
  struct Caso { uint8_t ver; size_t n; };
  const Caso casos[] = {{4, 60}, {3, 56}, {2, 52}, {1, 48}};
  for (const Caso &c : casos) {
    PetRec src;
    skSinteticaRec(src, c.ver);
    PetRec r;
    CHECK_MSG(skDesdeBytes(src, c.n, r), "version " + std::to_string((int)c.ver));
    CHECK_EQ((int)r.ver, (int)c.ver);
    CHECK_EQ(r.speciesId, (int16_t)25);
    CHECK_EQ(r.bond, (uint8_t)77);
    CHECK_STREQ(r.nick, "PIKA");
    CHECK_EQ(r.megaUntil, (uint32_t)0);
    CHECK_EQ(r.supportSel, (uint8_t)0);
    CHECK_EQ(r.passiveSel, (uint8_t)0);
    CHECK_EQ(r.skillDisc, (uint8_t)0);
    CHECK(memcmp(&r, &src, c.n) == 0);
  }
}

TEST(skills, petrec_v6_de_68_bytes_se_lee_sin_xp) {
  PetRec src;
  skSinteticaRec(src, 6);
  src.supportSel = 5;
  src.passiveSel = 11;
  src.skillDisc = 1;
  src.skillRsv = 0;
  PetRec r;
  CHECK(skDesdeBytes(src, PET_REC_V6_SIZE, r));
  CHECK_EQ((int)r.ver, 6);
  CHECK_EQ(r.supportSel, (uint8_t)5);
  CHECK_EQ(r.passiveSel, (uint8_t)11);
  CHECK_EQ(r.skillDisc, (uint8_t)1);
  CHECK_EQ(r.xp, (uint32_t)0);  // lo que falta queda en 0: la migracion a XP la hacen farmLoad / importRec
  CHECK(memcmp(&r, &src, PET_REC_V6_SIZE) == 0);
}

TEST(skills, petrec_v8_de_80_bytes_vuelve_identico) {
  PetRec src;
  skSinteticaRec(src, 8);
  src.supportSel = 5;
  src.passiveSel = 11;
  src.skillDisc = 1;
  src.xp = 123456;
  PetRec r;
  CHECK(skDesdeBytes(src, PET_REC_V8_SIZE, r));
  CHECK_EQ((int)r.ver, 8);
  CHECK_EQ(r.xp, (uint32_t)123456);
  CHECK(memcmp(&r, &src, PET_REC_V8_SIZE) == 0);
  // una ficha v8 con el largo de una v6 no cuadra (el byte de version manda)
  CHECK(!skDesdeBytes(src, PET_REC_V6_SIZE, r));
}

TEST(skills, petrec_rechaza_largo_version_y_especie_invalidos) {
  PetRec r;
  PetRec s5;
  skSinteticaRec(s5, 5);
  // largo que no es de ninguna version
  CHECK(!skDesdeBytes(s5, 63, r));
  CHECK(!skDesdeBytes(s5, 67, r));
  CHECK(!skDesdeBytes(s5, 71, r));
  // byte de version que no cuadra con el largo (v4 con 64 B)
  PetRec s4 = s5;
  s4.ver = 4;
  CHECK(!skDesdeBytes(s4, 64, r));
  // especie 0 y 1026 fuera; 1025 dentro
  PetRec e = s5;
  e.speciesId = 0;
  CHECK(!skDesdeBytes(e, 64, r));
  e.speciesId = 1026;
  CHECK(!skDesdeBytes(e, 64, r));
  e.speciesId = 1025;
  CHECK(skDesdeBytes(e, 64, r));
}

// ---------- 7. Pet: exportRec / importRec / eclosion ----------

// huevo listo para eclosionar (como makePet de test_pet.cpp, pero sin los 3 toques)
static void skHuevo(Pet &p, int16_t dex) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
}

static void skEclosiona(Pet &p) {
  p.eggTap();
  p.eggTap();
  p.eggTap();  // 3 toques = eclosion inmediata
}

TEST(skills, pet_export_e_import_llevan_la_eleccion_y_el_disco) {
  Pet a;
  skHuevo(a, 25);
  skEclosiona(a);
  a.supportSel = 3;
  a.passiveSel = 11;
  a.skillDisc = true;
  PetRec r;
  a.exportRec(r);
  CHECK_EQ((int)r.ver, (int)PET_REC_VER);
  CHECK_EQ(r.supportSel, (uint8_t)3);
  CHECK_EQ(r.passiveSel, (uint8_t)11);
  CHECK_EQ(r.skillDisc, (uint8_t)1);
  CHECK_EQ(r.skillRsv, (uint8_t)0);

  Pet b;
  skHuevo(b, 7);
  skEclosiona(b);
  b.importRec(r);
  CHECK_EQ(b.supportSel, (uint8_t)3);
  CHECK_EQ(b.passiveSel, (uint8_t)11);
  CHECK(b.skillDisc);

  // ficha v5 (sin estos campos): al importarla quedan a 0
  PetRec v5 = r;
  v5.ver = 5;
  Pet c;
  skHuevo(c, 7);
  skEclosiona(c);
  c.supportSel = 9;
  c.passiveSel = 10;
  c.skillDisc = true;
  c.importRec(v5);
  CHECK_EQ(c.supportSel, (uint8_t)0);
  CHECK_EQ(c.passiveSel, (uint8_t)0);
  CHECK(!c.skillDisc);
}

TEST(skills, eclosion_zera_la_eleccion_y_el_disco) {
  Pet p;
  skHuevo(p, 25);
  CHECK(p.isEgg());
  p.supportSel = 3;
  p.passiveSel = 11;
  p.skillDisc = true;
  skEclosiona(p);
  CHECK(!p.isEgg());
  CHECK_EQ(p.supportSel, (uint8_t)0);
  CHECK_EQ(p.passiveSel, (uint8_t)0);
  CHECK(!p.skillDisc);
}

// Una ficha leida de un fichero v5 (64 B) y regrabada (fruta, habilidad) sale como v6 legible (A1).
TEST(skills, petrec_regrabada_desde_v5_se_lee_como_v6) {
  PetRec old;
  memset(&old, 0, sizeof(old));
  old.ver = 5;
  old.speciesId = 25;
  old.bond = 77;
  uint8_t buf[sizeof(PetRec)];
  memcpy(buf, &old, PET_REC_V5_SIZE);
  PetRec r;
  CHECK(petRecFromBytes(buf, PET_REC_V5_SIZE, r));
  CHECK_EQ((int)r.ver, 5);
  r.passiveSel = 11;  // el cambio que provoca la regrabacion
  const PetRec out = petRecForWrite(r);
  CHECK_EQ((int)out.ver, (int)PET_REC_VER);
  memcpy(buf, &out, sizeof(out));
  PetRec back;
  CHECK(petRecFromBytes(buf, sizeof(out), back));
  CHECK_EQ((int)back.passiveSel, 11);
  CHECK_EQ((int)back.bond, 77);
  // sin el sello, la ficha v5 regrabada con 68 B no la lee nadie
  PetRec sinSello = r;
  memcpy(buf, &sinSello, sizeof(sinSello));
  CHECK(!petRecFromBytes(buf, sizeof(sinSello), back));
}
