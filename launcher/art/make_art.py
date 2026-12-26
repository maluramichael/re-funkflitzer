# The icon of the program (icon.png, from app/windows/funkflitzer.ico) for the launcher. Run after a change:
#   uv run --no-project --with pillow launcher/art/make_art.py
# title.png, lettering.png and spine.png are composed from the game's own art (frames and name of its intro film);
# the raw frames stay outside the repository.
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent

ico = Image.open(HERE.parent.parent / "app/windows/funkflitzer.ico")
ico.size = max(ico.info["sizes"])
ico.convert("RGBA").resize((128, 128), Image.LANCZOS).save(HERE / "icon.png", optimize=True)
