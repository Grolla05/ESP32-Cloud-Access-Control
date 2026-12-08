#pragma once
// Serialização do evento de acesso em JSON para o POST ao Google Apps Script.
// C++ puro, sem alocação dinâmica (buffer fornecido pelo chamador).
#include <stddef.h>
#include <stdint.h>
#include "fila_log.h"

// "boot", "liberado", "negado", "bloqueio" ou "desconhecido".
const char* nomeEvento(uint8_t tipo);

// Escreve em "saida" algo como:
// {"token":"...","dispositivo":"porta-01","seq":7,"evento":"negado",
//  "horario":"2026-12-08T13:05:09-03:00","epoch":1796742309,"erros":2,"digitos":4,
//  "nivel":0,"bloqueio_s":0,"boot":3,"uptime_s":125}
// "horario" e "epoch" viram null quando o evento não tem horário (NTP ausente).
// Strings são escapadas. Retorna o tamanho (sem '\0') ou 0 se não couber.
size_t eventoParaJson(const Evento& e, const char* dispositivo, const char* token, int16_t fusoMin,
                      char* saida, size_t max);

// Escapa uma string para JSON (sem as aspas). Retorna o tamanho ou 0 se não couber.
size_t escaparJson(const char* in, char* saida, size_t max);
