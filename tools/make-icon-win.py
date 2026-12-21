"""Makes app/windows/funkflitzer.ico from app/macos/funkflitzer.icns (same picture, own drawing, no game assets).

The .ico is committed, so the Windows build does not need this tool.
    uv run --no-project --with pillow tools/make-icon-win.py
"""
import io
import struct
from pathlib import Path

from PIL import Image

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

sizes = [16, 24, 32, 48, 64, 128, 256]
best.save(out, format="ICO", sizes=[(s, s) for s in sizes])
print(f"wrote {out} from a {best.width} px picture, sizes {sizes}")
