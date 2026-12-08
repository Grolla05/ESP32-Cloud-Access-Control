#include "timestamp.h"
#include <stdio.h>

// Algoritmo "days_from_civil" invertido (Howard Hinnant), válido para qualquer data.
DataHora epochParaDataHora(int64_t segundos) {
  int64_t dias = segundos / 86400;
  int64_t resto = segundos % 86400;
  if (resto < 0) { resto += 86400; dias--; }
  dias += 719468;
  int64_t era = (dias >= 0 ? dias : dias - 146096) / 146097;
  int64_t doe = dias - era * 146097;
  int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  int64_t mp = (5 * doy + 2) / 153;
  DataHora d;
  d.dia = (uint8_t)(doy - (153 * mp + 2) / 5 + 1);
  d.mes = (uint8_t)(mp < 10 ? mp + 3 : mp - 9);
  d.ano = (int32_t)(yoe + era * 400 + (d.mes <= 2 ? 1 : 0));
  d.hora = (uint8_t)(resto / 3600);
  d.minuto = (uint8_t)((resto % 3600) / 60);
  d.segundo = (uint8_t)(resto % 60);
  return d;
}

bool formatarIso8601(uint32_t epochUtc, int16_t fusoMin, char* saida, size_t max) {
  if (!saida || max < 26) return false;
  DataHora d = epochParaDataHora((int64_t)epochUtc + (int64_t)fusoMin * 60);
  int f = fusoMin < 0 ? -fusoMin : fusoMin;
  snprintf(saida, max, "%04d-%02u-%02uT%02u:%02u:%02u%c%02d:%02d", (int)d.ano, d.mes, d.dia, d.hora,
           d.minuto, d.segundo, fusoMin < 0 ? '-' : '+', (f / 60) % 100, f % 60);
  return true;
}

bool formatarCurto(uint32_t epochUtc, int16_t fusoMin, char* saida, size_t max) {
  if (!saida || max < 12) return false;
  DataHora d = epochParaDataHora((int64_t)epochUtc + (int64_t)fusoMin * 60);
  snprintf(saida, max, "%02u/%02u %02u:%02u", d.dia, d.mes, d.hora, d.minuto);
  return true;
}

bool formatarDuracao(uint32_t s, char* saida, size_t max) {
  if (!saida || max < 8) return false;
  if (s < 60)
    snprintf(saida, max, "%us", (unsigned)s);
  else if (s < 3600)
    snprintf(saida, max, "%um%02us", (unsigned)(s / 60), (unsigned)(s % 60));
  else
    snprintf(saida, max, "%uh%02um", (unsigned)((s / 3600) % 100), (unsigned)((s % 3600) / 60));
  return true;
}
