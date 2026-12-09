# 02 — Guia de montagem

## Peças

| Qtd | Componente | Observação |
| :---: | --- | --- |
| 1 | ESP32 DevKit (WROOM-32) | Wi-Fi 2,4 GHz |
| 1 | OLED SSD1306 128×64 I2C | Endereço `0x3C` |
| 4 | Push button | Teclas 1 a 4 |
| 1 | LED verde 5 mm | Acesso liberado |
| 1 | LED vermelho 5 mm | Negado / bloqueado |
| 2 | Resistor 330 Ω | LEDs |
| 1 | Buzzer passivo | Tons por PWM |
| 1 | Transistor NPN 2N2222 (ou BC547) | Driver do buzzer |
| 1 | Resistor 1 kΩ | Base do transistor |
| 1 | Diodo 1N4148 | Roda livre do buzzer |
| 1 | Módulo relé 5 V *(opcional)* | Aciona a trava |
| — | Protoboard, jumpers, cabo USB | — |

## Passo a passo (siga o esquemático)

1. **Alimentação:** encaixe o ESP32 na protoboard e ligue os trilhos: GND do ESP32 no trilho azul, 5V/VIN no trilho vermelho. O 3V3 vai só para a OLED.
2. **OLED:** VCC no 3V3, GND no GND, SDA no GPIO21, SCL no GPIO22.
3. **Botões:** cada botão tem um lado no GPIO e o outro no GND: botão 1 → GPIO32, 2 → GPIO33, 3 → GPIO25, 4 → GPIO26. Não precisa de resistor (pull-up interno).
4. **LEDs:** GPIO27 → 330 Ω → anodo (perna longa) do LED verde; catodo no GND. GPIO14 → 330 Ω → LED vermelho → GND.
5. **Buzzer:** emissor do 2N2222 no GND; GPIO13 → 1 kΩ → base; buzzer (+) no 5V e (−) no coletor.
6. **Diodo:** 1N4148 em paralelo com o buzzer, catodo (faixa) no 5V e anodo no coletor.
7. **Relé (opcional):** IN no GPIO4, VCC no 5V, GND no GND. A fechadura usa fonte própria; só o GND é comum.
8. **Alimente pelo USB.**

## Tabela de ligações

| ESP32 | Componente |
| --- | --- |
| GPIO32 / 33 / 25 / 26 | Botões 1 / 2 / 3 / 4 (outro lado no GND) |
| GPIO27 | 330 Ω → LED verde → GND |
| GPIO14 | 330 Ω → LED vermelho → GND |
| GPIO13 | 1 kΩ → base do 2N2222 |
| GPIO4 | IN do módulo relé |
| GPIO21 / GPIO22 | SDA / SCL da OLED |
| 3V3 | VCC da OLED |
| 5V (VIN) | Buzzer (+) e VCC do relé |
| GND | GND comum |

Nenhum botão ou saída usa pino de *strapping* (0, 2, 12, 15).

## Checklist antes de ligar

- [ ] OLED no **3V3**, não no 5V
- [ ] LEDs com o anodo do lado do resistor
- [ ] Transistor com emissor no GND (confira a pinagem do seu modelo: 2N2222 e BC547 são diferentes)
- [ ] Faixa do 1N4148 no lado do 5V
- [ ] Nenhum curto entre 5V e GND (meça com multímetro)
- [ ] `secrets.h` preenchido (veja [05](05-build-e-ambiente.md))
