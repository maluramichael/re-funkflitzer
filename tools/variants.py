"""Try many source variants of one function and rank them against the original.

uv run tools/variants.py <src file> <address> <variants file>

The variants file holds replacements for the text from the "// FUNCTION:" line of
that address to the next annotation (or end of file), separated by lines "=====".
A variant that carries its own annotation line (helpers above it) is used as is.

All variants are compiled at once (12 per compiler call, 4 calls in parallel) and ranked by the
score of tools/evolve.py; relocated operands are ignored. That is a search aid: an "identical"
still has to be confirmed with tools/check.py (reccmp). The source file is not touched.
"""

import re
import struct
import subprocess
import sys
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build  # noqa: E402
from libmatch import code_sections, pe_text  # noqa: E402

ROOT = build.ROOT


IMAGE = range(0x401000, 0x1200000)  # operands in here are addresses


def instructions(code):
    """Disassembly with addresses and call targets blanked, so both sides compare."""
    out = []
    for ins in Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, 0):
        ops = "X" if ins.mnemonic == "call" and ins.op_str.startswith("0x") else ins.op_str
        ops = re.sub(r"0x[0-9a-f]+", lambda m: "X" if int(m[0], 16) in IMAGE else m[0], ops)
        out.append(f"{ins.mnemonic} {ops}")
    while out and out[-1].startswith("nop"):
        out.pop()
    return out


def original_instructions(address, length):
    base, text = pe_text(build.ORIG)
    return instructions(text[address - base : address - base + length])


def function_size(address):
    for line in (ROOT / "docs/funktionen.csv").read_text(encoding="utf-8").splitlines()[1:]:
        fields = line.split(",")
        if int(fields[0], 16) == address:
            return int(fields[1])
    raise SystemExit("address not in docs/funktionen.csv")


def main():
    import evolve  # imports this module itself

    source, address, variants = Path(sys.argv[1]).resolve(), int(sys.argv[2], 16), Path(sys.argv[3])
    text = source.read_text(encoding="utf-8")
    marker = f"// FUNCTION: RCRACERS {address:#010x}"
    start = text.index(marker)
    after = re.search(r"\n// (FUNCTION|STUB|GLOBAL|SYNTHETIC):", text[start + 10 :])
    end = start + 10 + after.start() if after else len(text)
    target = evolve.Target(address, source)
    target.include = [build.ROOT / "src", source.parent]
    bodies = [b if "// FUNCTION:" in b else f"{marker}\n{b}"
              for b in re.split(r"^=====\n", variants.read_text(encoding="utf-8"), flags=re.M)]
    whole = evolve.copy.copy(target)
    whole.head, whole.body, whole.tail = text[:start], bodies[0], text[end:]
    local = threading.local()

    def batch(chunk):
        if not hasattr(local, "batch"):
            local.batch = evolve.Batch(whole)
        return local.batch.compile(chunk)

    chunks = [bodies[i : i + 12] for i in range(0, len(bodies), 12)]
    with ThreadPoolExecutor(4) as pool:
        results = [r for part in pool.map(batch, chunks) for r in part]
    ranked, known = [], {}
    for n, sections in enumerate(results):
        if sections is None:
            print(n, "does not compile")
            continue
        value = evolve.judge(target, sections, known)[0]
        ranked.append((value, n))
        if value == 1:
            print(f"{n}: identical\n{bodies[n]}")
    print(" ".join(f"{n}:{v:.2%}" for v, n in sorted(ranked, key=lambda r: (-r[0], r[1]))[:8]))


if __name__ == "__main__":
    main()
