"""Makes app/windows/funkflitzer.ico from app/macos/funkflitzer.icns (same picture, own drawing, no game assets).

The .ico is committed, so the Windows build does not need this tool.
All sizes are 32 bit BMP with an AND mask (functions as in re-gruntz): Windows XP cannot read PNG entries and shows a white icon.
    uv run --no-project --with pillow tools/make-icon-win.py
"""
import io
import struct
from pathlib import Path

from PIL import Image


def bmp_entry(image: Image.Image) -> bytes:
    """BITMAPINFOHEADER with double height, BGRA from the bottom up, then the AND mask with one bit per pixel."""
    s = image.width
    row = (s + 31) // 32 * 4
    clear = image.getchannel("A").point(lambda a: 255 if a < 128 else 0).convert("1", dither=Image.Dither.NONE)
    pixels = image.tobytes("raw", "BGRA", 0, -1)
    return struct.pack("<IiiHHIIiiII", 40, s, 2 * s, 1, 32, 0, len(pixels) + row * s, 0, 0, 0, 0) + pixels + clear.tobytes(
        "raw", "1", row, -1)


def ico(frames: list[Image.Image]) -> bytes:
    entries = [bmp_entry(image) for image in frames]
    head, offset = struct.pack("<HHH", 0, 1, len(entries)), 6 + 16 * len(entries)
    for image, entry in zip(frames, entries):
        side = image.width % 256  # 0 means 256
        head += struct.pack("<BBBBHHII", side, side, 0, 0, 1, 32, len(entry), offset)
        offset += len(entry)
    return head + b"".join(entries)


root = Path(__file__).resolve().parent.parent
icns = (root / "app/macos/funkflitzer.icns").read_bytes()
out = root / "app/windows/funkflitzer.ico"

# icns: "icns" + total length, then chunks of type(4) + length(4, with header) + data; the big ones are PNG.
best, pos = None, 8
while pos < len(icns):
    kind, length = icns[pos : pos + 4], struct.unpack(">I", icns[pos + 4 : pos + 8])[0]
    data = icns[pos + 8 : pos + length]
    if data[:4] == b"\x89PNG":
        img = Image.open(io.BytesIO(data))
        if best is None or img.width > best.width:
            best = img.convert("RGBA")
    pos += length
assert best is not None and best.width >= 256, "no PNG of 256 px or more in the icns"

sizes = [16, 24, 32, 48, 256]
out.write_bytes(ico([best.resize((s, s), Image.Resampling.LANCZOS) for s in sizes]))
print(f"wrote {out} from a {best.width} px picture, sizes {sizes}")
