"""Search over the way small inline functions are written.

Two inline functions that do the same can give different code far behind their call: the scheduler of VC6 sees
other temporaries. This tool gives every call of an inline helper its own copy of the helper, writes the copies
in many equivalent ways and walks towards the original's code.

  uv run tools/helpers.py <seconds> <address>...     prints the best result, writes it to .local/helpers/
"""
import difflib
import os
import random
import re
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

import guard

guard.limit()

import build_match as build
import matching
import evolve
import variants

OUT = build.ROOT / ".local/helpers"
INLINE = re.compile(r"^(?:static )?inline ([\w &*]+?)\b(\w+)\(([^()]*)\)\s*(?=\{)", re.M)


def inline_texts(head):
    """name -> [(return type, parameters, body)]"""
    found = {}
    for m in INLINE.finditer(head):
        found.setdefault(m[2], []).append((m[1].strip(), m[3], head[m.end() : evolve.closing(head, m.end()) + 1]))
    return found


def statement_forms(text, scalar):
    """Equivalent spellings of one simple statement, as lists (before, after): after goes behind all stores."""
    out = [([text], [])]
    m = re.fullmatch(r"([\w.\[\]>-]+) ([-+*/]?)= ([^=].*);", text)
    if m and not m[1].endswith("-") and not evolve.declaration(text):
        target, op, value = m.groups()
        full = f"{target} {op} {value}" if op else value
        if op and not re.fullmatch(r"[\w.()]+", value):
            full = f"{target} {op} ({value})"
        for type_ in ("float", "double") if scalar else ("int",):
            out += [([f"{type_} t$ = {full};", f"{target} = t$;"], []), ([f"{type_} t$ = {full};"], [f"{target} = t$;"])]
            terms = evolve.signed_terms(value) if not op else None
            if terms and len(terms) > 1:
                steps = [f"{s}= {t};" for s, t in terms[1:]]
                out.append(([f"{type_} t$ = {terms[0][1]};", *(f"t$ {s}" for s in steps), f"{target} = t$;"], []))
                if type_ != "double":
                    out.append(([f"{target} = {terms[0][1]};", *(f"{target} {s}" for s in steps)], []))
                last = terms[-1]
                first = " ".join(f"{s} {t}" if k else t for k, (s, t) in enumerate(terms[:-1]))
                out.append(([f"{type_} t$ = {first};", f"{target} = t$ {last[0]} {last[1]};"], []))
                out.append(([f"{type_} t$ = {last[1]};", f"{target} = {first} {last[0]} t$;"], []))
            factor = re.fullmatch(r"([\w.]+) \* ([\w.]+)", value) if not op else None
            if factor:
                out.append(([f"{type_} t$ = {factor[1]};", f"t$ *= {factor[2]};", f"{target} = t$;"], []))
        if op:
            out.append(([f"{target} = {full};"], []))
            if op in "+*" and re.fullmatch(r"[\w.()]+", value):
                out.append(([f"{target} = {value} {op} {target};"], []))
    m = re.fullmatch(r"return (.+);", text)
    if m and scalar:
        for type_ in ("float", "double"):
            out.append(([f"{type_} t$ = {m[1]};", "return t$;"], []))
            terms = evolve.signed_terms(m[1])
            if terms and len(terms) > 1:
                out.append(([f"{type_} t$ = {terms[0][1]};", *(f"t$ {s}= {t};" for s, t in terms[1:]), "return t$;"], []))
                names = [f"t${chr(97 + k)}" for k in range(len(terms))]
                out.append(([f"{type_} {n} = {t};" for n, (_, t) in zip(names, terms)] + ["return " + " ".join(f"{s} {n}" if k else n for k, (n, (s, _)) in enumerate(zip(names, terms))) + ";"], []))
    d = evolve.declaration(text)
    if d and d["init"] and d["type"] in ("float", "double"):
        other = "double" if d["type"] == "float" else "float"
        out.append(([f"{other} {d['name']} = {d['init']};"], []))
        terms = evolve.signed_terms(d["init"])
        if terms and len(terms) > 1:
            out.append(([f"{d['type']} {d['name']} = {terms[0][1]};", *(f"{d['name']} {s}= {t};" for s, t in terms[1:])], []))
    return out + [([s], []) for s in evolve.swaps(text)]


def rewrite(signature, body, rng, uniform=None):
    """One equivalent body; uniform takes the same form for every statement that has it."""
    ret, params, _ = signature
    scalar = "float" in ret + params or "Vector" in ret + params or "Matrix" in params or "Plane" in params
    tree = evolve.parse(body)
    count = 0
    for block in [n for n in evolve.walk(tree) if n[0] == "b"]:
        out, late = [], []
        for node in block[1]:
            if node[0] != "s":
                out += late + [node]
                late = []
                continue
            forms = statement_forms(node[1], scalar)
            pick = min(uniform, len(forms) - 1) if uniform is not None else rng.choice([0, rng.randrange(len(forms))])
            count += 1
            before, after = ([x.replace("t$", f"t{count}") for x in part] for part in forms[pick])
            if late and not all(re.match(r"(float|double|int) t\d", x) for x in before):
                out += [["s", x] for x in late if isinstance(x, str)]
                late = []
            out += [["s", x] for x in before]
            late += after
        out += [["s", x] if isinstance(x, str) else x for x in late]
        block[1][:] = out
    return evolve.render(tree)


def make_variants(texts, rng, count=48):
    """name -> list of {overload index: body}; number 0 is the one in the source"""
    found = {}
    for name, overloads in texts.items():
        pool = [[o[2] for o in overloads]]
        for n in range(count * 3):
            try:
                new = [rewrite(o, o[2], rng, n + 1 if n < 9 else None) for o in overloads]
            except (ValueError, IndexError):
                break
            if new not in pool:
                pool.append(new)
            if len(pool) >= count:
                break
        found[name] = pool
    return found


class Search:
    def __init__(self, address, seed):
        self.rng = random.Random()
        self.t = t = evolve.Target(address, build.ROOT / matching.annotated()[address])
        t.include = [build.ROOT / "src", t.source.parent]
        evolve.slimmed(t)
        self.texts = inline_texts(t.head)
        self.pool = make_variants(self.texts, self.rng)
        self.sites = [(m.start(), m[0], (m[1],)) for m in re.finditer(r"(?<![\w.>])(\w+)(?=\()", t.body) if m[1] in self.texts]
        # calls inside the helpers get a choice of their own through a copy of the outer helper, one level is enough
        self.mark = t.head.rindex("// FUNCTION")
        self.head = t.head
        cut = [m.end() for m in re.finditer(r"^#include.*\n", t.head, re.M)]
        self.cut = cut[-1] if cut else 0
        self.local = threading.local()
        self.theirs = [re.sub(r"fs:\[\w+\]", "fs:[0]", x) for x in t.theirs]

    def text(self, genes):
        """(definitions, body) with a copy of the helper for every call that does not take the source's own"""
        body, used = self.t.body, {}
        for (at, name, _), g in sorted(zip(self.sites, genes), reverse=True):
            if g:
                used[name, g] = 1
                body = body[:at] + f"{name}_{g}" + body[at + len(name) :]
        defs = []
        for name, g in sorted(used, key=lambda u: self.head.index(f" {u[0]}(")):
            for (ret, params, _), new in zip(self.texts[name], self.pool[name][g]):
                defs.append(f"inline {ret} {name}_{g}({params})\n{new}\n")
        return "\n".join(defs), body

    def score(self, batch):
        t = self.t
        if not hasattr(self.local, "batch"):
            view = evolve.Target(t.address, t.source)
            view.include, view.symbol, view.tail = t.include, t.symbol, t.tail
            view.head = t.head[: self.cut] + "\n"
            view.tail = ""
            self.local.batch = evolve.Batch(view)
        bodies = []
        for genes in batch:
            defs, body = self.text(genes)
            bodies.append(t.head[self.cut : self.mark] + defs + "\n" + t.head[self.mark :] + body + t.tail)
        out = []
        for genes, sections in zip(batch, self.local.batch.compile(bodies)):
            if sections is None:
                continue
            best = None
            for code, _ in t.candidates(sections):
                ours = [re.sub(r"fs:\[\w+\]", "fs:[0]", x) for x in variants.instructions(code)]
                d = distance(self.theirs, ours)
                if best is None or d < best[0]:
                    best = (d, ours == self.theirs, tuple(genes))
            if best:
                out.append(best)
        return out


def distance(a, b):
    a, b = ([re.sub(r"^(j\w+) .*", r"\1", i) for i in x] for x in (a, b))
    ops = difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()
    return sum(max(i2 - i1, j2 - j1) for tag, i1, i2, j1, j2 in ops if tag != "equal")


def run(seconds, address, workers):
    s = Search(address, address)
    if not s.sites:
        return None
    start = (0,) * len(s.sites)
    first = s.score([start])
    if not first:
        return print(f"{address:#010x} does not compile with copies")
    best = current = first[0]
    begin, tried, since, seen = best[0], 0, 0, {start}
    stop = time.time() + seconds
    rng = s.rng
    with ThreadPoolExecutor(workers) as pool:
        while time.time() < stop and not best[1]:
            batches = []
            for _ in range(workers):
                batch = []
                for _ in range(200):
                    genes = list(current[2])
                    for k in rng.sample(range(len(genes)), min(len(genes), rng.choice([1, 1, 1, 2, 2, 3]))):
                        genes[k] = rng.choice([0, rng.randrange(len(s.pool[s.sites[k][1]]))] + [rng.randrange(len(s.pool[s.sites[k][1]]))] * 3)
                    if tuple(genes) not in seen:
                        seen.add(tuple(genes))
                        batch.append(tuple(genes))
                    if len(batch) == 12:
                        break
                if batch:
                    batches.append(batch)
            if not batches:
                break
            results = [r for out in pool.map(s.score, batches) for r in out]
            tried += sum(map(len, batches))
            if not results:
                continue
            top = min(results, key=lambda r: (r[0], rng.random()))
            slack = 2 if since > 25 else 0
            if top[0] <= current[0] + slack:
                current = top
            since = 0 if top[0] < best[0] else since + 1
            if (top[0], not top[1], sum(map(bool, top[2]))) < (best[0], not best[1], sum(map(bool, best[2]))):
                best = top
            if since > 80:
                current, since = best, 0
    # back to the source's own helper wherever that changes nothing
    genes = best[2]
    for k in [i for i, g in enumerate(genes) if g]:
        trial = genes[:k] + (0,) + genes[k + 1 :]
        r = s.score([trial])
        if r and r[0][0] <= best[0] and r[0][1] >= best[1]:
            genes = trial
    defs, body = s.text(genes)
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / f"{address:08x}.txt").write_text(f"{defs}\n{s.t.signature}\n{body}\n", encoding="utf-8")
    print(f"{address:#010x} {s.t.name[1]}: {begin} -> {best[0]}{' IDENTICAL' if best[1] else ''}  {tried} tried, {len(s.sites)} calls, changed: "
          + " ".join(f"{site[1]}_{g}" for site, g in zip(s.sites, genes) if g), flush=True)


def test():
    body = "{\n    p_r.x = p_a.y * p_b.z - p_a.z * p_b.y;\n    p_r.y = p_a.x;\n}"
    made = make_variants({"F": [("void", "Vector3& p_r, const Vector3& p_a, const Vector3& p_b", body)]}, random.Random(1))["F"]
    assert len(made) > 8 and made[0] == [body] and any("t1 -= p_a.z * p_b.y;" in v[0] for v in made)
    assert distance(["a", "jne 1", "b"], ["a", "jne 2", "c"]) == 1
    print("ok")


if __name__ == "__main__":
    if sys.argv[1:] == ["test"]:
        test()
    else:
        for arg in sys.argv[2:]:
            try:
                run(float(sys.argv[1]), int(arg, 16), int(os.environ.get("EVOLVE_WORKERS", 6)))
            except ValueError as error:  # no plain FUNCTION marker, e.g. a stub
                print(f"{arg}: skipped, {error}", flush=True)
