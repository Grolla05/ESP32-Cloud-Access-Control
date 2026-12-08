#include <string.h>
#include "unity.h"
#include "evento_json.h"

void setUp() {}
void tearDown() {}

static Evento base() {
  Evento e;
  e.seq = 7; e.epoch = 1796742309u; e.ms = 125400; e.boot = 3;
  e.tipo = (uint8_t)TipoEvento::Negado; e.erros = 2; e.digitos = 4; e.nivel = 0; e.bloqueioS = 0;
  return e;
}

static void test_json_completo() {
  char s[400];
  size_t n = eventoParaJson(base(), "porta-01", "tok123", -180, s, sizeof(s));
  TEST_ASSERT_EQUAL_STRING(
      "{\"token\":\"tok123\",\"dispositivo\":\"porta-01\",\"seq\":7,\"evento\":\"negado\","
      "\"horario\":\"2026-12-08T12:05:09-03:00\",\"epoch\":1796742309,\"erros\":2,\"digitos\":4,"
      "\"nivel\":0,\"bloqueio_s\":0,\"boot\":3,\"uptime_s\":125}",
      s);
  TEST_ASSERT_EQUAL(strlen(s), n);
}

static void test_sem_ntp_vira_null() {
  Evento e = base();
  e.epoch = 0;
  char s[400];
  eventoParaJson(e, "p", "t", -180, s, sizeof(s));
  TEST_ASSERT_NOT_NULL(strstr(s, "\"horario\":null,\"epoch\":null"));
}

static void test_bloqueio_leva_duracao_e_nivel() {
  Evento e = base();
  e.tipo = (uint8_t)TipoEvento::Bloqueio; e.nivel = 2; e.bloqueioS = 60; e.erros = 0;
  char s[400];
  eventoParaJson(e, "p", "t", 0, s, sizeof(s));
  TEST_ASSERT_NOT_NULL(strstr(s, "\"evento\":\"bloqueio\""));
  TEST_ASSERT_NOT_NULL(strstr(s, "\"nivel\":2,\"bloqueio_s\":60"));
}

static void test_nomes_dos_eventos() {
  TEST_ASSERT_EQUAL_STRING("boot", nomeEvento((uint8_t)TipoEvento::Boot));
  TEST_ASSERT_EQUAL_STRING("liberado", nomeEvento((uint8_t)TipoEvento::Liberado));
  TEST_ASSERT_EQUAL_STRING("negado", nomeEvento((uint8_t)TipoEvento::Negado));
  TEST_ASSERT_EQUAL_STRING("bloqueio", nomeEvento((uint8_t)TipoEvento::Bloqueio));
  TEST_ASSERT_EQUAL_STRING("desconhecido", nomeEvento(99));
}

static void test_escapa_aspas_barra_e_controle() {
  char s[64];
  escaparJson("a\"b\\c\nd\x01", s, sizeof(s));
  TEST_ASSERT_EQUAL_STRING("a\\\"b\\\\c\\nd\\u0001", s);
}

static void test_dispositivo_com_aspas_continua_json_valido() {
  char s[400];
  eventoParaJson(base(), "porta \"fundos\"", "t", 0, s, sizeof(s));
  TEST_ASSERT_NOT_NULL(strstr(s, "\"dispositivo\":\"porta \\\"fundos\\\"\""));
}

static void test_nunca_contem_a_sequencia_digitada() {  // só o tamanho, nunca os dígitos
  char s[400];
  eventoParaJson(base(), "p", "t", 0, s, sizeof(s));
  TEST_ASSERT_NULL(strstr(s, "senha"));
  TEST_ASSERT_NULL(strstr(s, "sequencia"));
}

static void test_buffer_pequeno_retorna_zero() {
  char s[50];
  TEST_ASSERT_EQUAL(0, eventoParaJson(base(), "porta-01", "tok", 0, s, sizeof(s)));
  TEST_ASSERT_EQUAL_STRING("", s);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_json_completo);
  RUN_TEST(test_sem_ntp_vira_null);
  RUN_TEST(test_bloqueio_leva_duracao_e_nivel);
  RUN_TEST(test_nomes_dos_eventos);
  RUN_TEST(test_escapa_aspas_barra_e_controle);
  RUN_TEST(test_dispositivo_com_aspas_continua_json_valido);
  RUN_TEST(test_nunca_contem_a_sequencia_digitada);
  RUN_TEST(test_buffer_pequeno_retorna_zero);
  return UNITY_END();
}
