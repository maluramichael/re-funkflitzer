"""Close the holes in docs/funktionen.csv: real sizes including switch tables, and functions Ghidra missed.

uv run tools/gaps.py            report only
uv run tools/gaps.py --write    update docs/funktionen.csv
"""

import csv
import re
import struct
import sys

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

import build_match as build
from libmatch import pe_text

PADDING = (0x90, 0xCC)


def extent(text, base, start, limit):
    """End of the function at start: code up to the last ret or jmp no branch goes beyond, then its tables."""
    furthest, end, tables, index = start, start, [], []
    for ins in Cs(CS_ARCH_X86, CS_MODE_32).disasm(text[start - base : limit - base], start):
        end = ins.address + ins.size
        table = re.search(r"\[\w+\*4 \+ (0x[0-9a-f]+)\]", ins.op_str)
        byte = re.search(r"byte ptr \[\w+ \+ (0x[0-9a-f]+)\]", ins.op_str)
        if ins.mnemonic == "jmp" and table and start < int(table[1], 16) < limit:
            at = int(table[1], 16)
            while at + 4 <= limit and start <= (target := struct.unpack_from("<I", text, at - base)[0]) < limit:
                furthest, at = max(furthest, target), at + 4
            tables.append((int(table[1], 16), at))
        elif byte and start < int(byte[1], 16) < limit:
            index.append(int(byte[1], 16))
        elif ins.mnemonic.startswith("j") and ins.op_str.startswith("0x") and start < int(ins.op_str, 16) < limit:
            furthest = max(furthest, int(ins.op_str, 16))
        if ins.mnemonic in ("ret", "jmp") and end > furthest:
            break
    for first, after in tables:
        end = max(end, after)
    for at in index:  # one byte per case value, each the number of a table entry
        cases = max(((after - first) // 4 for first, after in tables), default=0)
        while at < limit and text[at - base] < cases:
            at += 1
        end = max(end, at)
    return end


def main():
    path = build.ROOT / "docs/funktionen.csv"
    with path.open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f))
    fields = list(rows[0])
    rows.sort(key=lambda r: int(r["address"], 16))
    base, text = pe_text(build.ORIG)
    grown, new, unexplained = [], [], []
    for row, following in zip(rows, rows[1:]):
        if row["origin"] != "spiel" or following["origin"] != "spiel":
            continue
        start, limit = int(row["address"], 16), int(following["address"], 16)
        end = extent(text, base, start, limit)
        if end - start > int(row["size"]):
            grown.append(end - start - int(row["size"]))
            row["size"] = str(end - start)
        at = start + int(row["size"])
        while at < limit:
            while at < limit and text[at - base] in PADDING:
                at += 1
            if at >= limit:
                break
            if at % 16:
                unexplained.append((at, limit - at))
                break
            end = extent(text, base, at, limit)
            new.append(dict.fromkeys(fields, "") | {"address": f"0x{at:08x}", "size": str(end - at), "name": f"FUN_{at:08x}", "origin": "spiel"})
            at = end
    print(f"{len(grown)} sizes grown by {sum(grown)} bytes")
    print(f"{len(new)} functions added with {sum(int(r['size']) for r in new)} bytes")
    print(f"{len(unexplained)} places unexplained, {sum(n for _, n in unexplained)} bytes")
    for at, length in sorted(unexplained, key=lambda u: -u[1])[:5]:
        print(f"  {at:#010x} {length}")
    merged = sorted(rows + new, key=lambda r: int(r["address"], 16))
    for a, b in zip(merged, merged[1:]):
        assert int(a["address"], 16) + int(a["size"]) <= int(b["address"], 16) or a["origin"] != "spiel" or b["origin"] != "spiel", a
    if "--write" in sys.argv:
        with path.open("w", encoding="utf-8", newline="") as f:
            out = csv.DictWriter(f, fields, lineterminator="\n")
            out.writeheader()
            out.writerows(merged)


if __name__ == "__main__":
    main()
