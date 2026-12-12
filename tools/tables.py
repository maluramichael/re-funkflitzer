"""Turn the raw analysis in .local/analysis into the committed tables.

data/library.csv    library symbols for reccmp (from tools/libmatch.py)
docs/funktionen.csv every function: address, size, name, origin, source file
Run: uv run tools/tables.py
"""

import csv
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ANALYSIS = ROOT / ".local/analysis"
# link order in .text: game, LIBCMT, LZO, then the compiler's EH funclets (.text$x)
CRT_START, LZO_START, LZO_END = 0x4549A0, 0x460F80, 0x4616E0


def library():
    seen = {}
    with open(ANALYSIS / "libmatch.csv", newline="") as f:
        for line in list(f)[1:]:
            c = line.strip().split(",")
            address, size, hits = int(c[0], 16), int(c[1]), int(c[-1])
            if hits == 1:
                seen.setdefault(address, (size, ",".join(c[2:-3])))
    with open(ROOT / "data/library.csv", "w", newline="\n") as f:
        f.write("address|type|symbol|size\n")
        for address, (size, symbol) in sorted(seen.items()):
            f.write(f"{address:08x}|library|{symbol}|{size}\n")
    return seen


def functions():
    with open(ANALYSIS / "functions.tsv", encoding="utf-8") as f:
        rows = list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))
    counts, sizes = Counter(), Counter()
    with open(ROOT / "docs/funktionen.csv", "w", newline="\n", encoding="utf-8") as f:
        out = csv.writer(f, lineterminator="\n")
        out.writerow(["address", "size", "name", "origin", "source"])
        for r in rows:
            address, size = int(r["address"], 16), int(r["size"])
            source = re.search(r"rcracing\\+Dev\\+([\w\\]+\.cpp)", r["strings"] or "", re.I)
            if r["thunk"] == "true":
                origin = "import"
            elif r["name"].startswith(("Unwind@", "Catch")):
                origin = "eh-funclet"
            elif LZO_START <= address < LZO_END:
                origin = "fremd"
            elif address >= CRT_START:
                origin = "laufzeit"
            else:
                origin = "spiel"
            counts[origin] += 1
            sizes[origin] += size
            out.writerow(
                [r["address"], size, r["name"], origin, re.sub(r"\\+", "/", source[1]) if source else ""]
            )
    for origin, n in counts.most_common():
        print(f"{origin}: {n} functions, {sizes[origin]} bytes")


if __name__ == "__main__":
    (ROOT / "data").mkdir(exist_ok=True)
    print(f"library symbols: {len(library())}")
    if (ANALYSIS / "functions.tsv").exists():
        functions()
