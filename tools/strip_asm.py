"""Remove the __asm versions of the functions that were assembly in the original and keep their C++ versions.

uv run tools/strip_asm.py [--list] [files...]

The __asm blocks are machine code of the original, written out by tools/gen_asm.py. The C++ version stays: each
"#ifdef RCR_NO_ASM / C++ / #else / __asm / #endif" becomes the C++ version under the // FUNCTION: line of the
__asm version. tools/gen_asm.py <addresses> writes the blocks back from your own RCRacers.exe, byte for byte;
--list prints those addresses. Without files it works on every .cpp in src/.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BLOCK = re.compile(
    r"#ifdef RCR_NO_ASM\n(?P<cpp>.*?)\n#else\n(?P<marker>// FUNCTION: RCRACERS (?P<address>0x[0-9a-f]+)\n)"
    r"__declspec\(naked\) [^{]*?\n\{\n    __asm \{\n.*?\n    \}\n\}\n#endif",
    re.S,
)


def strip(text):
    """(text without __asm blocks, addresses of the removed blocks)."""
    addresses = []

    def keep_cpp(match):
        addresses.append(match["address"])
        return match["marker"] + match["cpp"]

    return BLOCK.sub(keep_cpp, text), addresses


def main():
    args = [a for a in sys.argv[1:] if a != "--list"]
    files = [Path(a) for a in args] or sorted((ROOT / "src").rglob("*.cpp"))
    removed = []
    for path in files:
        text = path.read_text(encoding="utf-8")
        stripped, addresses = strip(text)
        if "__asm" in stripped:
            sys.exit(f"{path}: __asm left that is not a generated block")
        if addresses and "--list" not in sys.argv:
            path.write_text(stripped, encoding="utf-8", newline="\n")
        removed += addresses
    print(" ".join(removed) if "--list" in sys.argv else f"{len(removed)} __asm versions removed")


if __name__ == "__main__":
    main()
