# 01 — Visão geral

## Objetivo

Controlar uma porta (ou qualquer trava) com uma senha digitada em quatro botões e guardar, fora do dispositivo, o histórico de quem tentou entrar e quando. O log fica numa planilha do Google, sem servidor próprio: um Web App do Google Apps Script recebe o POST e grava a linha.

## Como funciona, em alto nível

1. A pessoa aperta 3 ou 4 botões. A OLED mostra só `* * _ _`.
2. Com 4 dígitos (ou após 2,5 s de pausa com 3), o ESP32 calcula `SHA-256(sal:sequência)` e compara com o hash guardado no `secrets.h`.
3. **Certo:** LED verde, bip duplo e o relé abre a trava por 3 s. **Errado:** LED vermelho e bip grave.
4. No **3º erro seguido** o teclado bloqueia por 30 s. Cada novo bloqueio dura o dobro (60 s, 2 min… até 15 min). Um acerto zera tudo.
5. Cada tentativa vira um evento com número sequencial e horário (NTP), que entra numa fila gravada na flash.
6. Com Wi-Fi e o teclado ocioso, o ESP32 envia o evento mais antigo por HTTPS POST. Só tira da fila quando o script responde `{"ok":true}`.

## Fluxo

```mermaid
flowchart LR
    B[4 botões] -->|debounce| S[ControleSenha<br/>hash + bloqueio]
    S -->|liberado / negado / bloqueio| F[Feedback<br/>LEDs, buzzer, OLED, relé]
    S --> E[Evento<br/>seq + horário NTP]
    E --> Q[(FilaLog<br/>NVS)]
    Q -->|Wi-Fi + ocioso| P[POST JSON HTTPS]
    P -->|302 → GET| G[Apps Script]
    G --> P2[(Planilha<br/>aba Acessos)]
    G -->|ok:true| Q
```

## Eventos registrados

| Evento | Quando |
| --- | --- |
| `boot` | A placa ligou (mostra reinícios) |
| `liberado` | Senha correta |
| `negado` | Senha errada (inclusive a que causou o bloqueio) |
| `bloqueio` | Início de um bloqueio, com nível e duração em segundos |

Cada linha da planilha tem: recebido em, horário do evento, dispositivo, `seq`, evento, dígitos, erros seguidos, nível de bloqueio, duração do bloqueio, boot e uptime.
