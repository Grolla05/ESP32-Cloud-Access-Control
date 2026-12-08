#pragma once
// Formatação de horário (Unix UTC -> texto) em C++ puro, sem depender de time.h/TZ.
// O firmware obtém o epoch via NTP (configTzTime + time()); aqui só formatamos.
#include <stddef.h>
#include <stdint.h>

struct DataHora {
  int32_t ano;
  uint8_t mes, dia, hora, minuto, segundo;
};

// Epoch abaixo disso = relógio ainda não sincronizado pelo NTP (2023-11-14).
const uint32_t EPOCH_MINIMO_VALIDO = 1700000000UL;
inline bool epochValido(uint32_t epoch) { return epoch >= EPOCH_MINIMO_VALIDO; }

// Converte segundos desde 1970-01-01 (pode incluir o deslocamento do fuso) em data civil.
DataHora epochParaDataHora(int64_t segundos);

// ISO 8601 com fuso: "2026-12-08T13:05:09-03:00" (25 chars). fusoMin = -180 para Brasília.
// Retorna false se o buffer for pequeno (mínimo 26 bytes).
bool formatarIso8601(uint32_t epochUtc, int16_t fusoMin, char* saida, size_t max);

// Curto para a OLED: "08/12 13:05" (11 chars). Mínimo 12 bytes.
bool formatarCurto(uint32_t epochUtc, int16_t fusoMin, char* saida, size_t max);

// Duração para a OLED: "45s", "2m05s", "1h02m". Mínimo 8 bytes.
bool formatarDuracao(uint32_t segundos, char* saida, size_t max);
