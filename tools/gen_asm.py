"""Write the functions that were assembly in the original as __asm, generated from the original EXE.

uv run tools/gen_asm.py            all candidates below 100 % in build/report.json
uv run tools/gen_asm.py 0x4418cb   just these

A candidate has an ebp frame although the game is built with /O2 (VC6 does that for functions with inline
assembly) and no exception frame, plus either a note of ours naming assembly or an instruction that VC6
never emits from C++. The C++ version stays in the same file under #ifdef RCR_NO_ASM.
"""

import csv
import glob
import json
import re
import sys
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from capstone.x86 import X86_GRP_BRANCH_RELATIVE

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_match as build  # noqa: E402
from libmatch import pe_text  # noqa: E402

ROOT = build.ROOT
DATA = range(0x455000, 0x1200000)
STRING_OPS = re.compile(r"^((?:rep\w* )?(?:movs|stos|lods|scas|cmps)[bwd]) ")
# instructions VC6 does not emit from C++
HAND = re.compile(
    r"^(pusha\w*|popa\w*|cld|std|loop\w*|lods\w|jecxz|shld|shrd|rol|ror|rcl|rcr|bswap|cpuid|adc|pushf\w*|popf\w*|leave) ?"  # leave: VC6 writes mov esp, ebp under /O2
)
MARKER = r"// (?:FUNCTION|STUB): RCRACERS 0x{:08x}\n"


def candidates(only):
    sizes = {
        int(r["address"], 16): int(r["size"])
        for r in csv.DictReader((ROOT / "docs/funktionen.csv").open(encoding="utf-8"))
        if r["origin"] == "spiel"
    }
    noted = set()
    for name in glob.glob(str(ROOT / "docs/*.csv")):
        for row in csv.DictReader(open(name, encoding="utf-8")):
            if row.get("address") and re.search("assembler", " ".join(str(v) for v in row.values()), re.I):
                noted.add(int(row["address"], 16))
    report = json.loads((ROOT / "build/report.json").read_text(encoding="utf-8"))["data"]
    done = {int(e["address"], 16) for e in report if e["matching"] >= 1}
    base, text = pe_text(build.ORIG)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    for address, size in sorted(sizes.items()):
        if only and address not in only or not only and address in done:
            continue
        code = list(md.disasm(text[address - base : address - base + size], address))
        lines = [f"{i.mnemonic} {i.op_str}" for i in code]
        if lines[:2] != ["push ebp", "mov ebp, esp"] or any("fs:" in line or "cs:" in line for line in lines):
            continue
        if address in noted or any(HAND.match(line) for line in lines):
            while code and code[-1].mnemonic in ("nop", "int3"):
                code.pop()
            yield address, code


class Globals:
    """Declarations of the variables that assembly refers to, taken from their // GLOBAL: lines in src."""

    def __init__(self, sources):
        self.found = []  # (address, name, extern declaration)
        for text in sources.values():
            for match in re.finditer(r"// GLOBAL: RCRACERS (0x[0-9a-fA-F]+)\n(?://.*\n)*([^\n]+)", text):
                declaration = match[2].split("=")[0].split("//")[0].strip().rstrip(";").strip()
                name = re.search(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$", declaration)
                if name:
                    self.found.append((int(match[1], 16), name[1], f"extern {declaration};"))
        self.found.sort()

    def at(self, value):
        address, name, declaration = max(entry for entry in self.found if entry[0] <= value)
        return name, value - address, declaration


def translate(code, variables):
    """MASM lines of one function and the declarations they need."""
    start, end = code[0].address, code[-1].address + code[-1].size
    targets = {
        int(i.op_str, 16) for i in code if i.group(X86_GRP_BRANCH_RELATIVE) and start <= int(i.op_str, 16) < end
    }
    lines, needed = [], {}
    for ins in code:
        if ins.address in targets:
            lines.append(f"    L_{ins.address:x}:")
        mnemonic = {"pushal": "pushad", "popal": "popad"}.get(ins.mnemonic, ins.mnemonic)
        operands = ins.op_str
        if ins.group(X86_GRP_BRANCH_RELATIVE):
            target = int(operands, 16)
            if target not in targets:
                raise ValueError(f"{ins.address:#x} jumps out of the function")
            operands = f"L_{target:x}"
        elif string := STRING_OPS.match(f"{mnemonic} {operands}"):
            mnemonic, operands = string[1], ""
        else:

            def memory(match):
                size, parts = match[1], match[2].split(" + ")
                absolute = [p for p in parts if p.startswith("0x") and int(p, 16) in DATA]
                if not absolute:
                    return match[0]
                name, offset, needed[name] = variables.at(int(absolute[0], 16))
                index = " + ".join(p for p in parts if p != absolute[0])
                inside = " + ".join(x for x in (index, str(offset) if offset or not index else "") if x)
                return f"{size}{name}[{inside}]" if index or offset else f"{size}{name}"

            operands = re.sub(r"((?:\w+ ptr )?)\[([^\]]+)\]", memory, operands)

            def immediate(match):
                value = int(match[1], 16)
                if value not in DATA or value >= 0x470000:
                    return match[1]
                name, offset, needed[name] = variables.at(value)
                return f"offset {name}" + (f" + {offset}" if offset else "")

            operands = re.sub(r"(?<=, )(0x[0-9a-f]+)$", immediate, operands)
        if mnemonic in ("rcl", "rcr", "rol", "ror", "shl", "shr", "sar", "sal") and "," not in operands:
            operands += ", 1"
        lines.append(f"        {mnemonic} {operands}".rstrip())
    return lines, needed


def block(text, address):
    """(start, signature start, end) of the annotated function in text."""
    marker = re.search(MARKER.format(address), text, re.I)
    if not marker:
        return None
    position = marker.end()
    signature = position
    depth = 0
    for token in re.finditer(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', text[position:], re.S):
        if token[0] == "{":
            depth += 1
        elif token[0] == "}":
            depth -= 1
            if not depth:
                return marker.start(), signature, position + token.end()
    raise ValueError(f"no end of {address:#x}")


def main():
    only = {int(a, 16) for a in sys.argv[1:]}
    sources = {p: p.read_text(encoding="utf-8") for p in sorted((ROOT / "src").rglob("*.cpp"))}
    variables = Globals(sources)
    written = skipped = size = 0
    for address, code in candidates(only):
        for path, text in sources.items():
            where = block(text, address)
            if where:
                break
        else:
            print(f"{address:#010x} no source")
            skipped += 1
            continue
        start, signature, end = where
        if "__asm" in text[start:end] or "#ifdef RCR_NO_ASM\n" == text[max(start - 19, 0) : start]:
            continue
        try:
            lines, needed = translate(code, variables)
        except (ValueError, KeyError) as error:
            print(f"{address:#010x} {error}")
            skipped += 1
            continue
        cpp = text[signature:end]
        head = cpp[: cpp.index("{")].rstrip()
        externs = "".join(
            f"{d}\n" for name, d in needed.items() if not re.search(rf"^[^\n/]*\b{name}\b\s*[\[;=]", text, re.M)
        )
        asm = "\n".join(lines)
        sources[path] = (
            f"{text[:start]}{externs}#ifdef RCR_NO_ASM\n{cpp}\n#else\n// FUNCTION: RCRACERS {address:#010x}\n"
            f"__declspec(naked) {head}\n{{\n    __asm {{\n{asm}\n    }}\n}}\n#endif{text[end:]}"
        )
        path.write_text(sources[path], encoding="utf-8", newline="\n")
        written += 1
        size += sum(i.size for i in code)
    print(f"{written} written ({size} bytes), {skipped} skipped")


if __name__ == "__main__":
    main()
