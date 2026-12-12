"""Find static-library code in the original EXE.

Every code section of every COFF member in the given .lib files is searched in
.text of the EXE, with relocated bytes masked. Prints one CSV row per symbol:
address,size,symbol,member,lib,hits  (hits > 1 = ambiguous).
"""

import os
import re
import struct
import sys

MIN_FIXED = 12  # fewer unmasked bytes than this match by accident


def members(data):
    assert data[:8] == b"!<arch>\n"
    pos, longnames = 8, b""
    while pos + 60 <= len(data):
        name = data[pos : pos + 16].decode("latin1").rstrip()
        size = int(data[pos + 48 : pos + 58])
        body = data[pos + 60 : pos + 60 + size]
        pos += 60 + size + (size & 1)
        if name == "//":
            longnames = body
        elif name != "/":
            if name.startswith("/") and name[1:].isdigit():
                name = longnames[int(name[1:]) :].split(b"\0")[0].decode("latin1")
            yield name.rstrip("/").replace("\\", "/").split("/")[-1], body


def code_sections(obj):
    """Yield (bytes, masked offsets, [(offset, symbol)]) per code section."""
    machine, nsect, _, symptr, nsyms, optsz, _ = struct.unpack_from("<HHIIIHH", obj)
    if machine != 0x14C:  # import stubs and foreign machines
        return
    strtab = symptr + 18 * nsyms
    symbols = {}
    i = 0
    while i < nsyms:
        raw, value, sect, typ, cls, naux = struct.unpack_from("<8sIhHBB", obj, symptr + 18 * i)
        if raw[:4] == b"\0\0\0\0":
            start = strtab + struct.unpack_from("<I", raw, 4)[0]
            name = obj[start : obj.index(b"\0", start)].decode("latin1")
        else:
            name = raw.rstrip(b"\0").decode("latin1")
        # external symbols and static functions, not section names or labels
        if sect > 0 and (cls == 2 or (cls == 3 and typ == 0x20)):
            symbols.setdefault(sect, []).append((value, name))
        i += 1 + naux
    for n in range(nsect):
        _, _, _, size, ptr, relptr, _, nrel, _, flags = struct.unpack_from(
            "<8sIIIIIIHHI", obj, 20 + optsz + 40 * n
        )
        if not flags & 0x20 or not ptr or not size:
            continue
        masked = set()
        for r in range(nrel):
            off = struct.unpack_from("<I", obj, relptr + 10 * r)[0]
            masked.update(range(off, off + 4))
        yield obj[ptr : ptr + size], masked, sorted(symbols.get(n + 1, []))


def pe_text(path):
    b = open(path, "rb").read()
    pe = struct.unpack_from("<I", b, 0x3C)[0]
    nsect = struct.unpack_from("<H", b, pe + 6)[0]
    optsz = struct.unpack_from("<H", b, pe + 20)[0]
    base = struct.unpack_from("<I", b, pe + 24 + 28)[0]
    for n in range(nsect):
        name, vsize, va, _, ptr = struct.unpack_from("<8sIIII", b, pe + 24 + optsz + 40 * n)
        if name.startswith(b".text"):
            return base + va, b[ptr : ptr + vsize]
    raise SystemExit("no .text")


def match(exe, libs):
    base, text = pe_text(exe)
    seen = set()
    for lib in libs:
        data = open(lib, "rb").read()
        for member, obj in members(data):
            for code, masked, symbols in code_sections(obj):
                # trailing padding is not part of the function
                end = len(code)
                while end and code[end - 1] in (0x90, 0xCC) and end - 1 not in masked:
                    end -= 1
                if end - len([m for m in masked if m < end]) < MIN_FIXED or not symbols:
                    continue
                pattern = b"".join(
                    b"." if i in masked else re.escape(code[i : i + 1]) for i in range(end)
                )
                hits = [m.start() for m in re.finditer(pattern, text, re.DOTALL)]
                if not hits:
                    continue
                for off, symbol in symbols:
                    if off >= end:
                        continue
                    nxt = min([o for o, _ in symbols if o > off] + [end])
                    for hit in hits:
                        row = (base + hit + off, nxt - off, symbol, member, os.path.basename(lib), len(hits))
                        if (row[0], symbol) not in seen:
                            seen.add((row[0], symbol))
                            yield row


if __name__ == "__main__":
    print("address,size,symbol,member,lib,hits")
    for row in sorted(match(sys.argv[1], sys.argv[2:])):
        print("0x%08x,%d,%s,%s,%s,%d" % row)
