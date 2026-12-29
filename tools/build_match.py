"""Compile src/ with Visual C++ 6 and link build/RCRacers.exe + .pdb for reccmp.

Toolchain: .local/tc/sp3 (override with RCR_TC). Run: uv run tools/build_match.py
"""

import hashlib
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# .local is not in git: a worktree below .local/wt takes the one of the main checkout
LOCAL = next((p / ".local" for p in (ROOT, *ROOT.parents) if (p / ".local/tc").is_dir()), ROOT / ".local")
TC = Path(os.environ.get("RCR_TC", LOCAL / "tc/sp3"))
BUILD = ROOT / "build"
# CL writes its intermediate files to %TEMP%: parallel checkouts sharing it broke a run with C1083
(BUILD / "tmp").mkdir(parents=True, exist_ok=True)
os.environ["TMP"] = os.environ["TEMP"] = str(BUILD / "tmp")
# idle priority, no console window: builds must not disturb whoever uses the machine
QUIET = getattr(subprocess, "IDLE_PRIORITY_CLASS", 0) | getattr(subprocess, "CREATE_NO_WINDOW", 0)
ORIG = LOCAL / "orig/RCRacers.exe"

# /Gr: free functions take ecx/edx in the original. /GX: it has C++ EH frames.
CFLAGS = "/nologo /c /MT /W3 /GX /O2 /Gr /GR /Z7 /DWIN32 /DNDEBUG /D_WINDOWS".split()
# /fixed:no: with relocations in our EXE compare.py can tell constants from addresses
LDFLAGS = "/nologo /debug /fixed:no /incremental:no /opt:noref /opt:noicf /subsystem:windows /machine:IX86".split()
LIBS = "kernel32.lib user32.lib gdi32.lib winmm.lib advapi32.lib dinput.lib dxguid.lib ddraw.lib comdlg32.lib shell32.lib".split()

MANIFEST = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?><assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">'
    '<trustInfo xmlns="urn:schemas-microsoft-com:asm.v3"><security><requestedPrivileges>'
    '<requestedExecutionLevel level="asInvoker" uiAccess="false"/></requestedPrivileges></security></trustInfo></assembly>'
)


def add_manifests(folder):
    """The VC6 programs have no manifest, so Windows runs them under UAC file virtualisation, which leaks
    kernel memory (paged pool) with every start until the next reboot. A manifest next to each one ends that."""
    for exe in folder.glob("*.EXE"):
        manifest = exe.with_name(exe.name + ".manifest")
        if not manifest.exists():
            manifest.write_text(MANIFEST, encoding="utf-8")
            os.utime(exe)  # Windows keeps its old decision until the program's time stamp changes


add_manifests(TC / "BIN")


def run(cmd):
    env = dict(os.environ)
    env["PATH"] = f"{TC / 'BIN'};{env['PATH']}"
    env["INCLUDE"] = str(TC / "INCLUDE")
    env["LIB"] = str(TC / "LIB")
    done = subprocess.run(cmd, cwd=BUILD, env=env, capture_output=True, timeout=300, creationflags=QUIET)
    out = (done.stdout + done.stderr).decode("cp850", "replace")
    if done.returncode:
        sys.exit(out[-4000:])
    for line in out.splitlines():
        if ": warning " in line:
            print(line)


def cflags(src):
    """CFLAGS of one file. Parts of the original were built differently: a "// NO-EH" line drops /GX,
    a "// GF" line adds string pooling."""
    text = src.read_text(encoding="utf-8")
    flags = [f for f in CFLAGS if f != "/GX" or "\n// NO-EH" not in text]
    return flags + ["/GF"] if "\n// GF\n" in "\n" + text else flags


def first_address(src):
    """Lowest annotated address in a source file, files without one link last."""
    found = re.findall(r"// (?:FUNCTION|SYNTHETIC): RCRACERS (0x[0-9a-fA-F]+)", src.read_text(encoding="utf-8"))
    return min((int(a, 16) for a in found), default=0xFFFFFFFF), src.as_posix()


def main():
    BUILD.mkdir(exist_ok=True)
    # link in the original's order: reccmp pairs same-named initializers ($E1, $E3) by position
    sources = sorted((ROOT / "src").rglob("*.cpp"), key=first_address)
    headers = hashlib.sha1(b"".join(p.read_bytes() for p in sorted((ROOT / "src").rglob("*.h")))).hexdigest()

    def compile_one(src):
        cmd = [str(TC / "BIN/CL.EXE"), *cflags(src), f"/I{ROOT / 'src'}", f"/Fo{src.stem}.obj", str(src)]
        stamp = BUILD / f"{src.stem}.stamp"
        key = hashlib.sha1(repr((cmd, headers)).encode() + src.read_bytes()).hexdigest()
        if not (BUILD / f"{src.stem}.obj").exists() or not stamp.exists() or stamp.read_text() != key:
            stamp.unlink(missing_ok=True)
            run(cmd)
            stamp.write_text(key)

    with ThreadPoolExecutor(int(os.environ.get("RCR_JOBS", 8))) as pool:
        list(pool.map(compile_one, sources))
    objs = [f"{src.stem}.obj" for src in sources]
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
