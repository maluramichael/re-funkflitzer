"""Build and compare our own functions (everything annotated in src/, not the CRT).

uv run tools/check.py            build, one line per annotated function
uv run tools/check.py 0x43c600   build, instruction diff for that function
"""

import json
import re
import subprocess
import sys
from pathlib import Path

# idle priority only: CREATE_NO_WINDOW here would swallow the output of the children
QUIET = getattr(subprocess, "IDLE_PRIORITY_CLASS", 0)

ROOT = Path(__file__).resolve().parent.parent
RECCMP = [str(ROOT / ".venv/Scripts/reccmp-reccmp.exe"), "--target", "RCRACERS"]


def annotated():
    found = {}
    for src in (ROOT / "src").rglob("*.cpp"):
        for address in re.findall(r"// (?:FUNCTION|SYNTHETIC): RCRACERS (0x[0-9a-fA-F]+)", src.read_text(encoding="utf-8")):
            found[int(address, 16)] = src.relative_to(ROOT).as_posix()
    return found


def main():
    subprocess.run([sys.executable, str(ROOT / "tools/build.py")], check=True, capture_output=False, creationflags=QUIET)
    if len(sys.argv) > 1:
        subprocess.run([*RECCMP, "--verbose", sys.argv[1]], cwd=ROOT / "build", check=True, timeout=300, creationflags=QUIET)
        return
    report = ROOT / "build/report.json"
    subprocess.run(
        [*RECCMP, "--json", report.name, "--silent"], cwd=ROOT / "build", check=True, timeout=300, creationflags=QUIET
    )
    data = {int(e["address"], 16): e for e in json.loads(report.read_text(encoding="utf-8"))["data"]}
    exact = 0
    for address, src in sorted(annotated().items()):
        entry = data.get(address)
        if entry is None:
            print(f"{address:#010x}  missing  {src}")
            continue
        exact += entry["matching"] == 1.0
        note = " (effective)" if entry.get("effective") else ""
        print(f"{address:#010x}  {entry['matching']:7.2%}{note}  {entry['name']}  {src}")
    print(f"{exact} of {len(annotated())} at 100%")


if __name__ == "__main__":
    main()
