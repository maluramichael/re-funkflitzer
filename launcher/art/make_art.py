# The pictures of the launcher's box, drawn from shapes so that the repository holds nothing of the game: a radio
# controlled buggy of our own over a dirt track (title.png, shown while there is no game folder), the name in type
# (lettering.png) and the icon of the program (icon.png, from app/windows/funkflitzer.ico). Run after a change, with
# the folder of the Archivo fonts that anvil ships (third_party/archivo there):
#   uv run --no-project --with pillow launcher/art/make_art.py <archivo folder>
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
SCALE = 2  # drawn twice as large and scaled down, for smooth edges
W, H = 900, 1000
SKY_TOP, SKY_LOW = (23, 32, 43), (61, 183, 232)
DIRT, DARK_DIRT = (176, 112, 62), (124, 74, 42)
INK, PAPER = (20, 24, 32), (255, 255, 255)
RED, YELLOW, BLUE = (232, 53, 44), (255, 208, 46), (61, 183, 232)


def pts(points):
    return [(x * SCALE, y * SCALE) for x, y in points]


def poly(d, points, fill, edge=INK, width=6):
    d.polygon(pts(points), fill=fill)
    if edge:
        d.line(pts(points + points[:2]), fill=edge, width=width * SCALE, joint="curve")


def disc(d, x, y, r, fill):
    d.ellipse(pts([(x - r, y - r), (x + r, y + r)]), fill=fill)


def wheel(d, x, y, r):
    for step in range(16):  # knobs
        d.pieslice(pts([(x - r - 12, y - r - 12), (x + r + 12, y + r + 12)]), step * 22.5, step * 22.5 + 13, fill=INK)
    disc(d, x, y, r, INK)
    disc(d, x, y, r * 0.55, YELLOW)
    disc(d, x, y, r * 0.40, INK)
    for step in range(5):
        d.pieslice(pts([(x - r * 0.40, y - r * 0.40), (x + r * 0.40, y + r * 0.40)]), step * 72, step * 72 + 30,
                   fill=YELLOW)
    disc(d, x, y, r * 0.13, PAPER)


def flag(d, x, y, colour):
    d.line(pts([(x, y), (x, y + 240)]), fill=PAPER, width=7 * SCALE)
    for row in range(3):
        for column in range(4):
            fill = PAPER if (row + column) % 2 == 0 else colour
            cell = 30
            lift = [0, 8, 4, -6][column]
            poly(d, [(x + column * cell, y + row * cell + lift), (x + (column + 1) * cell, y + row * cell + lift + 5),
                     (x + (column + 1) * cell, y + (row + 1) * cell + lift + 5),
                     (x + column * cell, y + (row + 1) * cell + lift)], fill, edge=None)


def title():
    rng = random.Random(5905)
    img = Image.new("RGB", (W * SCALE, H * SCALE))
    d = ImageDraw.Draw(img)
    for y in range(H):
        t = min(1.0, y / 700)
        d.rectangle(pts([(0, y), (W, y + 1)]), fill=tuple(round(a + (b - a) * t) for a, b in zip(SKY_TOP, SKY_LOW)))
    flag(d, 70, 300, INK)
    flag(d, 700, 270, RED)
    poly(d, [(-20, 700), (150, 640), (330, 690), (560, 620), (760, 670), (920, 640), (920, 1020), (-20, 1020)],
         DARK_DIRT, edge=None)
    poly(d, [(-20, 830), (260, 800), (620, 690), (920, 760), (920, 1020), (-20, 1020)], DIRT, edge=None)
    for _ in range(260):  # thrown dirt behind the rear wheel
        x, y = rng.gauss(190, 90), rng.gauss(730, 55)
        disc(d, x, y, rng.uniform(2, 9), rng.choice([DIRT, DARK_DIRT, (214, 160, 100)]))

    car = Image.new("RGBA", img.size)
    c = ImageDraw.Draw(car)
    c.line(pts([(330, 440), (268, 250)]), fill=INK, width=7 * SCALE)  # antenna
    disc(c, 268, 250, 14, RED)
    for x in (300, 610):  # arms and springs
        c.line(pts([(x - 40, 610), (x, 500), (x + 50, 610)]), fill=(150, 160, 175), width=16 * SCALE)
        for step in range(6):
            c.line(pts([(x - 18, 522 + step * 13), (x + 22, 530 + step * 13)]), fill=YELLOW, width=7 * SCALE)
    poly(c, [(205, 590), (700, 590), (660, 636), (250, 636)], (70, 80, 96))  # chassis
    poly(c, [(150, 452), (250, 448), (290, 470), (380, 408), (515, 412), (610, 500), (742, 530), (752, 578),
             (640, 596), (250, 596), (190, 540)], RED)  # body
    poly(c, [(392, 428), (500, 431), (566, 498), (372, 498)], (190, 232, 250))  # window
    poly(c, [(250, 530), (640, 545), (700, 566), (260, 562)], YELLOW, edge=None)
    poly(c, [(118, 372), (262, 392), (254, 424), (112, 408)], BLUE)  # wing
    c.line(pts([(170, 412), (205, 470)]), fill=INK, width=12 * SCALE)
    disc(c, 462, 542, 34, PAPER)
    wheel(c, 250, 640, 112)
    wheel(c, 668, 628, 96)
    car = car.rotate(9, resample=Image.BICUBIC, center=(450 * SCALE, 560 * SCALE))  # in mid jump
    img.paste(car, (0, -20 * SCALE), car)
    img.resize((W, H), Image.LANCZOS).save(HERE / "title.png", optimize=True)


def lettering(fonts):
    font = ImageFont.truetype(str(fonts / "archivo-black.ttf"), 132 * SCALE)
    text = "FUNK-FLITZER"
    left, top, right, bottom = font.getbbox(text, stroke_width=9 * SCALE)
    width, height = right - left + 16 * SCALE, bottom - top + 16 * SCALE
    img = Image.new("RGBA", (width, height))
    d = ImageDraw.Draw(img)
    at = (8 * SCALE - left, 8 * SCALE - top)
    d.text((at[0] + 6 * SCALE, at[1] + 6 * SCALE), text, font=font, fill=INK, stroke_width=9 * SCALE, stroke_fill=INK)
    d.text(at, text, font=font, fill=YELLOW, stroke_width=9 * SCALE, stroke_fill=INK)
    img = img.rotate(3, resample=Image.BICUBIC, expand=True)
    img.resize((img.width // SCALE, img.height // SCALE), Image.LANCZOS).save(HERE / "lettering.png", optimize=True)


def icon():
    ico = Image.open(HERE.parent.parent / "app/windows/funkflitzer.ico")
    ico.size = max(ico.info["sizes"])
    ico.convert("RGBA").resize((128, 128), Image.LANCZOS).save(HERE / "icon.png", optimize=True)


title()
lettering(Path(sys.argv[1]))
icon()
