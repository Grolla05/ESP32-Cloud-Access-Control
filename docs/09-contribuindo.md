# 09 — Como contribuir

## Fluxo

1. Crie uma branch a partir da `main`: `git checkout -b feat/minha-mudanca` (ou `fix/`, `docs/`, `hardware/`).
2. Faça a mudança. Lógica nova vai em `.h/.cpp` puro com teste em `tests/`; o `.ino` só cuida de hardware, rede e desenho.
3. Rode `make -C tests` (ou `mingw32-make -C tests` no Windows) até ficar verde.
4. Se mexeu no circuito, atualize `Esquemático/cloud_access_control.asc` e rode `python tools/asc_render.py "Esquemático/cloud_access_control.asc" -o docs/prints/esquematico.png` até zero erros e avisos.
5. Se mexeu na tela, atualize `tools/oled_preview.py` e gere as telas de novo.
6. Se mexeu no JSON, atualize `apps_script/Code.gs` junto (as colunas da planilha).
7. Abra um pull request. O template (`.github/PULL_REQUEST_TEMPLATE.md`) pede resumo, tipo, como testar e o checklist.
8. Espere o CI ficar verde (testes + compilação do firmware) antes do merge.

## Checklist do PR

- [ ] `make -C tests` passa
- [ ] O sketch compila (CI verde)
- [ ] Testado na placa real (descreva no PR)
- [ ] Esquemático `.asc` e `docs/prints/esquematico.png` atualizados, se o hardware mudou
- [ ] README e páginas de `docs/` atualizadas
- [ ] Nota do projeto no Obsidian atualizada
- [ ] `secrets.h` **não** versionado, nenhuma senha em texto puro
- [ ] Fotos em `circuit_images/`, se aplicável

## Estilo

- Código e comentários em português, nomes descritivos (`fila`, `controle`, `bloqueio`).
- Sem `delay()` com rede ativa; tempo sempre via `millis()` passado como parâmetro para a lógica.
- Buffers fixos em vez de `String` na lógica pura.
- Textos do `.asc` em ASCII (o LTspice mostra acentos errado).
