# /// script
# requires-python = ">=3.12"
# dependencies = ["capstone", "tree-sitter==0.27.0", "tree-sitter-cpp==0.23.4"]
# ///
"""Measure what a spelling does to the code, with the project's own compiler.

uv run tools/learn.py rules     compile the test of every rule both ways -> tricks/<compiler>.json
uv run tools/learn.py effects   apply every rewrite to the functions that already match and count which
                                instructions come and go -> tricks/<compiler>-effects.json, read by permute.py
uv run tools/learn.py explain <src file> <address>    where a function differs, and what has caused that before
"""

import argparse
import collections
import difflib
import json
import multiprocessing as mp
import random
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import guard  # noqa: E402
import permute as p  # noqa: E402
import tricks  # noqa: E402


def compiler():
    """cl 12.00.8168 -> cl12.00.8168"""
    said = subprocess.run([str(p.build.TC / "BIN/CL.EXE")], capture_output=True).stderr.decode("cp850", "replace")
    return "cl" + re.search(r"(\d+\.\d+\.\d+)", said)[1]


def hunks(old, new):
    """Changed instructions without registers, and the same with registers when nothing else differs."""
    minus, plus = [], []
    for a, b in ((old, new), ([p.shape(i) for i in old], [p.shape(i) for i in new])):
        minus, plus = [], []
        for tag, i0, i1, j0, j1 in difflib.SequenceMatcher(None, b, a, autojunk=False).get_opcodes():
            if tag != "equal":
                minus += b[i0:i1]
                plus += a[j0:j1]
        yield plus, minus


def check_rules():
    out = {}
    for rule in tricks.load():
        test = rule.entry["test"]
        split = [n for n in p.PARSER.parse(test.encode()).root_node.named_children if n.type == "function_definition"][-1].start_byte
        prefix, function = test[:split] + "\n", test[split:] + "\n"
        if rule.name.endswith("<"):  # the backwards direction starts from what the forward one produced
            function = out.get(rule.entry["id"], {}).get("text")
            if not function:
                continue
        s = p.Source(function, p.declared_types(re.sub(r"[;{}]", r"\g<0>\n", test)))
        record = out.setdefault(rule.entry["id"], {}) if not rule.name.endswith("<") else out[rule.entry["id"]]
        new = None
        for seed in range(12):
            try:
                new = rule(s, s.functions[-1], random.Random(seed))
            except (ValueError, AttributeError, IndexError) as error:
                record["error"] = repr(error)
            if new:
                break
        if not new:
            print(f"{rule.name:36} does not apply")
            record["state"] = "does not apply"
            continue
        if rule.name.endswith("<"):
            continue
        batch = p.Batch(prefix, function, p.build.BUILD / "permute/rules")
        done = batch.compile([function, new])
        if len(done) < 2:
            print(f"{rule.name:36} does not compile: {' '.join(new.split())}\n   {getattr(batch, 'last_error', '')[:300]}")
            record["state"] = "does not compile"
            continue
        old, after = (p.instructions(done[n]) for n in (0, 1))
        whole, rough = hunks(old, after)
        kind = "same code" if old == after else "registers" if not rough[0] and not rough[1] else "code"
        minus, plus = whole if kind == "registers" else rough
        record.update(state=kind, text=new, minus=minus, plus=plus)
        print(f"{rule.name:36} {kind:10} {len(minus):2} -> {len(plus):2}  {'; '.join(minus)[:60]}  =>  {'; '.join(plus)[:70]}")
    for record in out.values():
        record.pop("text", None)
    (tricks.FOLDER / f"{compiler()}.json").write_text(json.dumps(out, indent=1), encoding="utf-8", newline="\n")


def explain(path, address):
    """Where our code differs and which spellings have caused such differences before."""
    prefix, function = p.split_source(path, address)
    target = p.original(address)
    batch = p.Batch(prefix, function, p.build.BUILD / "permute/explain")
    done = batch.compile([function])
    if 0 not in done:
        raise SystemExit(getattr(batch, "last_error", "does not compile"))
    ours = p.instructions(done[0])
    print(f"{address:#010x}: {p.Scorer(target)(ours)} points, {len(target)} instructions (0 = identical)\n")
    for line in list(difflib.unified_diff(ours, target, "ours", "original", lineterm="", n=2))[2:80]:
        print("  " + line)
    wanted = p.differences(ours, target)
    rules = {r.name: r for r in tricks.load()}
    measured = json.loads((tricks.FOLDER / f"{compiler()}.json").read_text(encoding="utf-8"))
    print("\nRules whose measured effect fits:")
    rated = []
    for name, rule in rules.items():
        m = measured.get(rule.entry["id"], {})
        if m.get("state") == "code" and tricks.places(rule.old, p.Source(function, {}).functions[-1]):
            sides = (m["minus"], m["plus"])[:: -1 if name.endswith("<") else 1]
            effect = {f"- {x}" for x in sides[0]} | {f"+ {x}" for x in sides[1]}
            found = {t.replace("~", "-") for t in wanted} | {t.replace("~", "+") for t in wanted}
            rated.append((len(effect & found) / len(effect), name, rule))
    if not any(share for share, *_ in rated):
        print("  none")
    for share, name, rule in sorted(rated, key=lambda r: (-r[0], r[1]))[:8]:
        if share:
            print(f"  {share:4.0%}  {name}\n        {rule.old.text}\n     -> {' '.join([rule.top, rule.before, rule.new.text]).strip()}")
    effects = tricks.FOLDER / f"{compiler()}-effects.json"
    if effects.exists():
        rewrites = p.MUTATIONS + p.TRICKS
        rated = [(w / base, p.rewrite_name(r)) for (r, w), (_, base) in zip(p.Effects(effects, rewrites).weights("\n".join(ours), "\n".join(target)), rewrites)]
        print("\nRewrites of the permuter that caused such differences in solved functions (1 = average):")
        print("  " + ", ".join(f"{name} {share:.1f}" for share, name in sorted(rated, reverse=True)[:10]))


def effects_of(job):
    """One solved function: apply each rewrite alone, several times, and count the differences."""
    path, address, tries, folder = job
    prefix, function = p.split_source(path, address)
    target, types, rng = p.original(address), p.known_types(), random.Random(address)
    try:
        batch = p.Batch(prefix, function, p.build.BUILD / "permute" / folder / str(mp.current_process()._identity[0]))
        first = batch.compile([function])
    except SystemExit:
        return None
    if 0 not in first or p.instructions(first[0]) != target:
        return None
    rewrites, made, seen = p.MUTATIONS + p.TRICKS, [], {function}
    for rewrite, _ in rewrites:
        for _ in range(tries):
            text = p.mutate(function, types, rng, 1, [(rewrite, 1)])
            if text and text not in seen:
                seen.add(text)
                made.append((p.rewrite_name(rewrite), text))
    out = {p.rewrite_name(r): [0, 0, collections.Counter()] for r, _ in rewrites}
    for start in range(0, len(made), 250):
        part = made[start : start + 250]
        codes = batch.compile([text for _, text in part])
        for n, (name, _) in enumerate(part):
            out[name][0] += 1
            if n in codes and (listing := p.instructions(codes[n])) != target:
                out[name][1] += 1
                out[name][2].update(p.differences(target, listing))
    return address, out


def learn_effects(leave_out, tries, jobs, target_file):
    todo = []
    for path in (p.ROOT / "src").rglob("*.cpp"):
        for m in re.finditer(r"// FUNCTION: \w+ (0x[0-9a-fA-F]+)\n", path.read_text(encoding="utf-8")):
            if int(m[1], 16) not in leave_out:
                todo.append((path, int(m[1], 16), tries, "effects"))
    total, used = {}, 0
    with mp.Pool(jobs) as pool:
        for result in pool.imap_unordered(effects_of, todo):
            if result:
                used += 1
                for name, (tried, changed, tokens) in result[1].items():
                    sums = total.setdefault(name, [0, 0, collections.Counter()])
                    sums[0] += tried
                    sums[1] += changed
                    sums[2].update(tokens)
    rows = {}
    for name, (tried, changed, tokens) in sorted(total.items()):
        rows[name] = {"tried": tried, "changed": changed, "tokens": {t: c for t, c in tokens.most_common(150) if c > 1}}
    target_file.write_text(json.dumps({"compiler": compiler(), "functions": used, "rewrites": rows}, indent=1), encoding="utf-8", newline="\n")
    for name, row in sorted(rows.items(), key=lambda r: -r[1]["changed"]):
        print(f"{name:36} {row['tried']:6} variants {row['changed']:6} with other code   {', '.join(list(row['tokens'])[:4])}")
    print(f"{used} of {len(todo)} functions, written to {target_file.name}")


def main():
    guard.limit()
    a = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    a.add_argument("what", choices=["rules", "effects", "explain"])
    a.add_argument("source", nargs="?", type=Path)
    a.add_argument("address", nargs="?", type=lambda x: int(x, 16))
    a.add_argument("--tries", type=int, default=40, help="attempts per rewrite and function")
    a.add_argument("--jobs", type=int, default=22)
    a.add_argument("--leave-out", nargs="*", default=[], help="addresses that must not teach anything (for tests)")
    a.add_argument("--out", type=Path, help="other file than tricks/<compiler>-effects.json")
    a = a.parse_args()
    if a.what == "rules":
        check_rules()
    elif a.what == "explain":
        explain(a.source.resolve(), a.address)
    else:
        out = a.out or tricks.FOLDER / f"{compiler()}-effects.json"
        learn_effects({int(x, 16) for x in a.leave_out}, a.tries, a.jobs, out)


if __name__ == "__main__":
    main()
