<div align="center">

<img src="docs/prints/esquematico.png" alt="Esquemático do Cloud Access Control" width="720">

# Cloud Access Control

**Controle de acesso com ESP32: senha por sequência de botões, bloqueio com backoff crescente e cada tentativa registrada numa planilha Google via HTTPS.**

[![CI](https://github.com/Grolla05/ESP32-Cloud-Access-Control/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Cloud-Access-Control/actions/workflows/ci.yml)
![ESP32](https://img.shields.io/badge/placa-ESP32-red)
![Arduino](https://img.shields.io/badge/framework-Arduino%20(C%2B%2B)-teal)
![LTspice](https://img.shields.io/badge/esquem%C3%A1tico-LTspice-blue)
[![Licença MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-green)](LICENSE)

[**🔌 Esquemático**](Esquemático/cloud_access_control.asc) · [**📖 Documentação**](docs/README.md) · [**🛠️ Guia de montagem**](docs/02-guia-de-montagem.md)

</div>

---

## 👋 Bem-vindo

O **Cloud Access Control** é um teclado de acesso com quatro botões: a senha é uma sequência de 3 ou 4 toques, e cada tentativa (liberado, negado ou bloqueio) vira uma linha numa planilha do Google, com horário real. O ESP32 faz tudo sozinho: **NTP** para o horário, **HTTPS POST JSON** para um Web App do Google Apps Script e uma **fila na flash (NVS)** para não perder eventos sem Wi-Fi. É o projeto #7 do portfólio **ESP32 Projects**, e a lógica de senha e log será reaproveitada no teclado touch (#12).

## 📸 Telas

| Esquemático (LTspice) | Tela OLED: digitando |
| :---: | :---: |
| ![Esquemático](docs/prints/esquematico.png) | ![Tela OLED digitando a senha](docs/prints/oled_digitando.png) |
| **Tela OLED: liberado** | **Tela OLED: negado** |
| ![Tela OLED acesso liberado](docs/prints/oled_liberado.png) | ![Tela OLED acesso negado](docs/prints/oled_negado.png) |
| **Tela OLED: bloqueado** | |
| ![Tela OLED bloqueado](docs/prints/oled_bloqueado.png) | |

> Todos os prints estão em [docs/prints/](docs/prints/). As telas da OLED são ilustrativas (geradas por `tools/oled_preview.py` com o mesmo layout do firmware). Fotos da montagem real ficam em [circuit_images/](circuit_images/) (pendente).

## ✨ Destaques

- Senha guardada só como **hash SHA-256** com sal (`secrets.h`), comparado em tempo constante; o log registra quantos dígitos, nunca quais
- **Bloqueio com backoff**: 3 erros seguidos travam por 30 s, depois 60 s, 2 min… até 15 min, e o estado sobrevive a um reboot
- Log por **HTTPS POST JSON** no Google Apps Script, com o certificado validado pelas raízes GTS (`setCACert`) e o redirect 302 seguido com `HTTPC_STRICT_FOLLOW_REDIRECTS`
- **Fila offline na NVS** (`Preferences`): o evento só sai da fila quando a planilha confirma `{"ok":true}`; reenvio sem duplicar (`seq`)
- Feedback com LEDs, buzzer por `ledcWriteTone` e OLED mostrando só `* * _ _`
- Lógica em C++ puro, sem `Arduino.h`, com **60 testes Unity** e CI que compila o firmware

## 🚀 Começar

**Montar:** siga o esquemático em `Esquemático/cloud_access_control.asc` e o passo a passo em [docs/02-guia-de-montagem.md](docs/02-guia-de-montagem.md).

**Gravar:** publique `apps_script/Code.gs` numa planilha, gere o hash da senha com `python tools/gerar_hash.py`, copie `sketch_cloud_access_control/secrets_example.h` para `secrets.h` e preencha. Abra `sketch_cloud_access_control/sketch_cloud_access_control.ino` no Arduino IDE (placa *ESP32 Dev Module*, core 3.x) e envie. Bibliotecas, versões e o passo a passo do Apps Script em [docs/05-build-e-ambiente.md](docs/05-build-e-ambiente.md).

**Testar no PC:** `make -C tests` (Linux/CI) ou `mingw32-make -C tests` (Windows/MSYS2).

## 📚 Documentação

Toda a parte técnica está em [**docs/**](docs/README.md): [visão geral](docs/01-visao-geral.md), [guia de montagem](docs/02-guia-de-montagem.md), [hardware e esquemático](docs/03-hardware-e-esquematico.md), [arquitetura do firmware](docs/04-arquitetura.md), [build e ambiente](docs/05-build-e-ambiente.md), [testes](docs/06-testes.md), [solução de problemas](docs/07-solucao-de-problemas.md) e [como contribuir](docs/09-contribuindo.md).

## 👥 Autor

| [<img src="https://github.com/Grolla05.png" width="80"><br>**Felipe Grolla Freitas**](https://github.com/Grolla05) |
| :---: |

<div align="center">

Parte do portfólio **ESP32 Projects** · [Licença MIT](LICENSE)

</div>
