# Contributing

You do not have to write code. Racing a track and telling us what is off is the most useful thing right now: [docs/testing.md](docs/testing.md). All documents are listed in [docs/README.md](docs/README.md).

**Play in your language.** We develop against the German version of the game. If you have another release, tell us what is wrong or missing, or fix it in a pull request.

**Screenshots always help**, in every issue and every pull request. Best are two of the same spot: the original and ours. A short clip is even better for movement.

## The one rule

The code you bring is your own. How you find out what the original does is up to you: play it, measure it, read the data files, take your own EXE apart in Ghidra or a decompiler. Then write it yourself, in your own words. Pasted decompiler output, also with nicer names, cannot be merged, and neither can game files, an original EXE or DLL, or assembly copied from them. This holds for the engine and for the matching code in `src/` alike.

## Before you start

- **Small fix:** just open a pull request.
- **Anything larger:** open an issue first and say what you plan. That saves you from building something that is already in progress.
- **Looking for something?** See the [open issues](https://github.com/maluramichael/re-funkflitzer/issues) and "What can be played" in [docs/testing.md](docs/testing.md).

## What matters to us

1. It behaves like the original. Improvements are welcome as an option, and the original behaviour stays available.
2. We can see how you know. "The turbo lasts 2 seconds, counted in the video at 4:10" can be checked, "feels better" cannot.
3. One topic per pull request. Three small ones are merged sooner than one large one.

## How to build and test

[docs/building.md](docs/building.md). Tests that need the game files skip themselves when you have none, and GitHub builds your change and runs the others. We run the tests with game data before merging.

A bug fix or a new behaviour comes with a test when it can be tested. Code follows `.clang-format`, code comments and commit messages are in English. `tools/sauber.py --gate` (on macOS and Linux with `--only text`) fails when a file has more findings of the clean code rules than `.sauber-basis.json` records, a new file has to have none.

## What we need in a pull request

- what changes, and why
- how the original does it, and where you know that from
- what you tested: track, language, system, version of the game
- screenshots before and after, or a clip, whenever something can be seen
- confirmation that you wrote the code yourself and no game files are in it

The template asks for these. If you do not know something, write that. We would rather help than guess.

## AI tools

Welcome. You are still the author: you have run it, you can explain it, and it is not decompiler output passed through. Tell us which parts you did not test.

## What happens then

GitHub builds your change and checks that no game files are in it. Then someone reads it, plays the spot and either merges it or says exactly what is missing. Your work is released under the [Apache License 2.0](LICENSE), and you get a place with your avatar in the README if you like.
