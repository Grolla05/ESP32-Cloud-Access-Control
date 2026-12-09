# 03 — Hardware e esquemático

Arquivo: [`Esquemático/cloud_access_control.asc`](../Esquemático/cloud_access_control.asc). Abre no LTspice; mantenha na mesma pasta os símbolos `ESP32_ACCESS.asy`, `OLED_I2C.asy`, `BTN.asy`, `RELE_MOD.asy` e os modelos `modelos_simulacao.lib`.

![Esquemático](prints/esquematico.png)

Rótulos iguais (`B1`…`B4`, `LEDG`, `LEDR`, `BUZ`, `RELE`, `SDA`, `SCL`, `V33`, `+5V`) são o mesmo fio. O triângulo é o GND comum.

## Blocos

### MOD 1 — Fonte
`V1` (5 V) representa o USB e só existe na simulação. Na bancada, o cabo USB alimenta o ESP32, e o regulador da placa gera os 3,3 V.

### MOD 2 — Teclado
Quatro botões normalmente abertos entre o GPIO e o GND. O firmware liga o pull-up interno (`INPUT_PULLUP`, ~45 kΩ): solto = 3,3 V, apertado = 0 V. Debounce de 40 ms em software (`debounce.h`).

### MOD 3 — ESP32
Símbolo compacto só com os pinos usados. Entradas em GPIO32/33/25/26 (sem *strapping*, todos com pull-up interno); saídas em GPIO27/14/13/4; I2C em GPIO21/22.

### MOD 4 — LEDs
Corrente de cada LED: `I = (3,3 V − Vf) / R`. Com Vf ≈ 2,0 V (vermelho/verde) e R = 330 Ω: `I ≈ 1,3 / 330 ≈ 4 mA`. Visível em ambiente interno e bem abaixo do limite de ~12 mA recomendado por GPIO.

### MOD 5 — Buzzer (NPN)
O buzzer passivo puxa ~100 mA no 5 V, muito acima do que um GPIO aguenta, então um 2N2222 faz a chave.
- Corrente de base: `Ib = (3,3 − 0,7) / 1 kΩ ≈ 2,6 mA`. Com β mínimo ~50, o transistor conduz até ~130 mA: satura com folga.
- `R4` (42 Ω) + `L1` (2 mH) modelam a bobina do buzzer.
- `D3` (1N4148) dá caminho para a corrente da bobina quando o transistor corta, evitando o pico de tensão no coletor.
- O tom vem do PWM (`ledcWriteTone`): 2,4 kHz na tecla, 1,8/2,6 kHz no liberado, 400 Hz no negado.

### MOD 6 — Relé
Módulo pronto de 5 V (com transistor e diodo na placa). A entrada consome poucos mA do GPIO4; a bobina (~70 mA) vem do 5 V. Se o seu módulo aciona com LOW, mude `RELE_ATIVO_ALTO` para `false`.

### MOD 7 — OLED
SSD1306 128×64 em I2C (`0x3C`), alimentada pelo 3V3. O módulo já traz pull-up de SDA/SCL.

## Simulação

Diretivas no canto do esquema: `.include modelos_simulacao.lib` e `.op`. O modelo do ESP32 deixa todas as saídas em nível alto (estado "liberado + bip"), então o ponto de operação mostra:

| O que observar | Valor esperado |
| --- | --- |
| `I(D1)`, `I(D2)` | ~4 mA |
| `I(R4)` (buzzer) | ~110 mA |
| `V(B1)`…`V(B4)` | 3,3 V (botões soltos) |
| Corrente do relé | ~70 mA no `+5V` |

Os modelos são simplificados e servem para o esquema "fechar"; não representam o comportamento real do Wi-Fi nem do I2C.
