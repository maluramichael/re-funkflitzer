"""Try many source variants of one function and rank them against the original.

uv run tools/variants.py <src file> <address> <variants file>     variants: whole functions, split by "====="

The variants file holds replacements for the text from the "// FUNCTION:" line of
that address to the next annotation (or end of file), separated by lines "=====".
A variant that carries its own annotation line (helpers above it) is used as is.

All variants are compiled at once (12 per compiler call, 4 calls in parallel) and ranked by the
score of tools/evolve.py; relocated operands are ignored. That is a search aid: an "identical"
still has to be confirmed with tools/matching.py (reccmp). The source file is not touched.
"""

import os
import re
import struct
import subprocess
import sys
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_match as build  # noqa: E402
from libmatch import code_sections, pe_text  # noqa: E402

ROOT = build.ROOT


IMAGE = range(0x401000, 0x1200000)  # operands in here are addresses


PADDING = {"lea ecx, [ecx]", "mov edi, edi", "mov eax, eax", "lea esp, [esp]", "lea ebx, [ebx]"}


def instructions(code):
    """Disassembly with addresses and call targets blanked, so both sides compare."""
    out = []
    for ins in Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, 0):
        ops = "X" if ins.mnemonic == "call" and ins.op_str[0].isdigit() else ins.op_str
        if ins.mnemonic == "jmp" and re.fullmatch(r"(0x)?[0-9a-f]+", ins.op_str) and int(ins.op_str, 16) > len(code):
            ops = "X"  # a call at the very end
        ops = re.sub(r"0x[0-9a-f]+", lambda m: "X" if int(m[0], 16) in IMAGE else m[0], ops)
        ops = re.sub(r"fs:\[\w+\]", "fs:[0]", ops)  # __except_list is relocated in the object, 0 in the EXE
        out.append(f"{ins.mnemonic} {ops}")
    for i in range(1, len(out)):  # padding or a jump table behind the last jump or return
        if out[i - 1].startswith(("ret", "jmp")) and (out[i].startswith(("nop", "add byte ptr [eax]")) or out[i] in PADDING):
            del out[i:]
            break
    while out and (out[-1].startswith("nop") or out[-1] in PADDING):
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
    import guard

    guard.limit()

    source, address, variants = Path(sys.argv[1]).resolve(), int(sys.argv[2], 16), Path(sys.argv[3])
    target = evolve.Target(address, source)
    target.include = [build.ROOT / "src", source.parent]
    # a variant is the whole function (signature and braces), the marker line may be left out
    before = target.head[: target.head.rindex(target.signature)]
    marker = f"// FUNCTION: RCRACERS {address:#010x}"
    bodies = [b.replace(marker, "").strip("\n")
              for b in re.split(r"^=====\n", variants.read_text(encoding="utf-8"), flags=re.M) if b.strip()]
    whole = evolve.copy.copy(target)
    whole.head, whole.body = before, bodies[0]
    local = threading.local()

    def batch(chunk):
        if not hasattr(local, "batch"):
            local.batch = evolve.Batch(whole)
        return local.batch.compile(chunk)

    chunks = [bodies[i : i + 12] for i in range(0, len(bodies), 12)]
    with ThreadPoolExecutor(int(os.environ.get("RCR_JOBS", 4))) as pool:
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
