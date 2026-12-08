#pragma once
// Verificador de senha por sequência de botões + bloqueio com backoff crescente.
// C++ puro (sem Arduino.h): o tempo entra como parâmetro (millis() no firmware).
//
// A senha nunca fica em texto puro: o firmware guarda só
//   SHA-256( sal + ":" + sequência )   ex.: sal "abc", botões 1-3-2-4 -> "abc:1324"
// em hex (64 caracteres), definido em secrets.h. Gere com tools/gerar_hash.py.
#include <stddef.h>
#include <stdint.h>

// Calcula o hash hex (64 chars + '\0') de uma sequência de dígitos '1'..'9'.
void senhaHashHex(const char* sal, const char* sequencia, char saida[65]);

// Compara dois hashes hex em tempo constante (não vaza onde difere), ignorando maiúsculas.
bool hashIgual(const char* a, const char* b);

enum class Resultado : uint8_t {
  Nenhum,      // nada aconteceu neste ciclo
  Digitando,   // tecla aceita, sequência em andamento
  Cancelado,   // pausa com menos dígitos que o mínimo: descartado, não conta como erro
  Liberado,    // sequência correta
  Negado,      // sequência errada (ainda não bloqueou)
  Bloqueou,    // sequência errada que atingiu o limite: bloqueio iniciado
  Ignorado,    // tecla durante bloqueio
  Desbloqueou  // fim do tempo de bloqueio
};

struct ConfigSenha {
  uint8_t  minDigitos     = 3;
  uint8_t  maxDigitos     = 4;
  uint32_t tempoOciosoMs  = 2500;          // pausa que envia a sequência digitada
  uint8_t  maxErros       = 3;             // erros seguidos até bloquear
  uint32_t bloqueioBaseMs = 30000;         // 1º bloqueio; dobra a cada novo bloqueio
  uint32_t bloqueioMaxMs  = 15UL * 60000;  // teto do backoff
};

class ControleSenha {
 public:
  ControleSenha(const char* hashHex, const char* sal, const ConfigSenha& cfg = ConfigSenha());

  // Botão 1..9 apertado. Ao chegar em maxDigitos a sequência é verificada na hora.
  Resultado tecla(uint8_t botao, uint32_t agora);
  // Chamar todo loop: envia a sequência após a pausa e encerra o bloqueio.
  Resultado atualiza(uint32_t agora);

  uint8_t  digitados() const { return n_; }
  bool     bloqueado() const { return bloqueado_; }
  uint32_t bloqueioRestanteMs(uint32_t agora) const;
  uint32_t duracaoBloqueioMs() const { return duracao_; }  // do bloqueio atual/último
  uint8_t  errosSeguidos() const { return erros_; }
  uint8_t  nivelBloqueio() const { return nivel_; }         // nº de bloqueios desde o último acerto
  uint8_t  ultimaTentativaDigitos() const { return ultimosDigitos_; }

  // Duração do bloqueio para um nível (1 = primeiro): base * 2^(nivel-1), com teto.
  uint32_t duracaoParaNivel(uint8_t nivel) const;

  // Restaura o estado salvo na NVS após reboot (impede burlar o bloqueio desligando a placa).
  // Se estava bloqueado, recomeça o bloqueio do nível atual a partir de "agora".
  void restaurar(uint8_t erros, uint8_t nivel, bool estavaBloqueado, uint32_t agora);

 private:
  Resultado verificar(uint32_t agora);
  void      iniciarBloqueio(uint32_t agora);

  char        hash_[65];
  const char* sal_;
  ConfigSenha cfg_;
  char        seq_[10];
  uint8_t     n_ = 0;
  uint32_t    ultimaTecla_ = 0;
  uint8_t     erros_ = 0;
  uint8_t     nivel_ = 0;
  bool        bloqueado_ = false;
  uint32_t    inicioBloqueio_ = 0;
  uint32_t    duracao_ = 0;
  uint8_t     ultimosDigitos_ = 0;
};
