// Testes unitarios da maquina de estados dos botoes laterais (side_btn.h).
#include "framework.h"
#include "../side_btn.h"

TEST(side_btn, clique_curto_dispara_na_soltura_apos_debounce) {
  SideBtn b;
  sideBtnInit(b, false);
  CHECK(b.armed);

  // Inicio da pressao em t=100: ainda em debounce
  CHECK(!sideBtnStep(b, true, 100));
  CHECK(!sideBtnStep(b, true, 134));
  CHECK(!b.stable);

  // Estabiliza pressionado em t=135 (35 ms)
  CHECK(!sideBtnStep(b, true, 135));
  CHECK(b.stable);

  // Continua pressionado: nao dispara antes de soltar
  CHECK(!sideBtnStep(b, true, 300));

  // Solta em t=300: ainda em debounce ate t=335
  CHECK(!sideBtnStep(b, false, 300));
  CHECK(!sideBtnStep(b, false, 334));
  CHECK(b.stable);

  // Completa debounce da soltura em t=335 (200 ms segurado < 700 ms): dispara uma vez
  CHECK(sideBtnStep(b, false, 335));
  CHECK(!b.stable);

  // Leituras seguintes em repouso nao disparam novamente
  CHECK(!sideBtnStep(b, false, 336));
  CHECK(!sideBtnStep(b, false, 400));
}

TEST(side_btn, debounce_rejeita_ruido_e_reinicia_contagem) {
  SideBtn b;
  sideBtnInit(b, false);

  // Pulso rapido de 20 ms nao estabiliza pressao
  CHECK(!sideBtnStep(b, true, 10));
  CHECK(!sideBtnStep(b, true, 29));
  CHECK(!sideBtnStep(b, false, 30));
  CHECK(!sideBtnStep(b, false, 100));
  CHECK(!b.stable);

  // Repique durante pressao reinicia a janela de 35 ms
  CHECK(!sideBtnStep(b, true, 200));
  CHECK(!sideBtnStep(b, false, 215));
  CHECK(!sideBtnStep(b, true, 225));
  CHECK(!sideBtnStep(b, true, 259));
  CHECK(!b.stable);
  CHECK(!sideBtnStep(b, true, 260));
  CHECK(b.stable);

  // Repique durante soltura reinicia a janela de 35 ms
  CHECK(!sideBtnStep(b, false, 350));
  CHECK(!sideBtnStep(b, true, 365));
  CHECK(!sideBtnStep(b, false, 370));
  CHECK(!sideBtnStep(b, false, 404));
  CHECK(b.stable);
  CHECK(sideBtnStep(b, false, 405));
  CHECK(!b.stable);
}

TEST(side_btn, clique_longo_nao_dispara_e_recupera_no_proximo) {
  SideBtn b;
  sideBtnInit(b, false);

  // Pressao estabiliza em t=100
  CHECK(!sideBtnStep(b, true, 65));
  CHECK(!sideBtnStep(b, true, 100));
  CHECK(b.stable);

  // Segurado exatamente 700 ms (soltura estabiliza em t=800): ignorado
  CHECK(!sideBtnStep(b, false, 765));
  CHECK(!sideBtnStep(b, false, 800));
  CHECK(!b.stable);

  // Outro clique longo (1500 ms): tambem ignorado
  CHECK(!sideBtnStep(b, true, 1000));
  CHECK(!sideBtnStep(b, true, 1035));
  CHECK(!sideBtnStep(b, false, 2500));
  CHECK(!sideBtnStep(b, false, 2535));

  // Proximo clique curto volta a funcionar normalmente
  CHECK(!sideBtnStep(b, true, 3000));
  CHECK(!sideBtnStep(b, true, 3035));
  CHECK(!sideBtnStep(b, false, 3100));
  CHECK(sideBtnStep(b, false, 3135));
}

TEST(side_btn, botao_preso_no_boot_fica_desarmado_ate_soltar) {
  SideBtn b;
  sideBtnInit(b, true);
  CHECK(!b.armed);

  // Enquanto continuar pressionado no boot, nunca arma nem dispara
  CHECK(!sideBtnStep(b, true, 0));
  CHECK(!sideBtnStep(b, true, 50));
  CHECK(!sideBtnStep(b, true, 500));

  // Ao soltar, apenas arma sem disparar clique falso
  CHECK(!sideBtnStep(b, false, 600));
  CHECK(b.armed);
  CHECK(!b.stable);
  CHECK(!sideBtnStep(b, false, 700));

  // Clique curto apos armar funciona
  CHECK(!sideBtnStep(b, true, 800));
  CHECK(!sideBtnStep(b, true, 835));
  CHECK(!sideBtnStep(b, false, 900));
  CHECK(sideBtnStep(b, false, 935));
}

TEST(side_btn, rollover_de_millis_em_debounce_e_duracao) {
  SideBtn b;
  sideBtnInit(b, false);

  // Debounce de pressao atravessando 0xFFFFFFFF -> 0
  CHECK(!sideBtnStep(b, true, 0xFFFFFFF0u));
  CHECK(!sideBtnStep(b, true, 0x00000012u));  // 34 ms
  CHECK(!b.stable);
  CHECK(!sideBtnStep(b, true, 0x00000013u));  // 35 ms
  CHECK(b.stable);

  // Soltura rapida antes de 700 ms atravessando rollover
  CHECK(!sideBtnStep(b, false, 0x00000080u));
  CHECK(sideBtnStep(b, false, 0x000000A3u));
  CHECK(!b.stable);

  // Duracao de pressao atravessando rollover: 0xFFFFFF00 -> 0x00000100 (512 ms < 700 ms)
  CHECK(!sideBtnStep(b, true, 0xFFFFFEDDu));
  CHECK(!sideBtnStep(b, true, 0xFFFFFF00u));
  CHECK(b.stable);
  CHECK(!sideBtnStep(b, false, 0x000000DDu));
  CHECK(sideBtnStep(b, false, 0x00000100u));

  // Clique longo atravessando rollover (800 ms >= 700 ms): nao dispara
  CHECK(!sideBtnStep(b, true, 0xFFFFFEC0u));
  CHECK(!sideBtnStep(b, true, 0xFFFFFEE3u));
  CHECK(b.stable);
  CHECK(!sideBtnStep(b, false, 0x000001E0u));
  CHECK(!sideBtnStep(b, false, 0x00000203u));
  CHECK(!b.stable);
}
