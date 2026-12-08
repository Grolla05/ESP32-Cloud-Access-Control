#include "unity.h"
#include "timestamp.h"

void setUp() {}
void tearDown() {}

static void test_epoch_zero() {
  DataHora d = epochParaDataHora(0);
  TEST_ASSERT_EQUAL(1970, d.ano); TEST_ASSERT_EQUAL(1, d.mes); TEST_ASSERT_EQUAL(1, d.dia);
  TEST_ASSERT_EQUAL(0, d.hora);
}

static void test_iso_brasilia() {
  char s[26];
  TEST_ASSERT_TRUE(formatarIso8601(1796742309u, -180, s, sizeof(s)));
  TEST_ASSERT_EQUAL_STRING("2026-12-08T12:05:09-03:00", s);
}

static void test_iso_utc_e_fuso_positivo_quebrado() {
  char s[26];
  formatarIso8601(1796742309u, 0, s, sizeof(s));
  TEST_ASSERT_EQUAL_STRING("2026-12-08T15:05:09+00:00", s);
  formatarIso8601(1796742309u, 330, s, sizeof(s));  // Índia, +05:30
  TEST_ASSERT_EQUAL_STRING("2026-12-08T20:35:09+05:30", s);
}

static void test_fuso_volta_um_dia_na_virada() {
  char s[26];
  formatarIso8601(1798761600u, -180, s, sizeof(s));  // 2027-01-01 00:00 UTC
  TEST_ASSERT_EQUAL_STRING("2026-12-31T21:00:00-03:00", s);
}

static void test_ano_bissexto_29_fevereiro() {
  DataHora d = epochParaDataHora(1709164800);  // 2024-02-29 00:00 UTC
  TEST_ASSERT_EQUAL(2024, d.ano); TEST_ASSERT_EQUAL(2, d.mes); TEST_ASSERT_EQUAL(29, d.dia);
}

static void test_limite_uint32() {
  char s[26];
  formatarIso8601(0xFFFFFFFFu, 0, s, sizeof(s));
  TEST_ASSERT_EQUAL_STRING("2106-02-07T06:28:15+00:00", s);
}

static void test_buffer_pequeno() {
  char s[10];
  TEST_ASSERT_FALSE(formatarIso8601(0, 0, s, sizeof(s)));
  TEST_ASSERT_FALSE(formatarCurto(0, 0, s, sizeof(s)));
}

static void test_formato_curto() {
  char s[12];
  TEST_ASSERT_TRUE(formatarCurto(1796742309u, -180, s, sizeof(s)));
  TEST_ASSERT_EQUAL_STRING("08/12 12:05", s);
}

static void test_duracao() {
  char s[8];
  formatarDuracao(45, s, sizeof(s));   TEST_ASSERT_EQUAL_STRING("45s", s);
  formatarDuracao(125, s, sizeof(s));  TEST_ASSERT_EQUAL_STRING("2m05s", s);
  formatarDuracao(3720, s, sizeof(s)); TEST_ASSERT_EQUAL_STRING("1h02m", s);
}

static void test_epoch_valido() {
  TEST_ASSERT_FALSE(epochValido(0));
  TEST_ASSERT_FALSE(epochValido(86400));  // relógio do ESP32 sem NTP começa em 1970
  TEST_ASSERT_TRUE(epochValido(1796742309u));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_epoch_zero);
  RUN_TEST(test_iso_brasilia);
  RUN_TEST(test_iso_utc_e_fuso_positivo_quebrado);
  RUN_TEST(test_fuso_volta_um_dia_na_virada);
  RUN_TEST(test_ano_bissexto_29_fevereiro);
  RUN_TEST(test_limite_uint32);
  RUN_TEST(test_buffer_pequeno);
  RUN_TEST(test_formato_curto);
  RUN_TEST(test_duracao);
  RUN_TEST(test_epoch_valido);
  return UNITY_END();
}
