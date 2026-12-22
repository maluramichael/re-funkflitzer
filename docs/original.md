# Looking up the original

The analysis of `RCRacers.exe` is kept in a private Ghidra repository, `re-funkflitzer-ghidra`, cloned next to this one. It holds the original program, so it is not published.

It has the names, prototypes, structs and global types of the reconstruction in `src/`, and on each function a comment with the source file that rebuilds it, how close the bytes match and where the engine refers to it. In that folder:

```
uv run tools/ghidra.py sync
uv run tools/ghidra.py find PlayEffect        # or an address: 0x0040caa0
uv run tools/ghidra.py name 0x0040caa0 PlayEffect
uv run tools/ghidra.py comment 0x0040caa0 "what was found, or assumption: ..."
```

A `find` prints callers, callees, disassembly and decompiled code. New findings go back there, with a summary and the address here in `docs/`.

`tools/ghidra/ExportFunctions.java` writes the function list and the decompiled functions that `tools/seed.py` and `tools/tables.py` read; how to run it is in its header.
