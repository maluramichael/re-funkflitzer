"""Compile src/ with Visual C++ 6 and link build/RCRacers.exe + .pdb for reccmp.

Toolchain: .local/tc/sp3 (override with RCR_TC). Run: uv run tools/build.py
"""

import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TC = Path(os.environ.get("RCR_TC", ROOT / ".local/tc/sp3"))
BUILD = ROOT / "build"
# idle priority, no console window: builds must not disturb whoever uses the machine
QUIET = getattr(subprocess, "IDLE_PRIORITY_CLASS", 0) | getattr(subprocess, "CREATE_NO_WINDOW", 0)
ORIG = ROOT / ".local/orig/RCRacers.exe"

# /Gr: free functions take ecx/edx in the original. /GX: it has C++ EH frames.
CFLAGS = "/nologo /c /MT /W3 /GX /O2 /Gr /GR /Zi /DWIN32 /DNDEBUG /D_WINDOWS".split()
LDFLAGS = "/nologo /debug /incremental:no /opt:noref /opt:noicf /subsystem:windows /machine:IX86".split()
LIBS = "kernel32.lib user32.lib gdi32.lib winmm.lib advapi32.lib dinput.lib dxguid.lib ddraw.lib comdlg32.lib shell32.lib".split()


def run(cmd):
    env = dict(os.environ)
    env["PATH"] = f"{TC / 'BIN'};{env['PATH']}"
    env["INCLUDE"] = str(TC / "INCLUDE")
    env["LIB"] = str(TC / "LIB")
    done = subprocess.run(cmd, cwd=BUILD, env=env, capture_output=True, timeout=300, creationflags=QUIET)
    out = (done.stdout + done.stderr).decode("cp850", "replace")
    print("\n".join(l for l in out.splitlines() if l.strip()))
    if done.returncode:
        sys.exit(done.returncode)


def cflags(src):
    """CFLAGS of one file: a "// NO-EH" line drops /GX, parts of the original were built without it."""
    if "\n// NO-EH" in src.read_text(encoding="utf-8"):
        return [f for f in CFLAGS if f != "/GX"]
    return CFLAGS


def first_address(src):
    """Lowest annotated address in a source file, files without one link last."""
    found = re.findall(r"// (?:FUNCTION|SYNTHETIC): RCRACERS (0x[0-9a-fA-F]+)", src.read_text(encoding="utf-8"))
    return min((int(a, 16) for a in found), default=0xFFFFFFFF), src.as_posix()


def main():
    BUILD.mkdir(exist_ok=True)
    objs = []
    # link in the original's order: reccmp pairs same-named initializers ($E1, $E3) by position
    for src in sorted((ROOT / "src").rglob("*.cpp"), key=first_address):
        obj = src.stem + ".obj"
        run([str(TC / "BIN/CL.EXE"), *cflags(src), f"/I{ROOT / 'src'}", f"/Fo{obj}", str(src)])
        objs.append(obj)
    run([str(TC / "BIN/LINK.EXE"), *LDFLAGS, "/out:RCRacers.exe", "/pdb:RCRacers.pdb", *objs, *LIBS])
    (BUILD / "reccmp-build.yml").write_text(
        f"project: {ROOT.as_posix()}\n"
        "targets:\n  RCRACERS:\n    path: RCRacers.exe\n    pdb: RCRacers.pdb\n",
        encoding="utf-8",
    )
    user = ROOT / "reccmp-user.yml"
    if not user.exists():
        user.write_text(f"targets:\n  RCRACERS:\n    path: {ORIG.as_posix()}\n", encoding="utf-8")


if __name__ == "__main__":
    main()
