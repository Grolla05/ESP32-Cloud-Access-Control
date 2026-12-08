#include "unity.h"
#include "senha.h"

void setUp() {}
void tearDown() {}

// Hash de "abc:1324" (gerado com tools/gerar_hash.py / Python hashlib).
static const char* HASH_1324 = "3552da2e7c052cbb98f5fe255fa4c29ba3690babb4013b35e645cf859e45d48c";
// Hash de "abc:132" (senha de 3 dígitos).
static const char* HASH_132 = "663fa4fc63f925d8faa25c109cf505e93beb380266297c12684aaccca3e46d6a";

static Resultado digita(ControleSenha& c, const char* seq, uint32_t& t) {
  Resultado r = Resultado::Nenhum;
  for (const char* p = seq; *p; p++) { r = c.tecla((uint8_t)(*p - '0'), t); t += 200; }
  return r;
}

static void test_hash_bate_com_python() {
  char h[65];
  senhaHashHex("abc", "1324", h);
  TEST_ASSERT_EQUAL_STRING(HASH_1324, h);
  senhaHashHex("troque-este-sal", "1234", h);
  TEST_ASSERT_EQUAL_STRING("e922d9073d4d67394afdb9a7f534ec4091c159d33a9b635d7fb9e24fd177412a", h);
}

static void test_hash_igual_ignora_maiusculas_e_rejeita_tamanho() {
  TEST_ASSERT_TRUE(hashIgual(HASH_1324, "3552DA2E7C052CBB98F5FE255FA4C29BA3690BABB4013B35E645CF859E45D48C"));
  TEST_ASSERT_FALSE(hashIgual(HASH_1324, HASH_132));
  TEST_ASSERT_FALSE(hashIgual(HASH_1324, "3552da"));
  TEST_ASSERT_FALSE(hashIgual(HASH_1324, nullptr));
}

static void test_senha_de_4_correta_libera_no_4o_digito() {
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 1000;
  TEST_ASSERT_EQUAL(Resultado::Digitando, c.tecla(1, t));
  TEST_ASSERT_EQUAL(1, c.digitados());
  t += 200;
  TEST_ASSERT_EQUAL(Resultado::Liberado, digita(c, "324", t));
  TEST_ASSERT_EQUAL(0, c.digitados());
  TEST_ASSERT_EQUAL(4, c.ultimaTentativaDigitos());
}

static void test_senha_de_3_enviada_pela_pausa() {
  ControleSenha c(HASH_132, "abc");
  uint32_t t = 0;
  TEST_ASSERT_EQUAL(Resultado::Digitando, digita(c, "132", t));
  TEST_ASSERT_EQUAL(Resultado::Nenhum, c.atualiza(t + 1000));
  TEST_ASSERT_EQUAL(Resultado::Liberado, c.atualiza(t + 2500));
}

static void test_poucos_digitos_na_pausa_cancela_sem_contar_erro() {
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 0;
  digita(c, "13", t);
  TEST_ASSERT_EQUAL(Resultado::Cancelado, c.atualiza(t + 3000));
  TEST_ASSERT_EQUAL(0, c.errosSeguidos());
  TEST_ASSERT_EQUAL(0, c.digitados());
}

static void test_senha_errada_nega_e_conta() {
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 0;
  TEST_ASSERT_EQUAL(Resultado::Negado, digita(c, "4321", t));
  TEST_ASSERT_EQUAL(1, c.errosSeguidos());
  TEST_ASSERT_FALSE(c.bloqueado());
}

static void test_prefixo_correto_curto_nao_libera() {  // "132" não é "1324"
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 0;
  digita(c, "132", t);
  TEST_ASSERT_EQUAL(Resultado::Negado, c.atualiza(t + 5000));
}

static void test_terceiro_erro_bloqueia_30s() {
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 0;
  digita(c, "1111", t);
  digita(c, "2222", t);
  TEST_ASSERT_EQUAL(Resultado::Bloqueou, digita(c, "3333", t));
  TEST_ASSERT_TRUE(c.bloqueado());
  TEST_ASSERT_EQUAL(1, c.nivelBloqueio());
  TEST_ASSERT_EQUAL_UINT32(30000, c.duracaoBloqueioMs());
  TEST_ASSERT_EQUAL(0, c.errosSeguidos());
}

static void test_teclas_ignoradas_durante_bloqueio_mesmo_a_correta() {
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 0;
  digita(c, "1111", t); digita(c, "1111", t); digita(c, "1111", t);
  uint32_t ini = t - 200;
  TEST_ASSERT_EQUAL(Resultado::Ignorado, digita(c, "1324", t));
  TEST_ASSERT_EQUAL(0, c.digitados());
  TEST_ASSERT_EQUAL_UINT32(30000 - (t - ini), c.bloqueioRestanteMs(t));
}

static void test_fim_do_bloqueio_libera_novas_tentativas() {
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 0;
  digita(c, "1111", t); digita(c, "1111", t); digita(c, "1111", t);
  uint32_t ini = t - 200;
  TEST_ASSERT_EQUAL(Resultado::Nenhum, c.atualiza(ini + 29999));
  TEST_ASSERT_EQUAL(Resultado::Desbloqueou, c.atualiza(ini + 30000));
  t = ini + 31000;
  TEST_ASSERT_EQUAL(Resultado::Liberado, digita(c, "1324", t));
  TEST_ASSERT_EQUAL(0, c.nivelBloqueio());
}

static void test_backoff_dobra_e_respeita_teto() {
  ControleSenha c(HASH_1324, "abc");
  TEST_ASSERT_EQUAL_UINT32(0, c.duracaoParaNivel(0));
  TEST_ASSERT_EQUAL_UINT32(30000, c.duracaoParaNivel(1));
  TEST_ASSERT_EQUAL_UINT32(60000, c.duracaoParaNivel(2));
  TEST_ASSERT_EQUAL_UINT32(120000, c.duracaoParaNivel(3));
  TEST_ASSERT_EQUAL_UINT32(480000, c.duracaoParaNivel(5));
  TEST_ASSERT_EQUAL_UINT32(900000, c.duracaoParaNivel(6));
  TEST_ASSERT_EQUAL_UINT32(900000, c.duracaoParaNivel(255));
}

static void test_segundo_bloqueio_dura_o_dobro() {
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 0;
  for (int i = 0; i < 3; i++) digita(c, "4444", t);
  t += 30000;
  TEST_ASSERT_EQUAL(Resultado::Desbloqueou, c.atualiza(t));
  digita(c, "4444", t); digita(c, "4444", t);
  TEST_ASSERT_EQUAL(Resultado::Bloqueou, digita(c, "4444", t));
  TEST_ASSERT_EQUAL(2, c.nivelBloqueio());
  TEST_ASSERT_EQUAL_UINT32(60000, c.duracaoBloqueioMs());
}

static void test_acerto_zera_erros_parciais() {
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 0;
  digita(c, "1111", t); digita(c, "1111", t);
  TEST_ASSERT_EQUAL(Resultado::Liberado, digita(c, "1324", t));
  TEST_ASSERT_EQUAL(0, c.errosSeguidos());
  TEST_ASSERT_EQUAL(Resultado::Negado, digita(c, "1111", t));  // recomeça do zero
}

static void test_bloqueio_atravessa_overflow_do_millis() {
  ControleSenha c(HASH_1324, "abc");
  uint32_t t = 0xFFFFF000u;
  for (int i = 0; i < 3; i++) digita(c, "2222", t);
  uint32_t ini = t - 200;
  TEST_ASSERT_TRUE(c.bloqueado());
  TEST_ASSERT_EQUAL(Resultado::Nenhum, c.atualiza(ini + 20000));  // já passou do zero
  TEST_ASSERT_EQUAL(Resultado::Desbloqueou, c.atualiza(ini + 30000));
}

static void test_restaurar_apos_reboot_mantem_bloqueio() {
  ControleSenha c(HASH_1324, "abc");
  c.restaurar(0, 2, true, 500);
  TEST_ASSERT_TRUE(c.bloqueado());
  TEST_ASSERT_EQUAL_UINT32(60000, c.bloqueioRestanteMs(500));
  uint32_t t = 1000;
  TEST_ASSERT_EQUAL(Resultado::Ignorado, c.tecla(1, t));
}

static void test_restaurar_erros_parciais() {
  ControleSenha c(HASH_1324, "abc");
  c.restaurar(2, 0, false, 0);
  uint32_t t = 0;
  TEST_ASSERT_EQUAL(Resultado::Bloqueou, digita(c, "1111", t));
}

static void test_config_personalizada_5_erros_e_base_10s() {
  ConfigSenha cfg;
  cfg.maxErros = 5;
  cfg.bloqueioBaseMs = 10000;
  ControleSenha c(HASH_1324, "abc", cfg);
  uint32_t t = 0;
  for (int i = 0; i < 4; i++) TEST_ASSERT_EQUAL(Resultado::Negado, digita(c, "1111", t));
  TEST_ASSERT_EQUAL(Resultado::Bloqueou, digita(c, "1111", t));
  TEST_ASSERT_EQUAL_UINT32(10000, c.duracaoBloqueioMs());
}

static void test_botao_invalido_ignorado() {
  ControleSenha c(HASH_1324, "abc");
  TEST_ASSERT_EQUAL(Resultado::Nenhum, c.tecla(0, 0));
  TEST_ASSERT_EQUAL(Resultado::Nenhum, c.tecla(10, 0));
  TEST_ASSERT_EQUAL(0, c.digitados());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_hash_bate_com_python);
  RUN_TEST(test_hash_igual_ignora_maiusculas_e_rejeita_tamanho);
  RUN_TEST(test_senha_de_4_correta_libera_no_4o_digito);
  RUN_TEST(test_senha_de_3_enviada_pela_pausa);
  RUN_TEST(test_poucos_digitos_na_pausa_cancela_sem_contar_erro);
  RUN_TEST(test_senha_errada_nega_e_conta);
  RUN_TEST(test_prefixo_correto_curto_nao_libera);
  RUN_TEST(test_terceiro_erro_bloqueia_30s);
  RUN_TEST(test_teclas_ignoradas_durante_bloqueio_mesmo_a_correta);
  RUN_TEST(test_fim_do_bloqueio_libera_novas_tentativas);
  RUN_TEST(test_backoff_dobra_e_respeita_teto);
  RUN_TEST(test_segundo_bloqueio_dura_o_dobro);
  RUN_TEST(test_acerto_zera_erros_parciais);
  RUN_TEST(test_bloqueio_atravessa_overflow_do_millis);
  RUN_TEST(test_restaurar_apos_reboot_mantem_bloqueio);
  RUN_TEST(test_restaurar_erros_parciais);
  RUN_TEST(test_config_personalizada_5_erros_e_base_10s);
  RUN_TEST(test_botao_invalido_ignorado);
  return UNITY_END();
}
