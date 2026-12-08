#include "fila_log.h"

namespace {
const uint8_t VERSAO = 1;

void poe16(uint8_t*& p, uint16_t v) { *p++ = (uint8_t)v; *p++ = (uint8_t)(v >> 8); }
void poe32(uint8_t*& p, uint32_t v) { for (int i = 0; i < 4; i++) *p++ = (uint8_t)(v >> (8 * i)); }
uint16_t le16(const uint8_t*& p) { uint16_t v = (uint16_t)(p[0] | (p[1] << 8)); p += 2; return v; }
uint32_t le32(const uint8_t*& p) {
  uint32_t v = (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
  p += 4;
  return v;
}
uint8_t checksum(const uint8_t* b, size_t n) {  // Fletcher-8 simples
  uint8_t s1 = 0, s2 = 0;
  for (size_t i = 0; i < n; i++) { s1 = (uint8_t)(s1 + b[i]); s2 = (uint8_t)(s2 + s1); }
  return (uint8_t)(s1 ^ (s2 << 1) ^ 0x5A);
}
}  // namespace

void FilaLog::inserir(const Evento& e) {
  if (n_ == CAPACIDADE) {
    ini_ = (ini_ + 1) % CAPACIDADE;
    n_--;
    descartados_++;
  }
  itens_[(ini_ + n_) % CAPACIDADE] = e;
  n_++;
}

bool FilaLog::frente(Evento& e) const {
  if (n_ == 0) return false;
  e = itens_[ini_];
  return true;
}

bool FilaLog::remover() {
  if (n_ == 0) return false;
  ini_ = (ini_ + 1) % CAPACIDADE;
  n_--;
  return true;
}

void FilaLog::limpar() { ini_ = 0; n_ = 0; descartados_ = 0; }

size_t FilaLog::resolverHorario(uint16_t bootAtual, uint32_t epochAgora, uint32_t msAgora) {
  size_t ajustados = 0;
  for (size_t i = 0; i < n_; i++) {
    Evento& e = itens_[(ini_ + i) % CAPACIDADE];
    if (e.epoch != 0 || e.boot != bootAtual) continue;
    uint32_t atrasoS = (uint32_t)(msAgora - e.ms) / 1000;
    if (atrasoS > epochAgora) continue;
    e.epoch = epochAgora - atrasoS;
    ajustados++;
  }
  return ajustados;
}

size_t FilaLog::serializar(uint8_t* buf, size_t max) const {
  size_t total = BYTES_CABECALHO + n_ * BYTES_EVENTO + 1;
  if (!buf || max < total) return 0;
  uint8_t* p = buf;
  *p++ = 'L'; *p++ = 'Q'; *p++ = VERSAO; *p++ = (uint8_t)n_;
  poe32(p, descartados_);
  for (size_t i = 0; i < n_; i++) {
    const Evento& e = em(i);
    poe32(p, e.seq); poe32(p, e.epoch); poe32(p, e.ms); poe16(p, e.boot);
    *p++ = e.tipo; *p++ = e.erros; *p++ = e.digitos; *p++ = e.nivel;
    poe32(p, e.bloqueioS);
  }
  *p = checksum(buf, total - 1);
  return total;
}

bool FilaLog::desserializar(const uint8_t* buf, size_t len) {
  limpar();
  if (!buf || len < BYTES_CABECALHO + 1) return false;
  if (buf[0] != 'L' || buf[1] != 'Q' || buf[2] != VERSAO) return false;
  size_t n = buf[3];
  size_t total = BYTES_CABECALHO + n * BYTES_EVENTO + 1;
  if (n > CAPACIDADE || len < total) return false;
  if (checksum(buf, total - 1) != buf[total - 1]) return false;
  const uint8_t* p = buf + 4;
  uint32_t desc = le32(p);
  for (size_t i = 0; i < n; i++) {
    Evento e;
    e.seq = le32(p); e.epoch = le32(p); e.ms = le32(p); e.boot = le16(p);
    e.tipo = *p++; e.erros = *p++; e.digitos = *p++; e.nivel = *p++;
    e.bloqueioS = le32(p);
    inserir(e);
  }
  descartados_ = desc;
  return true;
}
