#pragma once
// Copie para secrets.h (ignorado pelo Git) e preencha. NUNCA versione o secrets.h.

// Wi-Fi 2,4 GHz
#define WIFI_SSID  "sua-rede-2.4GHz"
#define WIFI_SENHA "sua-senha"

// URL do Web App do Google Apps Script (Implantar -> Nova implantação -> App da Web)
#define LOG_URL   "https://script.google.com/macros/s/SEU_ID_DE_IMPLANTACAO/exec"
// Token compartilhado: o mesmo valor vai na propriedade LOG_TOKEN do script.
#define LOG_TOKEN "troque-este-token"
// HTTPS: por padrão o certificado do Google é validado (google_ca.h).
// Descomente só para teste/diagnóstico (cifra, mas não confere o servidor):
// #define LOG_TLS_INSEGURO
// Nome deste leitor na planilha
#define DISPOSITIVO "porta-01"

// Senha: só o HASH fica no firmware, nunca a sequência.
//   hash = SHA-256( SENHA_SAL + ":" + sequência )   (botões 1..4, 3 ou 4 dígitos)
// Gere o seu com:  python tools/gerar_hash.py
// O valor abaixo é apenas um exemplo público: troque o sal e o hash antes de usar.
#define SENHA_SAL  "troque-este-sal"
#define SENHA_HASH "e922d9073d4d67394afdb9a7f534ec4091c159d33a9b635d7fb9e24fd177412a"

// Fuso horário (POSIX TZ) e deslocamento em minutos usado no JSON. Brasília: UTC-3.
#define FUSO_POSIX   "<-03>3"
#define FUSO_MINUTOS (-180)
