#!/bin/sh
# Format and lint of our own C++ code on macOS and Linux, the counterpart of "check.py --only format,tidy" for the
# pre-push hook:
#   sh tools/check.sh          clang-format over all files, clang-tidy over the changed .cpp
#   sh tools/check.sh --all    clang-tidy over all .cpp of the build
#   sh tools/check.sh --fix    formats all files
# Folders, extensions and exceptions are the settings at the top of tools/check.py, one source for both.
# Only Windows and GitHub check: tests with AddressSanitizer, leaks, 32 bit, and the files that only the Windows build
# compiles. CHECK_JOBS: clang-tidy processes at once.
# From re-playbook/templates/tools/check.sh, without its build and its tests.
set -eu
cd "$(dirname "$0")/.."
BUILD=.local/build-check/posix
JOBS=${CHECK_JOBS:-6}

# Wheels from PyPI (github.com/ssciwr). clang-format in the version of Visual Studio 2022 on GitHub: another one can
# format differently. clang-tidy 19.1.5 has no wheel, 19.1.0.1 is the newest 19.x.
FORMAT="uvx --from clang-format==19.1.5 clang-format"
TIDY="uvx --from clang-tidy==19.1.0.1 clang-tidy"
# Off here, GitHub has them all. They depend on the platform and gave false alarms on the Mac: 64 bit (Padding,
# misplaced-widening-cast), libc++ (NewDeleteLeaks with unique_ptr and function, Stream with a FILE in a unique_ptr),
# Apple's headers
# (NullPassedToNonnull, any function called random), stand-ins for MSVC functions such as _wfopen
# (reserved-identifier).
TIDY_OFF="-clang-analyzer-optin.performance.Padding,-bugprone-misplaced-widening-cast"
TIDY_OFF="$TIDY_OFF,-clang-analyzer-cplusplus.NewDeleteLeaks,-clang-analyzer-unix.Stream"
TIDY_OFF="$TIDY_OFF,-clang-analyzer-nullability.NullPassedToNonnull,-clang-analyzer-security.insecureAPI.rand"
TIDY_OFF="$TIDY_OFF,-bugprone-reserved-identifier"

fail() { echo "check.sh: $1" >&2; exit 1; }
setting() { sed -n "s/^$1 = \"\\([^\"]*\\)\".*/\\1/p" tools/check.py; }
folders=$(setting FOLDERS)
extensions=$(setting EXTENSIONS)
if [ -z "$folders" ] || [ -z "$extensions" ]; then fail "FOLDERS or EXTENSIONS missing in tools/check.py"; fi
all=0
fix=0
case "${1:-}" in
  '') ;;
  --all) all=1 ;;
  --fix) fix=1 ;;
  *) fail "unknown option $1 (--all, --fix)" ;;
esac

sources=$(git ls-files --cached --others --exclude-standard | grep -E "^($folders)/.*\\.($extensions)\$" |
  while read -r f; do if [ -f "$f" ]; then printf '%s\n' "$f"; fi; done)
[ -n "$sources" ] || fail "no source files under $folders"
format() { printf '%s\n' "$sources" | tr '\n' '\0' | xargs -0 $FORMAT "$@"; }

if [ $fix = 1 ]; then
  format -i
  format -i  # trailing comments only settle in the second pass, as in check.py
  exit 0
fi

echo "== check: format"
format --dry-run --Werror || fail "format differs, run: sh tools/check.sh --fix"

# The files changed since origin/master, like check.py. Not since @{push}: that is the card's branch, after a rebase far behind.
# Pure format commits (.git-blame-ignore-revs) do not count.
changed_files() {
  from=$(git merge-base HEAD origin/master 2>/dev/null) || from=$(git merge-base HEAD '@{push}' 2>/dev/null) || from=""
  if [ $all = 1 ] || [ -z "$from" ]; then printf '%s\n' "$sources"; return; fi
  for commit in $(git rev-list "$from..HEAD"); do
    if [ -f .git-blame-ignore-revs ] && grep -q "^$commit" .git-blame-ignore-revs; then continue; fi
    git diff-tree --no-commit-id --name-only -r --diff-filter=ACMR "$commit"
  done
  git diff --name-only --diff-filter=ACMR HEAD
  git ls-files --others --exclude-standard
}

echo "== check: tidy"
skip=$(setting TIDY_SKIP)
files=$(changed_files | sort -u | grep -E '\.(c|cpp)$' | grep -vE "${skip:-^$}" |
  while read -r f; do if printf '%s\n' "$sources" | grep -qxF "$f"; then printf '%s\n' "$f"; fi; done)
if [ -z "$files" ]; then
  echo "no changed .cpp"
  exit 0
fi

# Only configured, not built: clang-tidy needs the compiler flags of each file, no generated headers.
mkdir -p "$BUILD"
cmake -S . -B "$BUILD" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_EXPORT_COMPILE_COMMANDS=ON > "$BUILD/cmake.log" 2>&1 ||
  { tail -n 30 "$BUILD/cmake.log" >&2; fail "cmake failed (docs/building.md)"; }
root=$(pwd -P)
files=$(printf '%s\n' "$files" |
  while read -r f; do
    if grep -qF "\"file\": \"$root/$f\"" "$BUILD/compile_commands.json"; then
      printf '%s\n' "$f"
    else
      echo "not in the build of this system, checked on GitHub only: $f" >&2
    fi
  done)
if [ -z "$files" ]; then exit 0; fi

# Without output a clang-tidy that does not start would look like clean code.
$TIDY --version > /dev/null || fail "clang-tidy does not start: $TIDY --version"
sdk=""
if [ "$(uname -s)" = Darwin ]; then sdk="--extra-arg=-isysroot$(xcrun --show-sdk-path)"; fi  # the wheel does not know it
echo "$(printf '%s\n' "$files" | wc -l | tr -d ' ') files"
if ! printf '%s\n' "$files" | tr '\n' '\0' |
  nice xargs -0 -n 1 -P "$JOBS" $TIDY -p "$BUILD" --quiet "--checks=$TIDY_OFF" ${sdk:+"$sdk"} > "$BUILD/tidy.log" 2>&1; then
  grep -vE '^[0-9]+ warnings? |^Suppressed|^Use -' "$BUILD/tidy.log" >&2
  fail "clang-tidy has findings"
fi
echo "check: all good (format, tidy)"
