# The name in type (lettering.png) and the icon of the program (icon.png, from app/windows/funkflitzer.ico) for the
# launcher's box. title.png is a screenshot of a race. Run after a change, with the folder of the Archivo fonts that
# anvil ships (third_party/archivo there):
#   uv run --no-project --with pillow launcher/art/make_art.py <archivo folder>
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
SCALE = 2  # drawn twice as large and scaled down, for smooth edges
INK, YELLOW = (20, 24, 32), (255, 208, 46)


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


lettering(Path(sys.argv[1]))
icon()
