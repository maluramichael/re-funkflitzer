"""Turn the Ghidra pseudocode of every untouched game function into C++ that compiles, and measure it.

uv run tools/seed.py            write .local/seed/src/<address>.cpp, compile once, score, print the table
uv run tools/seed.py 0x42e1b0   one function: show the translation, the compiler message and the score

The output is a starting point for tools/evolve.py (--src .local/seed/src), not readable source.
"""

import collections
import csv
import re
import sys
from concurrent.futures import ThreadPoolExecutor

from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

import build_match as build
import matching
import evolve
from evolve import closing, split_top

ROOT = build.ROOT
DECOMP = ROOT / ".local/analysis/decomp"
OUT = ROOT / ".local/seed/src"

HEADER = """#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <new.h>
typedef unsigned char undefined, undefined1, uchar, byte_;
typedef unsigned short undefined2, ushort_;
typedef unsigned int undefined4, undefined3, uint;
typedef unsigned __int64 undefined5, undefined6, undefined7, undefined8, ulonglong;
typedef __int64 longlong;
typedef double float10;
typedef unsigned char byte;
typedef unsigned short ushort;
typedef unsigned long ulong;
typedef void code;
typedef int int3;
typedef unsigned int uint3;
#define CONCAT11(a, b) ((unsigned short)(((unsigned char)(a) << 8) | (unsigned char)(b)))
#define CONCAT12(a, b) ((unsigned int)(((unsigned char)(a) << 16) | (unsigned short)(b)))
#define CONCAT21(a, b) ((unsigned int)(((unsigned short)(a) << 8) | (unsigned char)(b)))
#define CONCAT22(a, b) ((unsigned int)(((unsigned int)(unsigned short)(a) << 16) | (unsigned short)(b)))
#define CONCAT31(a, b) ((unsigned int)(((unsigned int)(a) << 8) | (unsigned char)(b)))
#define CONCAT44(a, b) (((unsigned __int64)(unsigned int)(a) << 32) | (unsigned int)(b))
#define SUB21(x, n) ((unsigned char)((unsigned short)(x) >> ((n) * 8)))
#define SUB41(x, n) ((unsigned char)((unsigned int)(x) >> ((n) * 8)))
#define SUB42(x, n) ((unsigned short)((unsigned int)(x) >> ((n) * 8)))
#define SUB81(x, n) ((unsigned char)((unsigned __int64)(x) >> ((n) * 8)))
#define SUB84(x, n) ((unsigned int)((unsigned __int64)(x) >> ((n) * 8)))
#define ZEXT14(x) ((unsigned int)(unsigned char)(x))
#define ZEXT24(x) ((unsigned int)(unsigned short)(x))
#define ZEXT48(x) ((unsigned __int64)(unsigned int)(x))
#define SEXT14(x) ((int)(char)(x))
#define SEXT24(x) ((int)(short)(x))
#define SEXT48(x) ((__int64)(int)(x))
#define ROUND(x) (x)
#define SQRT(x) sqrt(x)
#define ABS(x) fabs(x)
#define DWORD_PTR DWORD
#define ULONG_PTR DWORD
#define LONG_PTR LONG
#define INT_PTR int
#define UINT_PTR UINT
"""

SIGNATURE = re.compile(r"^(?P<ret>.*?)\s*(?P<conv>__fastcall|__thiscall|__cdecl|__stdcall)?\s*\b(?P<name>[\w:~]+)\((?P<params>.*)\)\s*$", re.S)
GLOBAL = re.compile(r"\b_?(?:PTR_DAT|PTR_FUN|PTR_LAB|PTR_s|PTR|DAT|LAB|FUN|FLOAT|DOUBLE|s|u)_\w*?[0-9a-f]{8}(?:_\d+)?\b")
FLOATS = ("float", "double", "float10")


def signature(text):
    """(return type, convention, name, [(type, name)]) of a decompiled file."""
    head = re.sub(r"/\*.*?\*/", "", text, flags=re.S).split("\n{")[0].strip()
    m = SIGNATURE.match(" ".join(head.split()))
    params = []
    for p in split_top(m["params"], ","):
        p = p.strip()
        if p and p != "void" and p != "...":
            words = re.match(r"(.*?)(\w+)\s*(\[\d*\])?$", p)
            params.append((words[1].strip(), words[2]))
    return m["ret"].strip(), m["conv"] or "", m["name"], params


class Image:
    def __init__(self):
        import variants

        self.base, self.text = variants.pe_text(build.ORIG)

    def widths(self, address):
        """global address -> C type, from how the original reads and writes it."""
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        md.detail = True
        out = {}
        for ins in md.disasm(evolve.original_code(address), address):
            for op in ins.operands:
                if op.type == X86_OP_MEM and op.mem.disp > 0x400000:
                    if ins.mnemonic.startswith("fi"):
                        kind = "int"
                    elif ins.mnemonic.startswith("f"):
                        kind = "double" if op.size == 8 else "float"
                    else:
                        kind = {1: "unsigned char", 2: "unsigned short"}.get(op.size, "int")
                    out.setdefault(op.mem.disp, kind)
                elif op.type == X86_OP_IMM and op.imm > 0x400000:
                    out.setdefault(op.imm, None)
        return out


def calls(body, pattern):
    """(match, argument list, end) for every match of pattern that is followed by "("."""
    for m in re.finditer(pattern, body):
        open_ = m.end()
        if open_ < len(body) and body[open_] == "(":
            end = closing(body, open_)
            inner = body[open_ + 1 : end].strip()
            yield m, [a.strip() for a in split_top(inner, ",")] if inner else [], end + 1


def used(body, start):
    before = body[:start].rstrip()
    return bool(before) and before[-1] not in ";{}" and not before.endswith("else")


def cast(type_, expr):
    return expr if type_ in ("", "void") or "[" in type_ else f"({type_})({expr})"


def indirect(body):
    """Calls through function pointers: a zero argument vtable call passes the object in ecx."""
    pointer_vars = set(re.findall(r"code \*(\w+);", body))
    pattern = r"\(\*\*\(code \*\*\)|\(\*\(code \*\)|" + "|".join([rf"\(\*{v}(?=\))" for v in pointer_vars] or [r"(?!)"])
    while m := re.search(pattern, body):
        start = m.start()
        end = closing(body, start)
        inner = body[start + 1 : end]
        if inner.startswith("**(code **)"):
            slot = inner[len("**(code **)") :]
            target = f"*(void **){slot}"
        elif inner.startswith("*(code *)"):
            slot = target = inner[len("*(code *)") :]
        else:
            slot = target = inner[1:]
        if body[end + 1 : end + 2] != "(":
            return body
        last = closing(body, end + 1)
        args = [a.strip() for a in split_top(body[end + 2 : last], ",") if a.strip()]
        vtable = re.fullmatch(r"\(\*(\w+) \+ (?:0x[0-9a-f]+|\d+)\)", slot) or re.fullmatch(r"\(\*\*\(int \*\*\)(.+?) \+ (?:0x[0-9a-f]+|\d+)\)", slot)
        if vtable and not args:
            args = [f"*(int *){vtable[1]}" if slot.startswith("(**(int") else vtable[1]]
        types = ", ".join(["int"] * len(args)) or "void"
        result = "int" if used(body, start) else "void"
        call = f"(({result} (__fastcall *)({types}))({target}))({', '.join(cast('int', a) for a in args)})"
        body = body[:start] + call + body[last + 1 :]
    return body


def translate(address, sigs, image):
    text = (DECOMP / f"{address:08x}.c").read_text(encoding="utf-8")
    ret, conv, name, params = sigs[address]
    body = text[text.index("\n{") + 1 :]
    body = re.sub(r"/\*.*?\*/", "", body, flags=re.S)
    # exception frames come from C++ objects, which the pseudocode does not have
    if "ExceptionList" in body:
        body = re.sub(r"^.*\b(ExceptionList|puStack_8)\b.*\n", "", body, flags=re.M)
        body = re.sub(r"^ +(uStack_4|local_4)(\._\d_\d_)? = .*;\n", "", body, flags=re.M)
    body = re.sub(r"(\w+)\._(\d+)_(\d)_", lambda m: f"*({ {'1': 'undefined1', '2': 'undefined2', '4': 'undefined4', '3': 'undefined4'}.get(m[3], 'undefined4')} *)((char *)&{m[1]} + {m[2]})", body)
    body = body.replace("(code *)0x0", "0").replace("operator_new(", "operator new(").replace("operator_delete(", "operator delete(")
    body = re.sub(r"\b__(snprintf|vsnprintf|stricmp|strnicmp|itoa)\(", r"_\1(", body)
    body = re.sub(r"(?<![\w.>])_(strncpy|sprintf|sscanf|free|malloc|memset|memcpy|strchr|strrchr|strstr|strtok|strncmp|atoi|atof|rand|srand|fopen|fclose|fread|fwrite|fseek|ftell|fprintf|fgets|qsort)\(", r"\1(", body)
    # one statement per line, the error repair works line by line
    body = re.sub(r"(?<!\*/)(?<=[,=(&|+\-*])\n\s+", " ", body)
    body = body.replace("___RTDynamicCast", "__RTDynamicCast")
    body = re.sub(r"__RTDynamicCast\((?=[\w*&(])", "__RTDynamicCast((void *)", body)
    body = re.sub(r"\bthunk_(FUN_[0-9a-f]{8})", r"\1", body)
    body = re.sub(r"(\w+)::(\w+)", r"\1__\2", body)  # class scoped symbols become plain names
    body = indirect(body)

    decls, structs = [], {}
    # calls to functions whose signature is known
    used_result = collections.defaultdict(bool)
    for m, args, _ in calls(body, r"\bFUN_[0-9a-f]{8}\b"):
        used_result[m[0]] |= used(body, m.start())
    seen = set()
    while True:
        found = next(((m, a, e) for m, a, e in calls(body, r"(?<![>.])\bFUN_[0-9a-f]{8}\b")), None)
        if not found:
            break
        m, args, end = found
        callee = m[0]
        r, c, _, p = sigs.get(int(callee[4:], 16), ("int", "__fastcall", callee, []))
        r = "int" if r == "void" and used_result[callee] else r
        method = c == "__thiscall" and args
        rest = args[1:] if method else args
        declared = p[1:] if method else p
        types = [declared[i][0] if i < len(declared) else "int" for i in range(len(rest))]
        passed = ", ".join(cast(t, a) for t, a in zip(types, rest))
        if method:
            structs.setdefault(callee, set()).add(f"{r} m_{callee}({', '.join(types)});")
            new = f"((S_{callee} *)({args[0]}))->m_{callee}({passed})"
        else:
            if (callee, len(types)) not in seen and int(callee[4:], 16) != address:
                seen.add((callee, len(types)))
                decls.append(f"{r} {'' if c == '__thiscall' else c} {callee}({', '.join(types)});")
            new = f"CALL_{callee}({passed})"
        body = body[: m.start()] + new + body[end:]
    body = body.replace("CALL_FUN_", "FUN_")

    locals_ = dict((n, t.strip()) for t, n in re.findall(r"^  ((?:unsigned )?\w+ \**)(\w+)(?: \[\d+\])?;$", body, re.M))
    for t, n in re.findall(r"^  ((?:unsigned )?\w+ \**)(\w+) \[\d+\];$", body, re.M):
        locals_[n] = t.strip() + "[]"
    locals_ = {n: t for n, t in locals_.items() if t.split()[0] not in ("return", "goto")}
    locals_.update((n, t) for t, n in params)

    widths = image.widths(address)
    globals_ = {}
    for g in sorted(set(GLOBAL.findall(body))):
        if re.search(rf"^\s*{g}:|goto {g};", body, re.M) or (g.startswith("FUN_") and re.search(rf"\b{g}\(", body)):
            continue
        where = int(re.findall(r"[0-9a-f]{8}", g)[-1], 16)
        if g.startswith("FUN_"):
            decls.append(f"int {g}();")  # only its address is taken
        elif g.startswith(("s_", "u_", "LAB_")) or re.search(rf"\b{g}\[", body):
            elem = widths.get(where) or ("char" if g.startswith(("s_", "u_")) else "int")
            decls.append(f"extern {elem} {g}[];")
        else:
            deref = re.search(rf"\*{g}\b", body)  # unary, a product is written with spaces
            kind = "int *" if deref or g.startswith("PTR") else widths.get(where) or "int"
            globals_[g] = kind
            decls.append(f"extern {kind} {g};")

    decls += [f"extern int {n};" for n in sorted(set(re.findall(r"\b\w+__(?:RTTI_Type_Descriptor|vftable)\w*", body)))]

    types = {**locals_, **globals_}

    def assignment(m):
        t = types.get(m[2], "")
        return m[0] if not t or t.startswith(FLOATS) or t.endswith("[]") else f"{m[1]}{m[2]} = ({t})({m[3]});"

    body = re.sub(r"^([ \t]+)(\w+) = ([^;\n{}]+);$", assignment, body, flags=re.M)
    body = re.sub(r"^([ \t]+\*\(((?:unsigned )?\w+ \**)\*\)[^=;\n]+) = ([^;\n{}]+);$",
                  lambda m: m[0] if m[2].strip().startswith(FLOATS) else f"{m[1]} = ({m[2].strip()})({m[3]});", body, flags=re.M)
    if ret != "void":
        body = re.sub(r"\breturn ([^;]+);", lambda m: f"return ({ret})({m[1]});", body)

    # registers Ghidra could not turn into parameters, and the object pointer
    this = None
    if conv == "__thiscall" and params:
        this, params = params[0], params[1:]
    hidden = re.search(r"^  (.*?)\b(in_ECX);\n", body, re.M)
    if hidden:
        this = this or (hidden[1].strip(), "in_ECX")
        body = body.replace(hidden[0], "")
    lead = f"  {this[0]} {this[1]} = ({this[0]})this;\n" if this else ""
    body = "{\n" + lead + body[body.index("{") + 1 :]

    args = ", ".join(f"{t} {n}" for t, n in params)
    out = ['#include "seed.h"', ""]
    out += [f"struct S_{s} {{ {' '.join(sorted(methods))} }};" for s, methods in structs.items() if s != name]
    out += decls
    if this:
        own = sorted(structs.get(name, set()))
        out.append(f"struct S_{name} {{ {ret} m_{name}({', '.join(t for t, _ in params)}); {' '.join(o for o in own if ret not in o)} }};")
        head = f"{ret} S_{name}::m_{name}({args or 'void'})"
    else:
        head = f"{ret} {conv} {name}({args or 'void'})"
    out += ["", f"// FUNCTION: RCRACERS {address:#010x}", head, body.rstrip(), ""]
    return "\n".join(out)


def operand_bounds(line, start, end):
    """Widest operands around the operator at line[start:end] inside the same parentheses."""
    depth, left = 0, start
    while left > 0:
        c = line[left - 1]
        if c == ")":
            depth += 1
        elif c == "(":
            if not depth:
                break
            depth -= 1
        elif not depth and line[left - 2 : left] in ("&&", "||"):
            break
        left -= 1
    depth, right = 0, end
    while right < len(line):
        c = line[right]
        if c == "(":
            depth += 1
        elif c == ")":
            if not depth:
                break
            depth -= 1
        elif not depth and (line[right : right + 2] in ("&&", "||") or c == ";"):
            break
        right += 1
    return left, right


def repair_line(line, code, text):
    quoted = [q.strip() for q in re.findall(r"'([^']*)'", text)]
    if code == "C2440" and len(quoted) >= 3 and "[" not in quoted[2]:
        to = quoted[2]
        m = re.match(r"(\s*return )(.*);$", line) or re.match(r"(\s*.*?[^=!<>+\-*/&|^ ] = )(.*);$", line)
        if m and m[2].count("(") == m[2].count(")"):
            return f"{m[1]}({to})({m[2]});"
        at = line.find(" = ")  # an assignment inside a condition or a comma list
        if at >= 0:
            depth, end = 0, at + 3
            while end < len(line) and not (depth == 0 and line[end] in ",);"):
                depth += (line[end] == "(") - (line[end] == ")")
                end += 1
            return f"{line[:at + 3]}({to})({line[at + 3:end]}){line[end:]}"
        return line
    if code == "C2664" and len(quoted) >= 3 and "[" not in quoted[2]:
        number = re.search(r"Parameters? (\d+)|parameter (\d+)", text)
        for m, args, end in calls(line, rf"(?<![\w.]){re.escape(quoted[0])}\b"):
            n = int(number[1] or number[2]) - 1
            if n < len(args):
                args[n] = f"({quoted[2]})({args[n]})"
                return f"{line[: m.end()]}({', '.join(args)}){line[end:]}"
    if code == "C2446" and quoted and quoted[0] in ("==", "!=", "<", ">", "<=", ">="):
        at = line.find(f" {quoted[0]} ")
        if at >= 0:
            left, right = operand_bounds(line, at, at + len(quoted[0]) + 2)
            return f"{line[:left]}(int)({line[left:at]}) {quoted[0]} (int)({line[at + len(quoted[0]) + 2:right]}){line[right:]}"
    if code == "C2100":
        return re.sub(r"(?<![\w)\]] )(?<![\w)\]])\*(?!\()([A-Za-z_]\w*)", r"*(int *)\1", line)
    return line


def repair(source, message):
    lines = source.read_text(encoding="utf-8").split("\n")
    changed, undeclared = set(), []
    for m in re.finditer(r"\((\d+)\) : error (C\d+): (.*)", message):
        n, code, text = int(m[1]) - 1, m[2], m[3].strip()
        if code == "C2065":
            name = re.findall(r"'([^']*)'", text)[0]
            if name not in undeclared:
                undeclared.append(name)
        elif n not in changed and n < len(lines):
            new = repair_line(lines[n], code, text)
            if new != lines[n]:
                lines[n] = new
                changed.add(n)
    text_now = "\n".join(lines)
    functions = [n for n in undeclared if re.search(rf"(?<![\w.>]){n}\(", text_now)]
    undeclared = [n for n in undeclared if n not in functions]
    if functions:
        start = next(i for i, x in enumerate(lines) if x.startswith("// FUNCTION:"))
        new = [f'extern "C" int {n}(...);' for n in functions if f'extern "C" int {n}(...);' not in lines]
        lines[start:start] = new
        changed.update(new)
    if undeclared:
        start = next(i for i, x in enumerate(lines) if x.startswith("// FUNCTION:"))
        brace = next(i for i in range(start, len(lines)) if lines[i] == "{")
        new = [f"  int {name};" for name in undeclared if f"  int {name};" not in lines]
        lines[brace + 1 : brace + 1] = new
        changed.update(new)
    source.write_text("\n".join(lines), encoding="utf-8")
    return bool(changed)


def measure(address):
    """(score or None, reason)"""
    source = OUT / f"{address:08x}.cpp"
    message = ""
    for _ in range(10):
        sections, message = evolve.compile_text(source, source.read_text(encoding="utf-8"), [OUT])
        if sections is not None or not repair(source, message):
            break
    try:
        target = evolve.Target(address, source)
    except (ValueError, IndexError) as error:
        return None, f"Aufbau: {error}"
    result = evolve.score(target, target.body, [OUT])
    if result:
        return result[0], ""
    error = re.search(r"error (C\d+): (.*)", message)
    return None, f"{error[1]}: {error[2].strip()}" if error else message[:200]


def main():
    import guard

    guard.limit()
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "seed.h").write_text(HEADER, encoding="utf-8")
    rows = list(csv.DictReader((ROOT / "docs/funktionen.csv").open(encoding="utf-8")))
    sigs = {}
    for path in DECOMP.glob("*.c"):
        try:
            sigs[int(path.stem, 16)] = signature(path.read_text(encoding="utf-8"))
        except (TypeError, ValueError):
            pass
    image = Image()
    done = matching.annotated()
    wanted = [int(a, 16) for a in sys.argv[1:]] or [int(r["address"], 16) for r in rows if r["origin"] == "spiel" and int(r["address"], 16) not in done]

    def one(address):
        source = OUT / f"{address:08x}.cpp"
        source.unlink(missing_ok=True)
        try:
            source.write_text(translate(address, sigs, image), encoding="utf-8")
        except (KeyError, ValueError, IndexError, TypeError, OSError) as error:
            return address, None, f"Übersetzer: {type(error).__name__} {error}"
        return (address, *measure(address))

    with ThreadPoolExecutor(20) as pool:
        results = list(pool.map(one, wanted))
    if len(sys.argv) > 1:
        for address, value, reason in results:
            print((OUT / f"{address:08x}.cpp").read_text(encoding="utf-8"))
            print(f"{address:#010x}  {value}  {reason}")
        return

    size = {int(r["address"], 16): int(r["size"]) for r in rows}
    with (OUT.parent / "result.csv").open("w", encoding="utf-8", newline="\n") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(["address", "size", "score", "reason"])
        writer.writerows((f"{a:#010x}", size[a], "" if v is None else f"{v:.4f}", r) for a, v, r in results)
    classes = [("übersetzt nicht", lambda v: v is None), ("identisch", lambda v: v == 1), ("95 bis unter 100 %", lambda v: v and 0.95 <= v < 1),
               ("80 bis unter 95 %", lambda v: v and 0.80 <= v < 0.95), ("unter 80 %", lambda v: v is not None and v < 0.80)]
    for label, test in classes:
        group = [a for a, v, _ in results if test(v)]
        print(f"{label:20} {len(group):4}  {sum(size[a] for a in group):7} Byte")
    reasons = collections.Counter(re.sub(r"'[^']*'", "'_'", r) for _, v, r in results if v is None)
    print("häufigste Fehler:")
    for reason, count in reasons.most_common(12):
        example = next(r for _, v, r in results if v is None and re.sub(r"'[^']*'", "'_'", r) == reason)
        print(f"{count:5}  {example[:150]}")


if __name__ == "__main__":
    main()
