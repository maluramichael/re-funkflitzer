"""Parallel random hill climb over source choices: climb.py <spec.py> <seconds>.

The spec defines SOURCE (file), ADDRESS, DIMS (name -> number of options) and
gen(choice) -> function text including its "// FUNCTION:" line (helpers may precede it).
The best text is written to <spec>.best; apply with climb.py <spec.py> apply."""
import random, re, subprocess, sys, time, difflib, struct, os, runpy, json
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path("tools").resolve()))
import build_match as build, guard, variants  # noqa: E402

guard.limit()

spec = runpy.run_path(sys.argv[1])
source = Path(spec["SOURCE"]).resolve()
original = source.read_text(encoding="utf-8")
marker = f"// FUNCTION: RCRACERS {spec['ADDRESS']:#010x}"


def splice(body):
    start = original.index(marker)
    after = re.search(r"\n// (FUNCTION|STUB|GLOBAL):", original[start + 10:])
    end = start + 10 + after.start() if after else len(original)
    head = original[:start]
    for h in spec.get("STRIP", []):
        head = head.replace(h, "")
    return head + body + original[end:]


best_file = Path(sys.argv[1] + ".best")
if sys.argv[2] == "apply":
    source.write_text(splice(best_file.read_text(encoding="utf-8")), encoding="utf-8", newline="\n")
    raise SystemExit

name = re.search(r"(?:(\w+)::)?(\w+)\s*\(", original[original.index(marker) + len(marker):])
symbol = f"?{name[2]}@{name[1]}@@" if name[1] else f"?{name[2]}@@"
symbol = spec.get("SYMBOL", symbol)  # for overloaded names
# SIZE overrides funktionen.csv where Ghidra cut a function short at its jump table
theirs = variants.original_instructions(spec["ADDRESS"], spec.get("SIZE") or variants.function_size(spec["ADDRESS"]))
norm = lambda x: [re.sub(r"^(j\w+) .*", r"\1", i) for i in x]
theirs_n = norm(theirs)
work = Path(".local/analysis/b4/climb_" + Path(sys.argv[1]).stem).resolve()
work.mkdir(exist_ok=True)
build.BUILD.mkdir(exist_ok=True)
tc = build.TC
env = {**os.environ, "INCLUDE": str(tc / "INCLUDE"), "LIB": str(tc / "LIB"), "PATH": f"{tc / 'BIN'};{os.environ['PATH']}"}


def score(job):
    n, body = job
    d = work / str(n)
    d.mkdir(exist_ok=True)
    src = d / source.name
    src.write_text(splice(body), encoding="utf-8")
    done = subprocess.run([str(tc / "BIN/CL.EXE"), *build.cflags(src), f"/I{build.ROOT / 'src'}", "/Fov.obj", "/Fdv.pdb", str(src)],
                          cwd=d, env=env, capture_output=True, timeout=120)
    if done.returncode:
        return 0.0, False, done.stdout.decode("cp850", "replace")[-300:]
    for code, masked, symbols in variants.code_sections((d / "v.obj").read_bytes()):
        if any(symbol in s for _, s in symbols):
            patched = bytearray(code)
            for off in sorted(masked)[::4]:
                patched[off:off + 4] = struct.pack("<I", variants.IMAGE.start)
            ours = variants.instructions(bytes(patched))
            r = difflib.SequenceMatcher(None, theirs_n, norm(ours), autojunk=False).ratio()
            return r, ours == theirs, ""
    return 0.0, False, "no symbol"


dims = spec["DIMS"]
keys = list(dims)
rng = random.Random(int(sys.argv[3]) if len(sys.argv) > 3 else 1)
current = {k: 0 for k in keys}
state = best_file.with_suffix(".json")
if state.exists():
    current.update({k: v for k, v in json.loads(state.read_text()).items() if k in dims and v < dims[k]})
seen = set()
start = time.time()
best, hit, err = score((0, spec["gen"](current)))
print("start", f"{best:.2%}", err)
best_body = spec["gen"](current)
with ThreadPoolExecutor(12) as pool:
    while time.time() - start < float(sys.argv[2]) and not hit:
        batch = []
        tries = 0
        while len(batch) < 24 and tries < 2000:
            tries += 1
            c = dict(current)
            for k in rng.sample(keys, rng.choice([1, 1, 1, 2, 2, 3])):
                c[k] = rng.randrange(dims[k])
            body = spec["gen"](c)
            if body not in seen:
                seen.add(body)
                batch.append((c, body))
        if not batch:
            break
        results = list(pool.map(score, [(n, b) for n, (_, b) in enumerate(batch)]))
        for (c, body), (r, h, err) in zip(batch, results):
            # equal scores are accepted as well, that walks along plateaus
            if h or r >= best:
                if r > best:
                    print(f"{time.time() - start:5.0f}s {r:.2%}", {k: v for k, v in c.items() if v})
                best, hit, current, best_body = r, h, c, body
            if h:
                break
best_file.write_text(best_body, encoding="utf-8")
state.write_text(json.dumps(current))
print(f"best {best:.2%} identical={hit} tried={len(seen)}")
