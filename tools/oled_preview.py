#!/usr/bin/env python3
"""
oled_preview.py — gera PNGs ilustrativos da OLED 128x64 do controle de acesso,
com as mesmas posições em pixels de desenhar()/desenharRodape() no .ino.
Fonte aproximada (Consolas/DejaVu Mono), não a fonte 5x7 da Adafruit GFX.

Uso: python tools/oled_preview.py [pasta_saida]   (padrão: docs/prints)
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont

ESCALA = 4
K = 2  # desenha em 256x128 para os glifos ficarem legíveis
FONTES = ["C:/Windows/Fonts/consolab.ttf", "C:/Windows/Fonts/consola.ttf",
          "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"]


def fonte(px):
    for f in FONTES:
        if os.path.isfile(f):
            return ImageFont.truetype(f, px)
    return ImageFont.load_default()


def tela(titulo, grande, xg, yg, linha, rodape):
    img = Image.new("1", (128 * K, 64 * K), 0)
    d = ImageDraw.Draw(img)
    d.fontmode = "1"
    p, g = fonte(9 * K), fonte(17 * K)
    d.text((0, -1 * K), titulo, font=p, fill=1)               # setCursor(0,0), tamanho 1
    d.text((xg * K, (yg - 2) * K), grande, font=g, fill=1)    # tamanho 2
    if linha:
        d.text((0, 39 * K), linha, font=p, fill=1)            # setCursor(0,40/42)
    d.line((0, 53 * K, 128 * K, 53 * K), fill=1, width=K)    # drawFastHLine(0,53)
    d.text((0, 54 * K), rodape, font=p, fill=1)               # setCursor(0,56)
    grande_img = img.convert("RGB").resize((128 * ESCALA, 64 * ESCALA), Image.NEAREST)
    px = grande_img.load()
    for y in range(grande_img.height):
        for x in range(grande_img.width):
            px[x, y] = (120, 200, 255) if px[x, y][0] else (8, 10, 18)
    moldura = Image.new("RGB", (grande_img.width + 32, grande_img.height + 32), (30, 30, 30))
    moldura.paste(grande_img, (16, 16))
    return moldura


RODAPE = "08/12 12:05 W F0"
TELAS = {
    "oled_digitando.png": ("DIGITE A SENHA", "* * _ _ ", 16, 20, "", RODAPE),
    "oled_liberado.png": ("ACESSO", "LIBERADO", 0, 18, "", "08/12 12:05 W F1"),
    "oled_negado.png": ("ACESSO", "NEGADO", 0, 18, "erros: 2/3", "08/12 12:06 W F1"),
    "oled_bloqueado.png": ("BLOQUEADO", "1m45s", 0, 18, "nivel 2", "08/12 12:07 w F3"),
}

if __name__ == "__main__":
    saida = sys.argv[1] if len(sys.argv) > 1 else "docs/prints"
    os.makedirs(saida, exist_ok=True)
    for nome, args in TELAS.items():
        tela(*args).save(os.path.join(saida, nome))
        print(os.path.join(saida, nome))
