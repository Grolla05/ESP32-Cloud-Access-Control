// Confere a estrutura do bundle de raízes usado em setCACert(): um PEM malformado
// só apareceria na placa como falha de handshake TLS, difícil de diagnosticar.
#include <stdint.h>
#include <string.h>
#include <string>
#include <vector>
#include "unity.h"
#include "google_ca.h"

void setUp() {}
void tearDown() {}

static const char* INICIO = "-----BEGIN CERTIFICATE-----";
static const char* FIM = "-----END CERTIFICATE-----";

static std::vector<std::string> blocos() {
  std::vector<std::string> v;
  std::string s(GOOGLE_ROOT_CA);
  size_t p = 0;
  while ((p = s.find(INICIO, p)) != std::string::npos) {
    size_t a = p + strlen(INICIO);
    size_t b = s.find(FIM, a);
    if (b == std::string::npos) break;
    v.push_back(s.substr(a, b - a));
    p = b + strlen(FIM);
  }
  return v;
}

static int valor64(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

static std::vector<uint8_t> decodifica(const std::string& b64, bool& ok) {
  std::vector<uint8_t> out;
  uint32_t acc = 0;
  int bits = 0;
  ok = true;
  for (char c : b64) {
    if (c == '\n' || c == '\r') continue;
    if (c == '=') break;
    int v = valor64(c);
    if (v < 0) { ok = false; return out; }
    acc = (acc << 6) | (uint32_t)v;
    bits += 6;
    if (bits >= 8) { bits -= 8; out.push_back((uint8_t)(acc >> bits)); }
  }
  return out;
}

static void test_duas_raizes_no_bundle() {
  TEST_ASSERT_EQUAL(2, (int)blocos().size());
}

static void test_cada_bloco_e_base64_valido_e_der_completo() {
  for (const std::string& b : blocos()) {
    bool ok;
    std::vector<uint8_t> der = decodifica(b, ok);
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_TRUE(der.size() > 400);
    // DER: SEQUENCE (0x30) com comprimento longo de 2 bytes (0x82) = tamanho total - 4
    TEST_ASSERT_EQUAL_HEX8(0x30, der[0]);
    TEST_ASSERT_EQUAL_HEX8(0x82, der[1]);
    TEST_ASSERT_EQUAL((int)der.size() - 4, (der[2] << 8) | der[3]);
  }
}

static void test_contem_os_nomes_das_raizes_gts() {
  // O nome do emissor fica em texto (PrintableString) dentro do DER.
  int r1 = 0, r4 = 0;
  for (const std::string& b : blocos()) {
    bool ok;
    std::vector<uint8_t> der = decodifica(b, ok);
    std::string bin(der.begin(), der.end());
    if (bin.find("GTS Root R1") != std::string::npos) r1++;
    if (bin.find("GTS Root R4") != std::string::npos) r4++;
  }
  TEST_ASSERT_EQUAL(1, r1);
  TEST_ASSERT_EQUAL(1, r4);
}

static void test_linhas_pem_com_ate_64_colunas() {
  std::string s(GOOGLE_ROOT_CA);
  size_t ini = 0;
  while (ini < s.size()) {
    size_t fim = s.find('\n', ini);
    if (fim == std::string::npos) fim = s.size();
    TEST_ASSERT_TRUE(fim - ini <= 64);
    ini = fim + 1;
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_duas_raizes_no_bundle);
  RUN_TEST(test_cada_bloco_e_base64_valido_e_der_completo);
  RUN_TEST(test_contem_os_nomes_das_raizes_gts);
  RUN_TEST(test_linhas_pem_com_ate_64_colunas);
  return UNITY_END();
}
