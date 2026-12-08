#pragma once
// SHA-256 em C++ puro (sem Arduino.h), para guardar a senha só como hash.
// Testável no host com os vetores oficiais do FIPS 180-4.
#include <stddef.h>
#include <stdint.h>

class Sha256 {
 public:
  Sha256();
  void atualiza(const uint8_t* dados, size_t tamanho);
  void atualiza(const char* texto);
  void finaliza(uint8_t saida[32]);

 private:
  void bloco(const uint8_t* b);
  uint32_t h_[8];
  uint8_t  buf_[64];
  size_t   usados_;
  uint64_t bits_;
};

// Converte 32 bytes em 64 caracteres hex minúsculos + '\0'.
void sha256ParaHex(const uint8_t dig[32], char hex[65]);
