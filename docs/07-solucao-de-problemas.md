# 07 — Solução de problemas

| Sintoma | Causa provável | Solução |
| --- | --- | --- |
| OLED apagada | Fios SDA/SCL trocados ou endereço `0x3D` | Confira GPIO21/22 e mude `OLED_ENDERECO` |
| Botão não registra | Botão em diagonal errada na protoboard | Use os terminais opostos do botão; um lado no GPIO, outro no GND |
| Um toque conta dois | Botão com muito ruído | Aumente a janela do `Debounce` (40 ms) |
| Senha certa dá "negado" | `SENHA_HASH` gerado com outro sal ou sequência | Rode `tools/gerar_hash.py` de novo e copie as duas linhas juntas |
| Rodapé com `--/-- --:--` | NTP ainda não sincronizou ou sem internet | Confira o Wi-Fi; o horário aparece em segundos depois de conectar |
| `log: HTTP -1` / `-11` | Sem conexão TLS ou timeout | Confira a internet; o envio tenta de novo sozinho (até a cada 60 s) |
| `log: HTTP 302` | Redirect não seguido | Confira se o código usa `HTTPC_STRICT_FOLLOW_REDIRECTS` e o core 3.x |
| `log: HTTP 401/403` | Implantação não está como "qualquer pessoa" | Reimplante o Web App com acesso "Qualquer pessoa" |
| `log: token recusado` | `LOG_TOKEN` diferente no `secrets.h` e no script | Iguale os dois valores (Propriedades do script) |
| Contador `F` só sobe | Envio falhando | Veja o Serial (115200): cada POST imprime o código HTTP e a resposta |
| Linhas repetidas na planilha | Cache do script expirou (> 6 h) antes do reenvio | Raro; filtre por `dispositivo` + `seq` |
| Buzzer mudo | Transistor invertido ou buzzer ativo | Confira E/B/C; use buzzer **passivo** |
| Relé não aciona | Módulo ativo em LOW | `RELE_ATIVO_ALTO = false` |
| Reiniciou e continua bloqueado | Comportamento esperado | O bloqueio é salvo na NVS; espere ou acerte a senha depois |

## Segurança e limitações

- **Credenciais:** Wi-Fi, token do log e hash da senha ficam só em `secrets.h`. O repositório é público.
- **Espaço de senhas pequeno:** com 4 botões há só 320 sequências de 3–4 dígitos (4³ + 4⁴). O hash tira a senha do código, mas **não** resiste a força bruta de quem tiver o firmware; quem protege de verdade é o bloqueio com backoff.
- **TLS sem validar certificado:** o POST usa `setInsecure()`. Os dados vão cifrados, mas o ESP32 não confere se fala mesmo com o Google. Para validar, troque por `setCACert()` com a raiz da Google Trust Services.
- **URL do Web App:** qualquer um com a URL pode chamar o script; o `LOG_TOKEN` impede gravações. Não publique os dois juntos.
- **Relé:** fechadura solenoide precisa de fonte própria (geralmente 12 V) e GND comum com o ESP32.
- **Escrita na NVS:** cada evento grava a fila na flash; para uso doméstico isso não afeta a vida útil.
- **Wi-Fi:** o ESP32 só conecta em 2,4 GHz.
