"""Try many source variants of one function and rank them against the original.

uv run tools/variants.py <src file> <address> <variants file>

The variants file holds replacements for the text from the "// FUNCTION:" line of
that address to the next annotation (or end of file), separated by lines "=====".
A variant that carries its own annotation line (helpers above it) is used as is.

Only the one file is compiled and its function is compared instruction by
instruction, relocated bytes ignored (about a second per variant). That is a
search aid: a hit still has to be confirmed with tools/check.py (reccmp).
The source file is restored afterwards.
"""

import difflib
import re
import struct
import subprocess
import sys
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


def compile_function(source, symbol):
    env_tc = build.TC
    env = {"INCLUDE": str(env_tc / "INCLUDE"), "LIB": str(env_tc / "LIB")}
    env["PATH"] = f"{env_tc / 'BIN'};{__import__('os').environ['PATH']}"
    env = {**__import__("os").environ, **env}
    done = subprocess.run(
        [str(env_tc / "BIN/CL.EXE"), *build.cflags(source), f"/I{ROOT / 'src'}", "/Fovariant.obj", "/Fdvariant.pdb", str(source)],
        cwd=build.BUILD, env=env, capture_output=True, timeout=120,
    )
    if done.returncode:
        raise ValueError(done.stdout.decode("cp850", "replace")[-300:])
    for code, masked, symbols in code_sections((build.BUILD / "variant.obj").read_bytes()):
        if any(symbol in name for _, name in symbols):
            # give relocated operands an address-like value, the object has zeros there
            patched = bytearray(code)
            for offset in sorted(masked)[::4]:
                patched[offset : offset + 4] = struct.pack("<I", IMAGE.start)
            return bytes(patched)
    raise ValueError(f"no function with symbol {symbol}")


def function_size(address):
    for line in (ROOT / "docs/funktionen.csv").read_text(encoding="utf-8").splitlines()[1:]:
        fields = line.split(",")
        if int(fields[0], 16) == address:
            return int(fields[1])
    raise SystemExit("address not in docs/funktionen.csv")


def main():
    source, address, variants = Path(sys.argv[1]).resolve(), int(sys.argv[2], 16), Path(sys.argv[3])
    original = source.read_text(encoding="utf-8")
    marker = f"// FUNCTION: RCRACERS {address:#010x}"
    start = original.index(marker)
    after = re.search(r"\n// (FUNCTION|STUB|GLOBAL):", original[start + 10 :])
    end = start + 10 + after.start() if after else len(original)
    # "Type Class::Name(" or "Type Name(" in the first signature after the marker
    name = re.search(r"(?:(\w+)::)?(\w+)\s*\(", original[start + len(marker) :])
    symbol = f"?{name[2]}@{name[1]}@@" if name[1] else f"?{name[2]}@@"
    if name[1] == name[2]:
        symbol = f"??0{name[1]}@@"  # constructors have their own mangling
    size = function_size(address)
    best = []
    build.BUILD.mkdir(exist_ok=True)
    try:
        for n, body in enumerate(re.split(r"^=====\n", variants.read_text(encoding="utf-8"), flags=re.M)):
            if "// FUNCTION:" not in body:
                body = f"{marker}\n{body}"
            source.write_text(original[:start] + body + original[end:], encoding="utf-8")
            try:
                code = compile_function(source, symbol)
            except ValueError as error:
                print(n, "failed:", error)
                continue
            ours = instructions(code)
            theirs = original_instructions(address, size)
            ratio = difflib.SequenceMatcher(None, theirs, ours, autojunk=False).ratio()
            best.append((ratio, n))
            if ours == theirs:
                print(f"{n}: identical\n{body}")
                break
    finally:
        source.write_text(original, encoding="utf-8")
    print(" ".join(f"{n}:{r:.1%}" for r, n in sorted(best, reverse=True)[:8]))


if __name__ == "__main__":
    main()
