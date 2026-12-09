# 06 — Testes

A lógica roda no PC, sem placa, com o framework **Unity** vendorizado em `tests/vendor/unity/`. O `Makefile` compila cada `tests/test_*.cpp` junto com todos os `.cpp` do sketch (`-Wall -Wextra -Werror`) e roda um por um.

## Como rodar

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

## O que é testado (60 testes)

| Arquivo | Testes | O que cobre |
| --- | :---: | --- |
| `test_senha.cpp` | 18 | Senha de 4 dígitos (verifica no 4º) e de 3 (verifica na pausa), sequência curta cancelada sem contar erro, prefixo correto não libera, bloqueio no 3º erro, teclas ignoradas durante o bloqueio, backoff 30 s → 60 s → … → teto de 15 min, acerto zera os erros, bloqueio atravessando o overflow do `millis()`, restauração após reboot, configuração personalizada, hash igual ao do Python |
| `test_fila_log.cpp` | 10 | FIFO, `frente()` sem remover, descarte do mais antigo quando cheia, serialização/restauração do blob da NVS (inclusive com o buffer circular "dando a volta"), blob corrompido ou truncado rejeitado, horário preenchido só para eventos do boot atual |
| `test_evento_json.cpp` | 8 | JSON completo byte a byte, `null` sem NTP, evento de bloqueio, nomes dos eventos, escape de aspas/barra/controle, nunca contém a sequência, buffer pequeno |
| `test_timestamp.cpp` | 10 | ISO 8601 com fuso (Brasília, UTC, +05:30), virada de ano pelo fuso, 29 de fevereiro, limite do `uint32_t`, formato curto da OLED, durações, epoch válido |
| `test_sha256.cpp` | 5 | Vetores oficiais do FIPS 180-4, incluindo 1 milhão de `a` em pedaços |
| `test_google_ca.cpp` | 4 | Bundle de raízes do `setCACert`: duas raízes, base64 válido, DER completo, nomes GTS R1/R4, linhas PEM ≤ 64 colunas |
| `test_debounce.cpp` | 5 | Ruído ignorado, borda única, soltar não conta, overflow do `millis()` |

Fica de fora (teste manual na placa): Wi-Fi, NTP, HTTPS, Apps Script, NVS real, OLED, buzzer e relé.

## CI

O GitHub Actions (`.github/workflows/ci.yml`) roda em todo push e pull request:

1. **Testes unitários (host):** `make -C tests`.
2. **Compilar firmware (ESP32):** copia `secrets_example.h` para `secrets.h` e roda `arduino-cli compile --profile ci`.

## Como adicionar um teste

1. Coloque a lógica nova num `.h/.cpp` do sketch, sem `Arduino.h`, com o tempo como parâmetro.
2. Crie `tests/test_<modulo>.cpp` com `setUp()`, `tearDown()`, funções `static void test_...()` e um `main()` com `UNITY_BEGIN()`/`RUN_TEST()`/`UNITY_END()`.
3. Rode `mingw32-make -C tests`. O `Makefile` encontra o arquivo novo sozinho.
