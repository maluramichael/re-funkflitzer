"""Build and compare our own functions (everything annotated in src/, not the CRT).

uv run tools/matching.py                    build, totals and what changed since the last run
uv run tools/matching.py --all              one line per annotated function
uv run tools/matching.py 0x43c600 [lines]   build, instruction diff of that function (default 80 lines)
"""

import json
import logging
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_match as build  # noqa: E402

ROOT = build.ROOT


def handwritten(address):
    """192 drawing and sound routines were assembly in the original: no C++ spelling gives their bytes, so the
    searches leave them out. tools/gen_asm.py writes them back as __asm."""
    return 0x4418CB <= address <= 0x447FB5 or address in (0x4414D0, 0x4415F3, 0x44176C, 0x441838, 0x44B5B0, 0x454040)


def annotated():
    found = {}
    for src in (ROOT / "src").rglob("*.cpp"):
        for address in re.findall(r"// (?:FUNCTION|SYNTHETIC): RCRACERS (0x[0-9a-fA-F]+)", src.read_text(encoding="utf-8")):
            found[int(address, 16)] = src.relative_to(ROOT).as_posix()
    return found


def load():
    import compare
    from reccmp.project.detect import RecCmpProject

    logging.disable(logging.ERROR)  # "Ambiguous match" and friends, tens of KB per run
    return compare.load(RecCmpProject.from_directory(build.BUILD).get("RCRACERS"))


def main():
    import guard

    guard.limit()  # parallel builds, hard memory limit like every other tool here
    build.main()
    if len(sys.argv) > 1 and sys.argv[1].startswith("0x"):
        from reccmp.report.diff import raw_diff_to_udiff

        match = load().compare_address(int(sys.argv[1], 16))
        if match is None:
            sys.exit("no match at that address")
        limit = int(sys.argv[2]) if len(sys.argv) > 2 else 80
        lines = []
        for _, groups in raw_diff_to_udiff(match.rdiff, grouped=True) or []:
            for group in groups:
                if "both" in group:
                    lines += [f"  {entry[1]}" for entry in group["both"]]
                else:
                    lines += [f"- {entry[1]}" for entry in group["orig"]]
                    lines += [f"+ {entry[1].split(' \t(')[0]}" for entry in group["recomp"]]
        print("\n".join(lines[:limit]))
        if len(lines) > limit:
            print(f"... {len(lines) - limit} more lines")
        print(f"{match.name} {match.accuracy:.2%}{' (effective)' if match.is_effective_match else ''}")
        return

    from reccmp.report import serialize_reccmp_report

    report = build.BUILD / "report.json"
    before = {}
    if report.exists():
        before = {int(e["address"], 16): e["matching"] for e in json.loads(report.read_text(encoding="utf-8"))["data"]}
    report.write_text(serialize_reccmp_report(load().to_report("RCRacers.exe"), diff_included=False), encoding="utf-8")
    data = {int(e["address"], 16): e for e in json.loads(report.read_text(encoding="utf-8"))["data"]}
    exact = up = 0
    sources = annotated()
    for address, src in sorted(sources.items()):
        entry = data.get(address)
        match = entry["matching"] if entry else 0.0
        exact += match == 1.0
        up += match == 1.0 and before.get(address, 0) != 1.0
        worse = match < before.get(address, 0) - 1e-9
        if "--all" in sys.argv or worse or entry is None:
            note = " (effective)" if entry and entry.get("effective") else ""
            was = f"  WORSE, was {before[address]:.2%}" if worse else ""
            print(f"{address:#010x}  {match:7.2%}{note}  {entry['name'] if entry else 'missing'}  {src}{was}")
    print(f"{exact} of {len(sources)} at 100%, {up} newly")


if __name__ == "__main__":
    main()
