# re-funkflitzer

Overview and build: `README.md`. How the engine and the matching decompilation fit together: `docs/architecture.md`.

## Original: the Ghidra repository

The analysis of the original lives in its own private repository `re-funkflitzer-ghidra`, cloned next to this one. It is not part of this repository and its address is not written here.

- Before guessing how the original behaves, look it up there: `uv run tools/ghidra.py find <0xaddress|name>` (after `uv run tools/ghidra.py sync`).
- Write what you find out back at once (`tools/ghidra.py name` / `comment`, structs in `types/`, mark guesses with `assumption:`), then add a summary with the address to `docs/` here.
- Never in this repository: Ghidra projects or archives (`*.gpr`, `*.rep`, `*.gar`), decompiled code, original game files.
