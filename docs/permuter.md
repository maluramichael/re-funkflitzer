# Permuter: searching for spellings automatically

`tools/permute.py` takes a function whose code is already close, rewrites it at random, compiles every variant with Visual C++ 6 and keeps what comes nearer to the original. It costs CPU time only.

```
uv run tools/permute.py <source> <address>          # one function, 1 minute
uv run tools/permute.py --open --rounds 3           # everything below 100 %, 1 minute each, 3 rounds
```

- The source file is not changed. The result is in `build/permute/<address>/match.cpp` (hit) or `best.cpp`.
- The ten best variants are kept in `top.json`, the next run continues from them.
- **A hit only counts after `tools/matching.py`.** The permuter blanks addresses and does not see wrong call targets.
- Make a hit readable by hand afterwards: names, and remove detours it does not need.
- Every run is under the memory limit of `tools/guard.py` and at idle priority.

## When it helps

It is good at register choice, stack slots and operand order, that is when the instructions are essentially right. It does not help with a wrong class layout, wrong types in headers, missing logic or strings at another place (`Binding::Parse`). It skips constructors and destructors. `--open` leaves out the 192 functions that were assembly in the original (`check.handwritten`), no C++ spelling gives their bytes.

## How it stays fast

- 250 variants go into one file (`Unpack_v0`, `Unpack_v1`, ...), methods as methods of derived classes.
- The text before the function, headers included, is precompiled (`/Yc`, `/Yu`).
- VC6 reports an unknown name only once per file. Invalid variants are therefore dropped beforehand by a check of our own (`well_scoped`).

## Measurement (12 December 2026, 22 processes, 1 minute, score, 0 = identical)

Two seeds each. "aimed" means crossing variants and rewriting the lines whose code is wrong.

| Function | Start | blind | aimed |
| --- | ---: | --- | --- |
| `LineTable::Create` (44 instructions) | 201 | 0 in 2 s, 0 in 2 s | 0 in 2 s, 0 in 2 s |
| `Unpack` (66) | 551 | 0 in 3 s, 0 in 3 s | 0 in 7 s, 0 in 5 s |
| `Bitmap::DrawTinted` (160) | 503 | 395, 445 | 495, 503 |
| `Bitmap::Draw` (215) | 1103 | 309, 295 | 255, 461 |
| `Bitmap::DrawMasked` (160) | 901 | 453, 453 | 411, 485 |
| `Surface::DrawRuns` (304) | 1943 | 1461, 1625 | 1535, 1595 |

Blind produces about twice as many variants per second and is mostly level or ahead, aimed had the best single run for two functions but gets stuck on `DrawTinted`. The default is therefore a mix on the same population (`--strategy mixed`). Two runs per cell are few, the mix is a precaution and not a measured winner.

## Against the other search tools

`tools/climb.py` answers targeted questions: you define the choices yourself (about 30 variants per second according to `codegen.md`). The permuter finds them itself (500 to 2,500 per second). `tools/evolve.py` is the genetic search with its own set of mutations; the permuter parses the code with tree-sitter and has different rewrites, so it is worth a run on functions where `evolve.py` is stuck.

## Found with it

- `Unpack`: the original has a check without effect between the assignments. It gives `size` its own stack slot instead of the one of `p_out`. The bytes do not tell which condition stood there.
- `LineTable::Create`: a zero in a variable of type `char`, `bool` or `short`, an `int` does not work. Whether the original looked like this is open.

## The trick database

`tools/tricks/rules.toml` holds rewrite rules of the compiler as data, `tools/tricks.py` applies them, `tools/learn.py` compiles each rule's test case and records what it does to the code (`tools/tricks/cl12.00.8168-effects.json` or `cl12.00.8168.json`).

```
uv run tools/learn.py rules                        # does every rule still do what it says?
uv run tools/learn.py effects                      # record the effect of each rule
uv run tools/learn.py explain <source> <address>   # which rules explain the difference of a function
```
