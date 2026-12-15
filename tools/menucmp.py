"""Compares a menu screen of the engine with the original's 8-bit menu buffer, pixel by pixel.

uv run --no-project python tools/menucmp.py compare <engine.bmp> <oracle.bin> [--mask x,y,w,h]... [--shots <dir> --name <name>]
uv run --no-project python tools/menucmp.py convert <in.bmp> <out.png>

engine.bmp comes from `funkflitzer -menushot <page> -out engine.bmp`; next to it lies engine.bmp.idx, the 8-bit indices.
oracle.bin is the original's 8-bit buffer of that page (rows padded to the pitch), dumped from the running game.
Screenshots of the original's window are no oracle: the display emulation of the OS dithers the palette.
--mask leaves a rectangle out (animated controls). --shots writes engine, oracle and difference pictures as PNG.
Prints equal and different pixels and the bounding box of the differences. Exit code 0 when identical.
"""
import struct
import sys
import zlib
from pathlib import Path


def read_bmp(path):
    d = Path(path).read_bytes()
    off = struct.unpack_from("<I", d, 10)[0]
    w, h = struct.unpack_from("<ii", d, 18)
    assert struct.unpack_from("<H", d, 28)[0] == 24, "24-bit BMP only"
    top_down, h = h < 0, abs(h)
    pitch = (w * 3 + 3) & ~3
    rows = []
    for y in range(h):
        src = y if top_down else h - 1 - y
        row = bytearray(d[off + src * pitch: off + src * pitch + w * 3])
        row[0::3], row[2::3] = row[2::3], row[0::3]
        rows.append(bytes(row))
    return w, h, rows


def write_png(path, w, h, rows):
    raw = b"".join(b"\0" + r for r in rows)
    chunk = lambda t, b: struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def compare(args):
    bmp_path, oracle_path = args[0], args[1]
    masks = [tuple(int(v) for v in args[i + 1].split(",")) for i, a in enumerate(args) if a == "--mask"]
    shots = Path(args[args.index("--shots") + 1]) if "--shots" in args else None
    name = args[args.index("--name") + 1] if "--name" in args else "compare"
    w, h, colors = read_bmp(bmp_path)
    mine = Path(bmp_path + ".idx").read_bytes()
    theirs = Path(oracle_path).read_bytes()
    if h and len(theirs) % h == 0 and len(theirs) != w * h:
        stride = len(theirs) // h  # the buffer rows are padded to a multiple of four bytes
        theirs = b"".join(theirs[y * stride:y * stride + w] for y in range(h))
    if len(mine) != w * h or len(theirs) != w * h:
        print(f"size mismatch: engine {len(mine)}, oracle {len(theirs)}, expected {w * h}")
        return 2
    masked = bytearray(w * h)
    for mx, my, mw, mh in masks:
        for y in range(max(my, 0), min(my + mh, h)):
            for x in range(max(mx, 0), min(mx + mw, w)):
                masked[y * w + x] = 1
    differ = skipped = 0
    box = [w, h, -1, -1]
    diff_rows, oracle_rows = [], []
    for y in range(h):
        d, o = bytearray(colors[y]), bytearray(colors[y])
        for x in range(w):
            i = y * w + x
            if masked[i]:
                skipped += 1
                d[x * 3:x * 3 + 3] = bytes((0, 0, 160))
            elif mine[i] != theirs[i]:
                differ += 1
                d[x * 3:x * 3 + 3] = bytes((255, 0, 0))
                box = [min(box[0], x), min(box[1], y), max(box[2], x), max(box[3], y)]
        diff_rows.append(bytes(d))
    total = w * h - skipped
    print(f"{w}x{h}: equal {total - differ} of {total} ({100.0 * (total - differ) / total:.4f} %), different {differ}, "
          f"masked {skipped}" + (f", differences within x {box[0]}-{box[2]}, y {box[1]}-{box[3]}" if differ else ""))
    if shots:
        # the oracle is shown with the engine's colours for the same index: the colour of an index comes from the engine pixel
        # where both agree, elsewhere from a lookup built from the engine picture
        lut = {}
        for i in range(w * h):
            lut.setdefault(mine[i], colors[i // w][(i % w) * 3:(i % w) * 3 + 3])
        for y in range(h):
            oracle_rows.append(b"".join(lut.get(theirs[y * w + x], b"\xff\x00\xff") for x in range(w)))
        write_png(shots / f"{name}_engine.png", w, h, colors)
        write_png(shots / f"{name}_oracle.png", w, h, oracle_rows)
        write_png(shots / f"{name}_diff.png", w, h, diff_rows)
    return 0 if differ == 0 else 1


def main():
    a = sys.argv[1:]
    if len(a) >= 3 and a[0] == "convert":
        w, h, rows = read_bmp(a[1])
        write_png(a[2], w, h, rows)
        return 0
    if len(a) >= 3 and a[0] == "compare":
        return compare(a[1:])
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main())
