#include "senha.h"
#include <string.h>
#include "sha256.h"

void senhaHashHex(const char* sal, const char* sequencia, char saida[65]) {
  Sha256 h;
  h.atualiza(sal);
  h.atualiza(":");
  h.atualiza(sequencia);
  uint8_t dig[32];
  h.finaliza(dig);
  sha256ParaHex(dig, saida);
}

static char minuscula(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }

bool hashIgual(const char* a, const char* b) {
  if (!a || !b || strlen(a) != 64 || strlen(b) != 64) return false;
  uint8_t dif = 0;
  for (int i = 0; i < 64; i++) dif |= (uint8_t)(minuscula(a[i]) ^ minuscula(b[i]));
  return dif == 0;
}

ControleSenha::ControleSenha(const char* hashHex, const char* sal, const ConfigSenha& cfg)
    : sal_(sal), cfg_(cfg) {
  strncpy(hash_, hashHex ? hashHex : "", sizeof(hash_) - 1);
  hash_[64] = '\0';
  if (cfg_.maxDigitos > sizeof(seq_) - 1) cfg_.maxDigitos = sizeof(seq_) - 1;
  if (cfg_.minDigitos < 1) cfg_.minDigitos = 1;
  if (cfg_.minDigitos > cfg_.maxDigitos) cfg_.minDigitos = cfg_.maxDigitos;
  if (cfg_.maxErros < 1) cfg_.maxErros = 1;
  memset(seq_, 0, sizeof(seq_));
}

uint32_t ControleSenha::duracaoParaNivel(uint8_t nivel) const {
  if (nivel == 0) return 0;
  uint64_t d = cfg_.bloqueioBaseMs;
  for (uint8_t i = 1; i < nivel && d < cfg_.bloqueioMaxMs; i++) d *= 2;
  return d > cfg_.bloqueioMaxMs ? cfg_.bloqueioMaxMs : (uint32_t)d;
}

uint32_t ControleSenha::bloqueioRestanteMs(uint32_t agora) const {
  if (!bloqueado_) return 0;
  uint32_t passou = agora - inicioBloqueio_;  // aritmética sem sinal: seguro no overflow
  return passou >= duracao_ ? 0 : duracao_ - passou;
}

void ControleSenha::iniciarBloqueio(uint32_t agora) {
  if (nivel_ < 255) nivel_++;
  erros_ = 0;
  bloqueado_ = true;
  inicioBloqueio_ = agora;
  duracao_ = duracaoParaNivel(nivel_);
}

Resultado ControleSenha::verificar(uint32_t agora) {
  seq_[n_] = '\0';
  ultimosDigitos_ = n_;
  char calc[65];
  senhaHashHex(sal_, seq_, calc);
  bool ok = (n_ >= cfg_.minDigitos) && hashIgual(calc, hash_);
  memset(seq_, 0, sizeof(seq_));
  memset(calc, 0, sizeof(calc));
  n_ = 0;
  if (ok) {
    erros_ = 0;
    nivel_ = 0;
    return Resultado::Liberado;
  }
  if (++erros_ >= cfg_.maxErros) {
    iniciarBloqueio(agora);
    return Resultado::Bloqueou;
  }
  return Resultado::Negado;
}

Resultado ControleSenha::tecla(uint8_t botao, uint32_t agora) {
  if (bloqueado_) {
    if (bloqueioRestanteMs(agora) > 0) return Resultado::Ignorado;
    bloqueado_ = false;  // acabou entre dois atualiza(): aceita a tecla
  }
  if (botao < 1 || botao > 9) return Resultado::Nenhum;
  seq_[n_++] = (char)('0' + botao);
  ultimaTecla_ = agora;
  if (n_ >= cfg_.maxDigitos) return verificar(agora);
  return Resultado::Digitando;
}

Resultado ControleSenha::atualiza(uint32_t agora) {
  if (bloqueado_) {
    if (bloqueioRestanteMs(agora) == 0) {
      bloqueado_ = false;
      return Resultado::Desbloqueou;
    }
    return Resultado::Nenhum;
  }
  if (n_ > 0 && (uint32_t)(agora - ultimaTecla_) >= cfg_.tempoOciosoMs) {
    if (n_ < cfg_.minDigitos) {
      memset(seq_, 0, sizeof(seq_));
      n_ = 0;
      return Resultado::Cancelado;
    }
    return verificar(agora);
  }
  return Resultado::Nenhum;
}

void ControleSenha::restaurar(uint8_t erros, uint8_t nivel, bool estavaBloqueado, uint32_t agora) {
  erros_ = erros < cfg_.maxErros ? erros : (uint8_t)(cfg_.maxErros - 1);
  nivel_ = nivel;
  n_ = 0;
  bloqueado_ = false;
  if (estavaBloqueado && nivel_ > 0) {
    bloqueado_ = true;
    inicioBloqueio_ = agora;
    duracao_ = duracaoParaNivel(nivel_);
  }
}
