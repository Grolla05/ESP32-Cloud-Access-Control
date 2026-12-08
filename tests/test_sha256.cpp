#include <string.h>
#include "unity.h"
#include "sha256.h"

void setUp() {}
void tearDown() {}

static void hexDe(const char* texto, char hex[65]) {
  Sha256 h;
  h.atualiza(texto);
  uint8_t d[32];
  h.finaliza(d);
  sha256ParaHex(d, hex);
}

static void test_vazio_fips() {
  char hex[65];
  hexDe("", hex);
  TEST_ASSERT_EQUAL_STRING("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", hex);
}

static void test_abc_fips() {
  char hex[65];
  hexDe("abc", hex);
  TEST_ASSERT_EQUAL_STRING("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", hex);
}

static void test_dois_blocos_fips() {  // 56 bytes: força um bloco extra de padding
  char hex[65];
  hexDe("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", hex);
  TEST_ASSERT_EQUAL_STRING("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", hex);
}

static void test_um_milhao_de_a_em_pedacos() {
  Sha256 h;
  uint8_t bloco[1000];
  memset(bloco, 'a', sizeof(bloco));
  for (int i = 0; i < 1000; i++) h.atualiza(bloco, sizeof(bloco));
  uint8_t d[32];
  char hex[65];
  h.finaliza(d);
  sha256ParaHex(d, hex);
  TEST_ASSERT_EQUAL_STRING("cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0", hex);
}

static void test_atualizacoes_parciais_equivalem_a_uma() {
  Sha256 a, b;
  a.atualiza("sal:");
  a.atualiza("1324");
  b.atualiza("sal:1324");
  uint8_t da[32], db[32];
  a.finaliza(da);
  b.finaliza(db);
  TEST_ASSERT_EQUAL_MEMORY(db, da, 32);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_vazio_fips);
  RUN_TEST(test_abc_fips);
  RUN_TEST(test_dois_blocos_fips);
  RUN_TEST(test_um_milhao_de_a_em_pedacos);
  RUN_TEST(test_atualizacoes_parciais_equivalem_a_uma);
  return UNITY_END();
}
