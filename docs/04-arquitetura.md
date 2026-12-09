# 04 — Arquitetura do firmware

## Módulos

Toda a lógica de decisão fica em `.h/.cpp` de C++ puro, **sem `Arduino.h`**, com o tempo entrando como parâmetro (`millis()` no firmware, valor fixo nos testes). O `.ino` só cuida de pinos, rede e desenho.

| Arquivo | Papel |
| --- | --- |
| `senha.h/.cpp` | `ControleSenha`: entrada dos dígitos, verificação por hash, erros seguidos, bloqueio com backoff, `restaurar()` após reboot |
| `sha256.h/.cpp` | SHA-256 (FIPS 180-4) para o hash da senha |
| `fila_log.h/.cpp` | `FilaLog`: fila circular de 32 `Evento`, serialização para o blob da NVS, `resolverHorario()` |
| `evento_json.h/.cpp` | `eventoParaJson()`: JSON do POST, com escape de strings |
| `timestamp.h/.cpp` | Epoch → ISO 8601 com fuso, formato curto da OLED e durações |
| `debounce.h/.cpp` | Debounce dos botões |
| `google_ca.h` | Raízes GTS R1/R4 (PEM) para validar o HTTPS do Google |
| `sketch_cloud_access_control.ino` | Botões, LEDs, buzzer, relé, OLED, Wi-Fi, NTP, HTTPS e NVS |

## Senha e bloqueio

```
toque ─► ControleSenha::tecla()  ── 4º dígito ──► verifica na hora
                 │
        pausa de 2,5 s com 3 dígitos ──► verifica      (1–2 dígitos: descarta, não conta erro)
                 │
     SHA-256("sal:1324") == SENHA_HASH ?  ── sim ─► Liberado (zera erros e nível)
                 │ não
           erros++ ── 3º erro ─► Bloqueou: nível++, bloqueio = 30 s × 2^(nível-1), teto 15 min
```

- `tecla()` e `atualiza()` devolvem um `Resultado` (`Digitando`, `Cancelado`, `Liberado`, `Negado`, `Bloqueou`, `Ignorado`, `Desbloqueou`); o `.ino` traduz em feedback e eventos.
- A comparação do hash é em tempo constante (`hashIgual`), e o buffer com a sequência é apagado logo após a verificação.
- A aritmética de tempo é sem sinal: continua certa quando o `millis()` dá a volta (49 dias).
- Erros, nível e "estava bloqueado" vão para a NVS a cada mudança. No boot, `restaurar()` recomeça o bloqueio do nível salvo: desligar a placa não burla o bloqueio.
- Parâmetros em `ConfigSenha`: `minDigitos`, `maxDigitos`, `tempoOciosoMs`, `maxErros`, `bloqueioBaseMs`, `bloqueioMaxMs`.

## Fila e persistência

- `Evento` tem `seq` (persistido, nunca repete), `epoch` (0 = sem horário), `ms`, `boot`, tipo, erros, dígitos, nível e duração do bloqueio. Nunca a sequência digitada.
- Cheia (32), a fila descarta o mais antigo e conta em `descartados()`.
- `serializar()` grava um blob little-endian com cabeçalho (`'L','Q'`, versão) e checksum; `desserializar()` rejeita blob corrompido ou truncado. O `.ino` grava com `prefs.putBytes("fila", …)` a cada mudança.
- Eventos criados antes do NTP ganham horário depois (`epoch = agora − tempo decorrido`), mas só se forem do boot atual; os de boots anteriores vão com `"horario": null`.

## Rede

```
evento ─► FilaLog ─► eventoParaJson() ─► HTTPS POST ─► Apps Script ─► planilha
                                              │
                       302 → script.googleusercontent.com (GET) → {"ok":true}
```

```json
{"token":"…","dispositivo":"porta-01","seq":7,"evento":"negado",
 "horario":"2026-12-08T12:05:09-03:00","epoch":1796742309,"erros":2,"digitos":4,
 "nivel":0,"bloqueio_s":0,"boot":3,"uptime_s":125}
```

- **Wi-Fi** não bloqueante, com nova tentativa a cada 10 s.
- **NTP:** `configTzTime(FUSO_POSIX, "pool.ntp.org", "time.google.com")` ao conectar. Com o certificado validado, o envio só começa depois do NTP (a validade do certificado depende do relógio).
- **Redirect 302:** o Apps Script responde ao POST com um redirect. Com `http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS)`, o `HTTPClient` segue o 302 trocando para GET sem corpo, que é o que o Google espera, e lê o JSON da resposta.
- **Entrega:** o evento só sai da fila com `{"ok":true}`. Falhou? O intervalo dobra até 60 s.
- **Sem travar o teclado:** o POST bloqueia 1–3 s, então só acontece com o teclado ocioso (ninguém digitando, sem feedback na tela, sem som).
- **TLS:** `WiFiClientSecure::setCACert(GOOGLE_ROOT_CA)` valida a cadeia `*.google.com ← WE2 ← GTS Root R4` (ECDSA) ou `WR2 ← GTS Root R1` (RSA). As duas raízes valem até 2036. `#define LOG_TLS_INSEGURO` no `secrets.h` volta para `setInsecure()` só para diagnóstico.

## Apps Script (`apps_script/Code.gs`)

- `doPost` confere `token` contra a propriedade `LOG_TOKEN`; sem token certo responde `{"ok":false,"erro":"token"}` (a OLED mostra `log: token recusado`).
- Duplicatas: chave `dispositivo:seq` no `CacheService` por 6 h. Reenvio após timeout não gera linha repetida.
- `LockService` evita duas gravações simultâneas; a aba `Acessos` é criada com cabeçalho na primeira vez.
- `doGet` responde `{"ok":true,"servico":"acesso"}` para testar a URL no navegador.

## Tela (OLED)

| Estado | Conteúdo |
| --- | --- |
| Ocioso | `DIGITE A SENHA`, `* * _ _`, aviso de NTP/HTTP se houver |
| Liberado | `ACESSO` / `LIBERADO` por 3 s |
| Negado | `ACESSO` / `NEGADO` / `erros: n/3` por 1,2 s |
| Bloqueado | `BLOQUEADO`, contagem regressiva e nível |
| Rodapé | `dd/mm hh:mm`, `W`/`w` (Wi-Fi ligado/desligado) e `F<n>` (eventos na fila) |
