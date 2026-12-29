"""Disassemble a function of the original EXE: uv run tools/disasm.py 0x401000 [bytes]."""

import struct
import sys
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_match import ORIG as EXE  # noqa: E402


def main():
    start = int(sys.argv[1], 16)
    length = int(sys.argv[2], 0) if len(sys.argv) > 2 else 0x80
    data = EXE.read_bytes()
    # sections are 1:1 mapped up to the end of .data's raw bytes (file and section alignment 0x1000)
    for ins in Cs(CS_ARCH_X86, CS_MODE_32).disasm(data[start - 0x400000 :][:length], start):
        note = ""
        for part in ins.op_str.replace("[", " ").replace("]", " ").replace(",", " ").split():
            if part.startswith("0x") and 0x462000 <= int(part, 16) < 0x470000:
                raw = data[int(part, 16) - 0x400000 :][:48].split(b"\0")[0]
                if len(raw) > 3 and all(32 <= b < 127 for b in raw):
                    note = f"  ; {raw.decode()!r}"
                else:
                    note = f"  ; {struct.unpack_from('<f', data, int(part, 16) - 0x400000)[0]:g}"
        print(f"{ins.address:08x}  {ins.mnemonic} {ins.op_str}{note}")


if __name__ == "__main__":
    main()
