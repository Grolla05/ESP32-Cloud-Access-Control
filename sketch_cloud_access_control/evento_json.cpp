#include "evento_json.h"
#include <stdio.h>
#include <string.h>
#include "timestamp.h"

const char* nomeEvento(uint8_t tipo) {
  switch ((TipoEvento)tipo) {
    case TipoEvento::Boot: return "boot";
    case TipoEvento::Liberado: return "liberado";
    case TipoEvento::Negado: return "negado";
    case TipoEvento::Bloqueio: return "bloqueio";
  }
  return "desconhecido";
}

size_t escaparJson(const char* in, char* saida, size_t max) {
  if (!saida || max == 0) return 0;
  size_t o = 0;
  for (const char* p = in ? in : ""; *p; p++) {
    unsigned char c = (unsigned char)*p;
    char tmp[7];
    const char* rep = nullptr;
    size_t n = 1;
    if (c == '"') rep = "\\\"";
    else if (c == '\\') rep = "\\\\";
    else if (c == '\n') rep = "\\n";
    else if (c == '\r') rep = "\\r";
    else if (c == '\t') rep = "\\t";
    else if (c < 0x20) { snprintf(tmp, sizeof(tmp), "\\u%04x", (unsigned)c); rep = tmp; }
    if (rep) n = strlen(rep);
    if (o + n >= max) { saida[0] = '\0'; return 0; }
    if (rep) memcpy(saida + o, rep, n); else saida[o] = (char)c;
    o += n;
  }
  saida[o] = '\0';
  return o;
}

size_t eventoParaJson(const Evento& e, const char* dispositivo, const char* token, int16_t fusoMin,
                      char* saida, size_t max) {
  if (!saida || max == 0) return 0;
  char disp[64], tok[96];
  if (!escaparJson(dispositivo, disp, sizeof(disp)) && dispositivo && *dispositivo) return 0;
  if (!escaparJson(token, tok, sizeof(tok)) && token && *token) return 0;
  char horario[40], epoch[16];
  if (e.epoch != 0) {
    char iso[26];
    formatarIso8601(e.epoch, fusoMin, iso, sizeof(iso));
    snprintf(horario, sizeof(horario), "\"%s\"", iso);
    snprintf(epoch, sizeof(epoch), "%lu", (unsigned long)e.epoch);
  } else {
    strcpy(horario, "null");
    strcpy(epoch, "null");
  }
  int n = snprintf(saida, max,
                   "{\"token\":\"%s\",\"dispositivo\":\"%s\",\"seq\":%lu,\"evento\":\"%s\","
                   "\"horario\":%s,\"epoch\":%s,\"erros\":%u,\"digitos\":%u,\"nivel\":%u,"
                   "\"bloqueio_s\":%lu,\"boot\":%u,\"uptime_s\":%lu}",
                   tok, disp, (unsigned long)e.seq, nomeEvento(e.tipo), horario, epoch, e.erros,
                   e.digitos, e.nivel, (unsigned long)e.bloqueioS, e.boot, (unsigned long)(e.ms / 1000));
  if (n < 0 || (size_t)n >= max) { saida[0] = '\0'; return 0; }
  return (size_t)n;
}
