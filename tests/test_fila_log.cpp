#include <string.h>
#include "unity.h"
#include "fila_log.h"

void setUp() {}
void tearDown() {}

static Evento ev(uint32_t seq, uint8_t tipo = (uint8_t)TipoEvento::Negado) {
  Evento e;
  e.seq = seq; e.tipo = tipo; e.epoch = 1796742309u + seq; e.ms = 1000 * seq; e.boot = 3;
  e.erros = 1; e.digitos = 4; e.nivel = 0; e.bloqueioS = 0;
  return e;
}

static void test_fila_vazia() {
  FilaLog f;
  Evento e;
  TEST_ASSERT_TRUE(f.vazia());
  TEST_ASSERT_FALSE(f.frente(e));
  TEST_ASSERT_FALSE(f.remover());
}

static void test_fifo_preserva_ordem() {
  FilaLog f;
  for (uint32_t i = 1; i <= 3; i++) f.inserir(ev(i));
  Evento e;
  for (uint32_t i = 1; i <= 3; i++) {
    TEST_ASSERT_TRUE(f.frente(e));
    TEST_ASSERT_EQUAL_UINT32(i, e.seq);
    TEST_ASSERT_TRUE(f.remover());
  }
  TEST_ASSERT_TRUE(f.vazia());
}

static void test_frente_nao_remove() {  // só remove depois do POST confirmado
  FilaLog f;
  f.inserir(ev(7));
  Evento e;
  f.frente(e); f.frente(e);
  TEST_ASSERT_EQUAL(1, f.tamanho());
}

static void test_cheia_descarta_mais_antigo() {
  FilaLog f;
  for (uint32_t i = 1; i <= FilaLog::CAPACIDADE + 5; i++) f.inserir(ev(i));
  TEST_ASSERT_TRUE(f.cheia());
  TEST_ASSERT_EQUAL_UINT32(5, f.descartados());
  Evento e;
  f.frente(e);
  TEST_ASSERT_EQUAL_UINT32(6, e.seq);
  TEST_ASSERT_EQUAL_UINT32(FilaLog::CAPACIDADE + 5, f.em(f.tamanho() - 1).seq);
}

static void test_serializa_e_restaura_igual() {
  FilaLog f;
  for (uint32_t i = 1; i <= 5; i++) f.inserir(ev(i, (uint8_t)TipoEvento::Bloqueio));
  f.remover();  // início fora da posição 0 do buffer circular
  uint8_t buf[FilaLog::BYTES_MAX];
  size_t n = f.serializar(buf, sizeof(buf));
  TEST_ASSERT_EQUAL(FilaLog::BYTES_CABECALHO + 4 * FilaLog::BYTES_EVENTO + 1, n);
  FilaLog g;
  TEST_ASSERT_TRUE(g.desserializar(buf, n));
  TEST_ASSERT_EQUAL(4, g.tamanho());
  for (size_t i = 0; i < 4; i++) {
    const Evento& a = f.em(i);
    const Evento& b = g.em(i);
    TEST_ASSERT_EQUAL_UINT32(a.seq, b.seq);
    TEST_ASSERT_EQUAL_UINT32(a.epoch, b.epoch);
    TEST_ASSERT_EQUAL_UINT32(a.ms, b.ms);
    TEST_ASSERT_EQUAL_UINT16(a.boot, b.boot);
    TEST_ASSERT_EQUAL_UINT8(a.tipo, b.tipo);
    TEST_ASSERT_EQUAL_UINT8(a.digitos, b.digitos);
  }
}

static void test_serializa_cheia_com_descartados() {
  FilaLog f;
  for (uint32_t i = 1; i <= 40; i++) f.inserir(ev(i));
  uint8_t buf[FilaLog::BYTES_MAX];
  size_t n = f.serializar(buf, sizeof(buf));
  TEST_ASSERT_EQUAL(FilaLog::BYTES_MAX, n);
  FilaLog g;
  TEST_ASSERT_TRUE(g.desserializar(buf, n));
  TEST_ASSERT_EQUAL_UINT32(8, g.descartados());
  TEST_ASSERT_EQUAL_UINT32(9, g.em(0).seq);
}

static void test_buffer_pequeno_nao_serializa() {
  FilaLog f;
  f.inserir(ev(1));
  uint8_t buf[10];
  TEST_ASSERT_EQUAL(0, f.serializar(buf, sizeof(buf)));
}

static void test_blob_corrompido_rejeitado() {
  FilaLog f;
  f.inserir(ev(1)); f.inserir(ev(2));
  uint8_t buf[FilaLog::BYTES_MAX];
  size_t n = f.serializar(buf, sizeof(buf));
  buf[12] ^= 0x01;
  FilaLog g;
  TEST_ASSERT_FALSE(g.desserializar(buf, n));
  TEST_ASSERT_TRUE(g.vazia());
}

static void test_blob_invalido_ou_truncado() {
  FilaLog g;
  uint8_t lixo[16] = {0};
  TEST_ASSERT_FALSE(g.desserializar(lixo, sizeof(lixo)));
  TEST_ASSERT_FALSE(g.desserializar(nullptr, 0));
  FilaLog f;
  f.inserir(ev(1));
  uint8_t buf[FilaLog::BYTES_MAX];
  size_t n = f.serializar(buf, sizeof(buf));
  TEST_ASSERT_FALSE(g.desserializar(buf, n - 1));
}

static void test_resolver_horario_so_do_boot_atual() {
  FilaLog f;
  Evento a; a.seq = 1; a.boot = 2; a.ms = 5000;   // boot anterior: não dá para saber
  Evento b; b.seq = 2; b.boot = 3; b.ms = 4000;   // boot atual, sem NTP
  Evento c = ev(3);                                // já tem horário
  f.inserir(a); f.inserir(b); f.inserir(c);
  TEST_ASSERT_EQUAL(1, f.resolverHorario(3, 1796742309u, 64000));
  TEST_ASSERT_EQUAL_UINT32(0, f.em(0).epoch);
  TEST_ASSERT_EQUAL_UINT32(1796742309u - 60, f.em(1).epoch);
  TEST_ASSERT_EQUAL_UINT32(ev(3).epoch, f.em(2).epoch);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_fila_vazia);
  RUN_TEST(test_fifo_preserva_ordem);
  RUN_TEST(test_frente_nao_remove);
  RUN_TEST(test_cheia_descarta_mais_antigo);
  RUN_TEST(test_serializa_e_restaura_igual);
  RUN_TEST(test_serializa_cheia_com_descartados);
  RUN_TEST(test_buffer_pequeno_nao_serializa);
  RUN_TEST(test_blob_corrompido_rejeitado);
  RUN_TEST(test_blob_invalido_ou_truncado);
  RUN_TEST(test_resolver_horario_so_do_boot_atual);
  return UNITY_END();
}
