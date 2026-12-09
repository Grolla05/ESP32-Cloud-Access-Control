/*
 * Controle de Acesso com Log na Nuvem — ESP32 + OLED SSD1306
 * Autor: Felipe Grolla
 *
 * Senha por sequência de 3–4 botões, bloqueio após 3 erros com backoff crescente,
 * feedback por LED/buzzer/OLED e registro de cada tentativa numa planilha Google
 * (HTTP POST JSON para um Web App do Google Apps Script). Sem rede, os eventos
 * esperam numa fila gravada na NVS (Preferences) e são enviados depois.
 *
 *   GPIO32 -> botão 1      GPIO33 -> botão 2      (outro lado no GND, INPUT_PULLUP)
 *   GPIO25 -> botão 3      GPIO26 -> botão 4
 *   GPIO27 -> LED verde (330R)    GPIO14 -> LED vermelho (330R)
 *   GPIO13 -> buzzer passivo (via transistor NPN 2N2222, base com 1k)
 *   GPIO4  -> IN do módulo relé (trava/fechadura) — opcional
 *   GPIO21 -> SDA da OLED  GPIO22 -> SCL da OLED  3V3 -> VCC da OLED
 *
 * Lógica testável (sem Arduino.h): senha.h (verificador + bloqueio), fila_log.h
 * (fila + blob da NVS), evento_json.h (JSON do POST), timestamp.h (horário).
 * Este .ino só cuida de hardware, rede e desenho.
 * Credenciais: copie secrets_example.h para secrets.h e preencha.
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Wire.h>
#include <time.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"
#include "debounce.h"
#include "senha.h"
#include "fila_log.h"
#include "evento_json.h"
#include "timestamp.h"
#include "google_ca.h"

#define OLED_LARGURA   128
#define OLED_ALTURA     64
#define OLED_ENDERECO 0x3C

const uint8_t PIN_SDA        = 21;
const uint8_t PIN_SCL        = 22;
const uint8_t PIN_BOTOES[4]  = {32, 33, 25, 26};
const uint8_t PIN_LED_VERDE  = 27;
const uint8_t PIN_LED_VERM   = 14;
const uint8_t PIN_BUZZER     = 13;
const uint8_t PIN_RELE       = 4;
const bool    RELE_ATIVO_ALTO = true;   // troque se o seu módulo aciona com LOW

#define WIFI_RETRY_MS        10000UL
#define FRAME_MS               100UL
#define LIBERADO_MS           3000UL    // tempo com a trava aberta / LED verde
#define NEGADO_MS             1200UL
#define ENVIO_INTERVALO_MS    2000UL    // intervalo entre POSTs com fila cheia
#define ENVIO_BACKOFF_MAX_MS 60000UL    // falhas seguidas dobram até aqui
#define HTTP_TIMEOUT_MS       8000UL

Adafruit_SSD1306 display(OLED_LARGURA, OLED_ALTURA, &Wire, -1);
Debounce botoes[4] = {Debounce(40, true), Debounce(40, true), Debounce(40, true), Debounce(40, true)};
ControleSenha controle(SENHA_HASH, SENHA_SAL);
FilaLog fila;
Preferences prefs;

uint32_t ultimaTentativaWiFi = 0;
uint32_t ultimoFrame         = 0;
bool     ntpConfigurado      = false;
bool     ntpOk               = false;
uint16_t bootAtual           = 0;
uint32_t proximoSeq          = 1;

// Envio
uint32_t ultimoEnvio    = 0;
uint32_t intervaloEnvio = ENVIO_INTERVALO_MS;
int      ultimoHttp     = 0;
bool     tokenRecusado  = false;
uint32_t enviados       = 0;

// Feedback visual/sonoro
enum class Tela : uint8_t { Ocioso, Liberado, Negado };
Tela     tela       = Tela::Ocioso;
uint32_t telaDesde  = 0;

struct Nota { uint16_t freq; uint16_t ms; };
const Nota SOM_TECLA[]    = {{2400, 40}};
const Nota SOM_LIBERADO[] = {{1800, 90}, {0, 50}, {2600, 140}};
const Nota SOM_NEGADO[]   = {{400, 350}};
const Nota SOM_BLOQUEIO[] = {{300, 250}, {0, 80}, {300, 250}, {0, 80}, {300, 600}};
const Nota SOM_IGNORADO[] = {{250, 60}};
const Nota* somAtual = nullptr;
uint8_t  somTam = 0, somIdx = 0;
uint32_t somInicio = 0;

// ---------------------------------------------------------------- buzzer
void tocar(const Nota* notas, uint8_t n) {
  somAtual = notas; somTam = n; somIdx = 0; somInicio = millis();
  ledcWriteTone(PIN_BUZZER, notas[0].freq);
}
#define TOCAR(s) tocar(s, sizeof(s) / sizeof(s[0]))

void atualizarSom() {
  if (!somAtual) return;
  if (millis() - somInicio < somAtual[somIdx].ms) return;
  somInicio = millis();
  if (++somIdx >= somTam) { ledcWriteTone(PIN_BUZZER, 0); somAtual = nullptr; return; }
  ledcWriteTone(PIN_BUZZER, somAtual[somIdx].freq);
}

// ---------------------------------------------------------------- NVS
void salvarFila() {
  static uint8_t blob[FilaLog::BYTES_MAX];
  size_t n = fila.serializar(blob, sizeof(blob));
  if (n) prefs.putBytes("fila", blob, n);
}

void carregarFila() {
  static uint8_t blob[FilaLog::BYTES_MAX];
  size_t n = prefs.getBytesLength("fila");
  if (n == 0 || n > sizeof(blob)) return;
  prefs.getBytes("fila", blob, n);
  if (!fila.desserializar(blob, n)) Serial.println(F("Fila na NVS invalida: descartada."));
}

void salvarEstadoSenha() {
  prefs.putUChar("erros", controle.errosSeguidos());
  prefs.putUChar("nivel", controle.nivelBloqueio());
  prefs.putBool("bloq", controle.bloqueado());
}

// ---------------------------------------------------------------- eventos
uint32_t epochAgora() {
  time_t t = time(nullptr);
  return epochValido((uint32_t)t) ? (uint32_t)t : 0;
}

void registrar(TipoEvento tipo) {
  Evento e;
  e.seq       = proximoSeq++;
  e.epoch     = epochAgora();
  e.ms        = millis();
  e.boot      = bootAtual;
  e.tipo      = (uint8_t)tipo;
  e.erros     = controle.errosSeguidos();
  e.digitos   = (tipo == TipoEvento::Boot) ? 0 : controle.ultimaTentativaDigitos();
  e.nivel     = controle.nivelBloqueio();
  e.bloqueioS = (tipo == TipoEvento::Bloqueio) ? controle.duracaoBloqueioMs() / 1000 : 0;
  fila.inserir(e);
  prefs.putULong("seq", proximoSeq);
  salvarFila();
  Serial.printf("Evento %lu: %s (fila %u)\n", (unsigned long)e.seq, nomeEvento(e.tipo), (unsigned)fila.tamanho());
}

void tratar(Resultado r) {
  switch (r) {
    case Resultado::Digitando:
      TOCAR(SOM_TECLA);
      break;
    case Resultado::Liberado:
      tela = Tela::Liberado; telaDesde = millis();
      digitalWrite(PIN_RELE, RELE_ATIVO_ALTO ? HIGH : LOW);
      TOCAR(SOM_LIBERADO);
      registrar(TipoEvento::Liberado);
      salvarEstadoSenha();
      break;
    case Resultado::Negado:
      tela = Tela::Negado; telaDesde = millis();
      TOCAR(SOM_NEGADO);
      registrar(TipoEvento::Negado);
      salvarEstadoSenha();
      break;
    case Resultado::Bloqueou:
      tela = Tela::Ocioso;
      TOCAR(SOM_BLOQUEIO);
      registrar(TipoEvento::Negado);    // a tentativa errada também vai pro log
      registrar(TipoEvento::Bloqueio);
      salvarEstadoSenha();
      break;
    case Resultado::Ignorado:
      TOCAR(SOM_IGNORADO);
      break;
    case Resultado::Desbloqueou:
      salvarEstadoSenha();
      break;
    default:
      break;
  }
}

// ---------------------------------------------------------------- rede
// Wi-Fi não bloqueante: tenta de novo a cada WIFI_RETRY_MS, nunca trava o loop.
void garantirWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpConfigurado) {
      configTzTime(FUSO_POSIX, "pool.ntp.org", "time.google.com");  // sincroniza em segundo plano
      ntpConfigurado = true;
    }
    return;
  }
  if (ultimaTentativaWiFi != 0 && millis() - ultimaTentativaWiFi < WIFI_RETRY_MS) return;
  ultimaTentativaWiFi = millis();
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

void verificarNtp() {
  if (ntpOk) return;
  uint32_t ep = epochAgora();
  if (!ep) return;
  ntpOk = true;
  size_t n = fila.resolverHorario(bootAtual, ep, millis());
  if (n) salvarFila();
  Serial.printf("NTP ok, %u evento(s) receberam horario.\n", (unsigned)n);
}

// POST do evento mais antigo. O Apps Script responde 302 apontando para
// script.googleusercontent.com; com HTTPC_STRICT_FOLLOW_REDIRECTS o HTTPClient
// segue o 302 trocando para GET (sem corpo), que é exatamente o que o Google espera.
bool enviarEvento(const Evento& e) {
  char json[384];
  size_t n = eventoParaJson(e, DISPOSITIVO, LOG_TOKEN, FUSO_MINUTOS, json, sizeof(json));
  if (!n) return false;

  WiFiClientSecure cliente;
#ifdef LOG_TLS_INSEGURO
  cliente.setInsecure();  // modo de teste: cifra, mas não confere o servidor
#else
  cliente.setCACert(GOOGLE_ROOT_CA);  // valida a cadeia até as raízes GTS R1/R4
#endif
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(cliente, LOG_URL)) return false;
  http.addHeader("Content-Type", "application/json");
  ultimoHttp = http.POST((uint8_t*)json, n);
  String corpo = ultimoHttp > 0 ? http.getString() : String();
  http.end();

  tokenRecusado = corpo.indexOf("\"erro\":\"token\"") >= 0;
  bool ok = ultimoHttp == 200 && corpo.indexOf("\"ok\":true") >= 0;
  Serial.printf("POST seq %lu -> HTTP %d %s\n", (unsigned long)e.seq, ultimoHttp, ok ? "ok" : corpo.c_str());
  return ok;
}

void processarEnvio() {
  if (fila.vazia() || WiFi.status() != WL_CONNECTED) return;
  // Não envia com alguém digitando ou com feedback na tela: o POST bloqueia ~1–3 s.
  if (controle.digitados() > 0 || tela != Tela::Ocioso || somAtual) return;
#ifdef LOG_TLS_INSEGURO
  if (!ntpOk && millis() < 30000UL) return;  // dá ~30 s pro NTP antes do primeiro log
#else
  if (!ntpOk) return;  // validar certificado exige relógio certo (validade do cert)
#endif
  if (millis() - ultimoEnvio < intervaloEnvio) return;
  ultimoEnvio = millis();

  Evento e;
  fila.frente(e);
  if (enviarEvento(e)) {
    fila.remover();  // só remove depois da confirmação do servidor
    salvarFila();
    enviados++;
    intervaloEnvio = ENVIO_INTERVALO_MS;
  } else {
    intervaloEnvio = (intervaloEnvio * 2 > ENVIO_BACKOFF_MAX_MS) ? ENVIO_BACKOFF_MAX_MS : intervaloEnvio * 2;
  }
}

// ---------------------------------------------------------------- OLED
void desenharRodape() {
  display.drawFastHLine(0, 53, 128, WHITE);
  display.setCursor(0, 56);
  char hora[12] = "--/-- --:--";
  uint32_t ep = epochAgora();
  if (ep) formatarCurto(ep, FUSO_MINUTOS, hora, sizeof(hora));
  display.printf("%s %s F%u", hora, WiFi.status() == WL_CONNECTED ? "W" : "w", (unsigned)fila.tamanho());
}

void desenhar() {
  uint32_t agora = millis();
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);

  if (controle.bloqueado()) {
    display.println(F("BLOQUEADO"));
    char dur[8];
    formatarDuracao((controle.bloqueioRestanteMs(agora) + 999) / 1000, dur, sizeof(dur));
    display.setTextSize(2);
    display.setCursor(0, 18);
    display.print(dur);
    display.setTextSize(1);
    display.setCursor(0, 40);
    display.printf("nivel %u", controle.nivelBloqueio());
  } else if (tela == Tela::Liberado) {
    display.println(F("ACESSO"));
    display.setTextSize(2);
    display.setCursor(0, 18);
    display.print(F("LIBERADO"));
  } else if (tela == Tela::Negado) {
    display.println(F("ACESSO"));
    display.setTextSize(2);
    display.setCursor(0, 18);
    display.print(F("NEGADO"));
    display.setTextSize(1);
    display.setCursor(0, 40);
    display.printf("erros: %u/3", controle.errosSeguidos());
  } else {
    display.println(F("DIGITE A SENHA"));
    display.setTextSize(2);
    display.setCursor(16, 20);
    for (uint8_t i = 0; i < 4; i++) display.print(i < controle.digitados() ? "* " : "_ ");
    display.setTextSize(1);
    display.setCursor(0, 42);
    if (tokenRecusado) display.print(F("log: token recusado"));
    else if (!ntpOk && WiFi.status() == WL_CONNECTED) display.print(F("sincronizando hora"));
    else if (ultimoHttp < 0 || (ultimoHttp > 0 && ultimoHttp != 200)) display.printf("log: HTTP %d", ultimoHttp);
  }
  desenharRodape();
  display.display();
}

void atualizarSaidas() {
  uint32_t agora = millis();
  if (tela == Tela::Liberado && agora - telaDesde >= LIBERADO_MS) {
    tela = Tela::Ocioso;
    digitalWrite(PIN_RELE, RELE_ATIVO_ALTO ? LOW : HIGH);
  }
  if (tela == Tela::Negado && agora - telaDesde >= NEGADO_MS) tela = Tela::Ocioso;

  digitalWrite(PIN_LED_VERDE, tela == Tela::Liberado);
  bool vermelho = tela == Tela::Negado || (controle.bloqueado() && (agora / 500) % 2 == 0);
  digitalWrite(PIN_LED_VERM, vermelho);
}

// ---------------------------------------------------------------- setup/loop
void setup() {
  Serial.begin(115200);
  for (uint8_t p : PIN_BOTOES) pinMode(p, INPUT_PULLUP);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_VERM, OUTPUT);
  pinMode(PIN_RELE, OUTPUT);
  digitalWrite(PIN_RELE, RELE_ATIVO_ALTO ? LOW : HIGH);
  ledcAttach(PIN_BUZZER, 2000, 10);
  ledcWriteTone(PIN_BUZZER, 0);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ENDERECO)) {
    Serial.println(F("OLED nao encontrada (confira fios e endereco)."));
  }
  display.clearDisplay();
  display.display();

  prefs.begin("acesso", false);
  bootAtual  = prefs.getUShort("boot", 0) + 1;
  prefs.putUShort("boot", bootAtual);
  proximoSeq = prefs.getULong("seq", 1);
  carregarFila();
  // Restaura erros/bloqueio: desligar a placa não zera o bloqueio.
  controle.restaurar(prefs.getUChar("erros", 0), prefs.getUChar("nivel", 0), prefs.getBool("bloq", false), millis());
  registrar(TipoEvento::Boot);

  WiFi.mode(WIFI_STA);
}

void loop() {
  uint32_t agora = millis();
  garantirWiFi();
  verificarNtp();

  tratar(controle.atualiza(agora));
  for (uint8_t i = 0; i < 4; i++) {
    botoes[i].atualiza(digitalRead(PIN_BOTOES[i]), agora);
    if (botoes[i].pressionou()) tratar(controle.tecla(i + 1, agora));
  }

  atualizarSom();
  atualizarSaidas();
  processarEnvio();

  if (millis() - ultimoFrame >= FRAME_MS) {
    ultimoFrame = millis();
    desenhar();
  }
}
