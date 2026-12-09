# 05 — Build e ambiente

## Arduino IDE

1. *Gerenciador de Placas* → `esp32` da Espressif, **core 3.x** (o CI usa 3.1.1).
2. *Gerenciador de Bibliotecas* (versões testadas em `sketch_cloud_access_control/sketch.yaml`):

| Biblioteca | Versão |
| --- | --- |
| Adafruit GFX Library | 1.11.11 |
| Adafruit SSD1306 | 2.5.13 |
| Adafruit BusIO | 1.16.2 |

`WiFi`, `HTTPClient`, `WiFiClientSecure` e `Preferences` já vêm com o core.

3. Placa *ESP32 Dev Module*, partição padrão, porta COM do seu ESP32. Abra `sketch_cloud_access_control/sketch_cloud_access_control.ino` e envie (`Ctrl+U`).

## Planilha (Google Apps Script)

1. Crie uma planilha Google → *Extensões → Apps Script*, apague o conteúdo e cole `apps_script/Code.gs`.
2. *Configurações do projeto → Propriedades do script*: crie `LOG_TOKEN` com um valor aleatório.
3. *Implantar → Nova implantação → App da Web*, executar como **você**, acesso **qualquer pessoa**. Autorize o acesso à planilha.
4. Copie a URL que termina em `/exec`. Abrindo no navegador deve aparecer `{"ok":true,"servico":"acesso"}`.
5. Mudou o código? *Gerenciar implantações → editar → Nova versão* (a URL continua a mesma).

## Hash da senha

```bash
python tools/gerar_hash.py
```

A sequência (3 ou 4 dígitos entre 1 e 4) é pedida sem aparecer na tela. O script sorteia um sal e imprime as duas linhas para o `secrets.h`. O hash é `SHA-256(sal + ":" + sequência)`.

## `secrets.h`

Copie `secrets_example.h` para `secrets.h` (mesma pasta; está no `.gitignore`, **nunca** suba para o GitHub) e preencha:

| Constante | O que é |
| --- | --- |
| `WIFI_SSID`, `WIFI_SENHA` | Rede 2,4 GHz |
| `LOG_URL` | URL `/exec` do Web App |
| `LOG_TOKEN` | Igual à propriedade `LOG_TOKEN` do script |
| `DISPOSITIVO` | Nome deste teclado na planilha (`porta-01`) |
| `SENHA_SAL`, `SENHA_HASH` | Saída do `gerar_hash.py` (o hash de exemplo é público: troque) |
| `LOG_TLS_INSEGURO` *(opcional)* | Desliga a validação do certificado; só para diagnóstico |
| `FUSO_POSIX`, `FUSO_MINUTOS` | Fuso: `"<-03>3"` e `-180` para Brasília |

## Compilação por linha de comando (igual ao CI)

```bash
cp sketch_cloud_access_control/secrets_example.h sketch_cloud_access_control/secrets.h
arduino-cli compile --profile ci sketch_cloud_access_control
```

O perfil `ci` do `sketch.yaml` instala o core e as bibliotecas nas versões fixas.

## Personalização rápida

- Tamanho da senha, pausa, erros e backoff: `ConfigSenha` em `senha.h`.
- Tempo da trava aberta: `LIBERADO_MS`. Relé ativo em LOW: `RELE_ATIVO_ALTO = false`.
- Sons: vetores `SOM_*` (frequência em Hz, duração em ms).
- Capacidade da fila: `FilaLog::CAPACIDADE`.
- Pinos: `PIN_BOTOES`, `PIN_LED_VERDE`, `PIN_LED_VERM`, `PIN_BUZZER`, `PIN_RELE`, `PIN_SDA`, `PIN_SCL`.
