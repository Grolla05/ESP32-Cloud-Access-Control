<div align="center">

# 🔐 Cloud Access Control

**Controle de acesso com ESP32: senha por sequência de botões, bloqueio com backoff crescente e cada tentativa registrada numa planilha Google**

[![CI](https://github.com/Grolla05/ESP32-Cloud-Access-Control/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Cloud-Access-Control/actions/workflows/ci.yml)
[![Arduino](https://img.shields.io/badge/Arduino-ESP32-00979D?style=for-the-badge&logo=Arduino&logoColor=white)](https://www.arduino.cc/)
[![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)](https://isocpp.org/)
[![Google Apps Script](https://img.shields.io/badge/Google%20Apps%20Script-4285F4?style=for-the-badge&logo=google&logoColor=white)](https://developers.google.com/apps-script)
[![MIT License](https://img.shields.io/badge/License-MIT-green.svg?style=for-the-badge)](https://choosealicense.com/licenses/mit/)

</div>

---

> **Status:** 🟡 software pronto. Firmware, receptor em Apps Script, esquemático e **56 testes automatizados** da lógica estão prontos, e o CI compila o firmware para ESP32 a cada push. **Falta só** montar o circuito com base no esquemático LTspice e testar na placa. Os pontos a conferir estão em [Segurança e Limitações](#️-segurança-e-limitações).

## 📋 Descrição

O **Cloud Access Control** é um teclado de acesso de quatro botões. A senha é uma **sequência de 3 ou 4 toques**; a OLED mostra só `* * * _` enquanto você digita. Acertou: LED verde, bip duplo e o relé abre a trava por 3 s. Errou: LED vermelho e bip grave. No **terceiro erro seguido** o teclado bloqueia por 30 s, e cada novo bloqueio dura o dobro do anterior (60 s, 2 min, 4 min… até 15 min). O bloqueio fica salvo na memória da placa, então desligar e religar não zera a contagem.

Cada tentativa vira um evento JSON com horário real (NTP) e vai por **HTTP POST** para um **Web App do Google Apps Script**, que grava uma linha na planilha. Não precisa de servidor próprio. Se o Wi-Fi cair, os eventos esperam numa **fila gravada na NVS** (`Preferences`) e são enviados quando a rede voltar, sem perder nada mesmo se a placa reiniciar no meio.

A senha **nunca fica em texto puro**: o firmware guarda só o hash SHA-256 de `sal:sequência`, e o log registra quantos dígitos foram digitados, nunca quais.

---

## ⚙️ Componentes Utilizados

| Quantidade | Componente | Especificação |
|:---:|---|---|
| 1x | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 1x | Display OLED SSD1306 | 128×64, I2C (GPIO21 = SDA, GPIO22 = SCL), endereço `0x3C` |
| 4x | Push button | Teclas 1 a 4 da senha |
| 2x | LED 5 mm | Verde (liberado) e vermelho (negado/bloqueado) |
| 2x | Resistor 330 Ω | Limitação de corrente dos LEDs |
| 1x | Buzzer passivo | Feedback sonoro (tons por PWM/LEDC) |
| 1x | Transistor NPN 2N2222 + resistor 1 kΩ | Driver do buzzer |
| 1x | Diodo 1N4148 | Roda livre do buzzer |
| 1x | Módulo relé 5 V *(opcional)* | Aciona a fechadura/trava |
| — | Protoboard, jumpers, cabo USB, fonte 5 V | — |

---

## 🔌 Pinagem

```
ESP32 DevKit
├── GPIO32 ← botão 1   ┐
├── GPIO33 ← botão 2   │ INPUT_PULLUP, outro terminal no GND
├── GPIO25 ← botão 3   │
├── GPIO26 ← botão 4   ┘
├── GPIO27 → 330 Ω → LED verde → GND
├── GPIO14 → 330 Ω → LED vermelho → GND
├── GPIO13 → 1 kΩ → base do 2N2222 (buzzer entre +5 V e o coletor, 1N4148 em paralelo)
├── GPIO4  → IN do módulo relé (opcional)
├── GPIO21 ↔ SDA da OLED
├── GPIO22 → SCL da OLED
├── 3V3    → VCC da OLED
├── 5V/VIN → buzzer e módulo relé
└── GND    → GND comum
```

Nenhum botão ou saída usa pino de *strapping* (0, 2, 12, 15).

---

## 🖼️ Esquemático

O arquivo `Esquemático/cloud_access_control.asc` abre no **LTspice** e traz o esquema em módulos (alimentação, teclado, ESP32, feedback e OLED) ligados por rótulos de rede (`B1`…`B4`, `LEDG`, `LEDR`, `BUZ`, `RELE`, `SDA`, `SCL`, `V33`: mesmo nome = mesmo fio), com a legenda "COMO MONTAR" na própria folha. ESP32, OLED, botão, buzzer e módulo relé são símbolos próprios (`.asy`) com modelos simplificados em `modelos_simulacao.lib`; **mantenha todos esses arquivos na mesma pasta**. A simulação (`.op`) coloca as saídas em nível alto e serve para conferir as correntes dos LEDs, do buzzer e do relé.

Coloque as fotos e capturas do projeto em `circuit_images/`.

---

## 💻 Como Funciona

### Senha e bloqueio

```
toque ─► ControleSenha::tecla()  ── 4º dígito ──► verifica na hora
                 │
        pausa de 2,5 s com 3 dígitos ──► verifica      (1–2 dígitos: descarta, não conta erro)
                 │
     SHA-256("sal:1324") == SENHA_HASH ?  ── sim ─► Liberado (zera erros e nível)
                 │ não
           erros++ ── 3º erro ─► Bloqueou: nível++, bloqueio = 30 s × 2^(nível-1), teto 15 min
```

A comparação do hash é feita em tempo constante. O tempo entra como parâmetro (`millis()`), com aritmética sem sinal que continua certa quando o `millis()` dá a volta (49 dias). Erros, nível e "estava bloqueado" vão para a NVS a cada mudança; no boot, `restaurar()` recomeça o bloqueio do nível salvo.

### Log na nuvem

```
evento ─► FilaLog (RAM + blob na NVS) ─► eventoParaJson() ─► HTTPS POST ─► Apps Script ─► planilha
                                                                │
                                         302 → script.googleusercontent.com (GET) → {"ok":true}
```

```json
{"token":"…","dispositivo":"porta-01","seq":7,"evento":"negado",
 "horario":"2026-12-08T12:05:09-03:00","epoch":1796742309,"erros":2,"digitos":4,
 "nivel":0,"bloqueio_s":0,"boot":3,"uptime_s":125}
```

* **Redirect 302:** o Apps Script responde ao POST com um redirect. O firmware usa `http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS)`: o `HTTPClient` segue o 302 trocando para GET sem corpo, que é o que o Google espera, e lê a resposta JSON.
* **Entrega garantida:** o evento só sai da fila depois de `{"ok":true}`. Falhou? Tenta de novo com intervalo dobrando até 60 s. A fila guarda 32 eventos; se encher, descarta o mais antigo e conta quantos perdeu.
* **Duplicatas:** cada evento tem um `seq` persistido. Se o POST gravou mas a resposta se perdeu, o reenvio chega com o mesmo `seq` e o script ignora.
* **NTP antes do primeiro log:** o firmware espera até 30 s pelo NTP antes de enviar. Eventos criados antes da sincronização ganham horário depois (`epoch = agora − tempo decorrido`), desde que a placa não tenha reiniciado; senão vão com `"horario": null`.
* **Sem travar o teclado:** o POST bloqueia de 1 a 3 s, então ele só acontece com o teclado ocioso (ninguém digitando e nenhum feedback na tela).

---

## 🧪 Testes e CI

Toda a lógica de decisão está fora do `.ino`, em C++ puro, sem `Arduino.h`, e roda no PC com o framework **Unity** vendorizado em `tests/vendor/`:

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

| Arquivo | Testes | O que cobre |
|---|:---:|---|
| `tests/test_senha.cpp` | 18 | Senha de 4 dígitos (verifica no 4º) e de 3 (verifica na pausa), sequência curta cancelada sem contar erro, prefixo correto não libera, bloqueio no 3º erro, teclas ignoradas durante o bloqueio, backoff 30 s → 60 s → … → teto de 15 min, acerto zera os erros, bloqueio atravessando o overflow do `millis()`, restauração após reboot, hash igual ao do Python |
| `tests/test_fila_log.cpp` | 10 | FIFO, `frente()` sem remover, descarte do mais antigo quando cheia, serialização/restauração do blob da NVS (inclusive com o buffer circular "dando a volta"), blob corrompido ou truncado rejeitado, horário preenchido só para eventos do boot atual |
| `tests/test_evento_json.cpp` | 8 | JSON completo byte a byte, `null` sem NTP, evento de bloqueio, escape de aspas/barra/controle, nunca contém a sequência, buffer pequeno |
| `tests/test_timestamp.cpp` | 10 | ISO 8601 com fuso (Brasília, UTC, +05:30), virada de ano pelo fuso, 29 de fevereiro, limite do `uint32_t`, formato curto da OLED e durações |
| `tests/test_sha256.cpp` | 5 | Vetores oficiais do FIPS 180-4, incluindo 1 milhão de `a` em pedaços |
| `tests/test_debounce.cpp` | 5 | Debounce dos botões, inclusive no overflow do `millis()` |

O **GitHub Actions** (`.github/workflows/ci.yml`) roda a suíte e compila o firmware com `arduino-cli compile --profile ci` (core ESP32 3.1.1 e bibliotecas com versão fixa em `sketch_cloud_access_control/sketch.yaml`) em todo push e pull request.

---

## 🗂️ Estrutura dos Arquivos

```
cloud_access_control/
├── README.md                          # Esta documentação
├── post_linkedin.txt                  # Rascunho de post
├── .gitignore                         # Ignora secrets.h e artefatos de teste
├── .github/
│   ├── workflows/ci.yml               # Testes + compilação do firmware
│   └── PULL_REQUEST_TEMPLATE.md
├── apps_script/
│   └── Code.gs                        # Receptor do log (Google Apps Script → planilha)
├── tools/
│   └── gerar_hash.py                  # Gera SENHA_SAL / SENHA_HASH para o secrets.h
├── Esquemático/
│   ├── cloud_access_control.asc       # Esquema (LTspice)
│   ├── ESP32_ACCESS.asy, OLED_I2C.asy # Símbolos do ESP32 e da OLED
│   ├── BTN.asy, BUZZER.asy, RELE_MOD.asy
│   └── modelos_simulacao.lib          # Modelos simplificados p/ simulação
├── sketch_cloud_access_control/
│   ├── sketch_cloud_access_control.ino  # Firmware (hardware, rede e desenho)
│   ├── senha.h / .cpp                 # Verificador de senha + bloqueio (C++ puro)
│   ├── sha256.h / .cpp                # SHA-256 (C++ puro)
│   ├── fila_log.h / .cpp              # Fila de eventos + blob da NVS (C++ puro)
│   ├── evento_json.h / .cpp           # JSON do POST (C++ puro)
│   ├── timestamp.h / .cpp             # Formatação de horário (C++ puro)
│   ├── debounce.h / .cpp              # Debounce dos botões (C++ puro)
│   ├── sketch.yaml                    # Core e bibliotecas fixados (CI)
│   ├── secrets_example.h              # Modelo das credenciais (versionado)
│   └── secrets.h                      # Suas credenciais (NÃO versionado)
├── tests/                             # Unity + 6 suítes (56 testes)
└── circuit_images/                    # Fotos e capturas da montagem
```

---

## 🚀 Como Usar

1. **Planilha:** crie uma planilha Google → *Extensões → Apps Script*, cole `apps_script/Code.gs`. Em *Configurações do projeto → Propriedades do script*, crie `LOG_TOKEN` com um valor aleatório.
2. **Publique:** *Implantar → Nova implantação → App da Web*, executar como **você**, acesso **qualquer pessoa**. Copie a URL que termina em `/exec`. Abrindo essa URL no navegador deve aparecer `{"ok":true,"servico":"acesso"}`.
3. **Gere o hash da sua senha:** `python tools/gerar_hash.py` (a sequência é pedida sem aparecer na tela; use 3 ou 4 dígitos entre 1 e 4).
4. **Preencha as credenciais:** copie `sketch_cloud_access_control/secrets_example.h` para `secrets.h` e informe Wi-Fi 2,4 GHz, `LOG_URL`, `LOG_TOKEN` (igual ao do script), `DISPOSITIVO`, `SENHA_SAL` e `SENHA_HASH`. Esse arquivo está no `.gitignore`; **nunca** suba-o para o GitHub. O hash de exemplo é público: troque.
5. **Instale o suporte ao ESP32** na Arduino IDE e as bibliotecas `Adafruit GFX Library`, `Adafruit SSD1306` e `Adafruit BusIO` (versões em `sketch.yaml`). `WiFi`, `HTTPClient`, `WiFiClientSecure` e `Preferences` já vêm com o core.
6. **Monte o circuito** conforme a pinagem e o esquemático.
7. **Upload:** abra `sketch_cloud_access_control/sketch_cloud_access_control.ino`, placa `ESP32 Dev Module`, `Ctrl+U`.
8. **Teste:** a OLED mostra `DIGITE A SENHA`. Erre três vezes para ver o bloqueio e confira as linhas `negado`/`bloqueio` aparecendo na aba **Acessos** da planilha. Desligue o Wi-Fi, faça tentativas e religue: o contador `F` no rodapé da OLED volta a zero conforme a fila é enviada.

---

## ⚠️ Segurança e Limitações

* **Credenciais:** senha do Wi-Fi, token do log e hash da senha ficam só em `secrets.h`. O repositório é público.
* **Espaço de senhas pequeno:** com 4 botões há só 320 sequências de 3–4 dígitos (4³ + 4⁴). O hash evita que a senha apareça no código, mas **não** resiste a força bruta de quem tiver o firmware; quem protege de verdade é o bloqueio com backoff. Para algo sério, use mais botões ou o projeto #12 (teclado touch).
* **TLS sem validar certificado:** o POST usa `setInsecure()`. Os dados vão cifrados, mas o ESP32 não confere se fala mesmo com o Google. Para validar, troque por `setCACert()` com a raiz da Google Trust Services.
* **URL do Web App:** qualquer um com a URL pode chamar o script; o `LOG_TOKEN` impede que gravem na planilha. Não publique a URL junto com o token.
* **Token errado:** a OLED mostra `log: token recusado` e o evento fica na fila tentando a cada 60 s até você corrigir.
* **Relé:** o módulo relé é só o acionamento. Fechadura solenoide precisa de fonte própria (geralmente 12 V) e o GND comum com o ESP32.
* **Escrita na NVS:** cada evento grava a fila na flash. Para uso doméstico (dezenas de eventos por dia) isso é irrelevante para a vida útil.
* **Wi-Fi:** o ESP32 só conecta em 2,4 GHz.

---

## 🔧 Personalização

* **Tamanho da senha, pausa, erros e backoff:** campos de `ConfigSenha` (em `senha.h`): `minDigitos`, `maxDigitos`, `tempoOciosoMs`, `maxErros`, `bloqueioBaseMs`, `bloqueioMaxMs`.
* **Tempo com a trava aberta:** `LIBERADO_MS`. **Relé ativo em LOW:** `RELE_ATIVO_ALTO = false`.
* **Sons:** vetores `SOM_*` (frequência em Hz e duração em ms).
* **Fila:** `FilaLog::CAPACIDADE` (32 eventos).
* **Fuso:** `FUSO_POSIX` e `FUSO_MINUTOS` em `secrets.h`.
* **Pinos:** `PIN_BOTOES`, `PIN_LED_VERDE`, `PIN_LED_VERM`, `PIN_BUZZER`, `PIN_RELE`, `PIN_SDA`, `PIN_SCL`.
* Depois de mexer na lógica, rode `make -C tests`.
* **Próximos passos:** a mesma lógica de senha e log vai para o projeto #12 (teclado touch capacitivo).

*Desenvolvido por Felipe Grolla*
