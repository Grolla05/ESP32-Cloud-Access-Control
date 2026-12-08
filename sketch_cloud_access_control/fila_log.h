#pragma once
// Fila de eventos de acesso para envio à nuvem, com persistência em bytes
// (o firmware grava o blob na NVS via Preferences; aqui é C++ puro e testável).
// Cheia: descarta o evento mais antigo e conta em descartados().
#include <stddef.h>
#include <stdint.h>

enum class TipoEvento : uint8_t {
  Boot      = 1,  // placa ligou
  Liberado  = 2,  // senha correta
  Negado    = 3,  // senha errada
  Bloqueio  = 4,  // 3º erro seguido: bloqueio iniciado
};

struct Evento {
  uint32_t seq       = 0;  // número sequencial (persistido) — servidor usa para descartar duplicatas
  uint32_t epoch     = 0;  // Unix UTC; 0 = sem horário (NTP ainda não sincronizou)
  uint32_t ms        = 0;  // millis() no momento do evento
  uint16_t boot      = 0;  // contador de boots (para saber se "ms" ainda vale)
  uint8_t  tipo      = 0;  // TipoEvento
  uint8_t  erros     = 0;  // erros seguidos depois da tentativa
  uint8_t  digitos   = 0;  // tamanho da sequência tentada (nunca a sequência)
  uint8_t  nivel     = 0;  // nível de bloqueio
  uint32_t bloqueioS = 0;  // duração do bloqueio iniciado, em segundos
};

class FilaLog {
 public:
  static const size_t CAPACIDADE = 32;
  static const size_t BYTES_EVENTO = 22;
  static const size_t BYTES_CABECALHO = 8;  // 'L','Q', versão, n, descartados(u32)
  static const size_t BYTES_MAX = BYTES_CABECALHO + CAPACIDADE * BYTES_EVENTO + 1;  // + checksum

  void   inserir(const Evento& e);
  bool   frente(Evento& e) const;
  bool   remover();
  void   limpar();
  size_t tamanho() const { return n_; }
  bool   vazia() const { return n_ == 0; }
  bool   cheia() const { return n_ == CAPACIDADE; }
  uint32_t descartados() const { return descartados_; }
  const Evento& em(size_t i) const { return itens_[(ini_ + i) % CAPACIDADE]; }

  // Preenche o horário de eventos do boot atual gravados antes do NTP sincronizar:
  // epoch = epochAgora - (msAgora - ms)/1000. Eventos de boots anteriores ficam sem horário.
  // Retorna quantos foram ajustados.
  size_t resolverHorario(uint16_t bootAtual, uint32_t epochAgora, uint32_t msAgora);

  // Serializa para bytes (little-endian + checksum). Retorna bytes escritos, 0 se não couber.
  size_t serializar(uint8_t* buf, size_t max) const;
  // Restaura de bytes. Retorna false (e deixa a fila vazia) se o blob for inválido.
  bool   desserializar(const uint8_t* buf, size_t len);

 private:
  Evento   itens_[CAPACIDADE];
  size_t   ini_ = 0;
  size_t   n_ = 0;
  uint32_t descartados_ = 0;
};
