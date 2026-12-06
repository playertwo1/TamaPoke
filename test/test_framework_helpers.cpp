#include "framework.h"

TEST(framework_helpers, assume_pula_quando_falso) {
  ASSUME(1 == 2);
  CHECK(false);  // nao deve executar quando a premissa e falsa
}

TEST(framework_helpers, assume_continua_quando_verdadeiro) {
  ASSUME(2 + 2 == 4);
  CHECK_EQ(2 + 2, 4);
}

TEST(framework_helpers, known_failing_falha_conhecida_nao_derruba) {
  KNOWN_FAILING("DEMO-KNOWN-FAIL");
  CHECK(false);  // sempre falha: deve contar como falha conhecida sem derrubar a suite
}

TEST(framework_helpers, known_failing_quando_passa_avisa) {
  KNOWN_FAILING("DEMO-KNOWN-PASS");
  CHECK(true);  // passa: deve avisar "passou, remova a marca" sem derrubar a suite
}

TEST(framework_helpers, filtro_por_prefixo_casa_suite_e_nome) {
  CHECK(testMatchesPrefix("moveset.auto_de_charizard", nullptr));
  CHECK(testMatchesPrefix("moveset.auto_de_charizard", ""));
  CHECK(testMatchesPrefix("moveset.auto_de_charizard", "moveset"));
  CHECK(testMatchesPrefix("moveset.auto_de_charizard", "moveset."));
  CHECK(testMatchesPrefix("moveset.auto_de_charizard", "moveset.auto"));
  CHECK(testMatchesPrefix("moveset.auto_de_charizard", "moveset.auto_de_charizard"));
  CHECK(!testMatchesPrefix("moveset.auto_de_charizard", "auto"));
  CHECK(!testMatchesPrefix("moveset.auto_de_charizard", "rivals."));
  CHECK(!testMatchesPrefix("a.b", "a.b.c"));
}
