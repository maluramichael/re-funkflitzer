"""Table and settings of tools/affected.py for re-funkflitzer. The engine is a copy of re-playbook
templates/tools/affected.py; this file is the project's own. The links of RULES come from searching the tests for the
paths they open (tests/CMakeLists.txt hands them the paths as FUNK_* definitions)."""
from pathlib import Path

EVERYTHING = "*"

# The C++ of the engine and its programs, read for the include graph. src/ is the matching decompilation, built with
# Visual C++ 6.0 by tools/build_match.py and not part of the CMake project: RULES handle it.
SOURCES = r"(engine|app|launcher|setup|tests|third_party)/.+\.(cpp|c|h)$"
INCLUDE_DIRS = ("engine", "app", "launcher", "setup", "third_party/stb_vorbis", "")  # after the including file's folder
TESTS = r"tests/[^/]+\.cpp$"  # the test sources, each with its cases
# RE_TEST_CASE_(name, needs data, needs path) in test_reports.cpp; RE_TEST_NEEDS(name, path) of anvil.
CASE = r"^(?:RE_TEST|RE_TEST_DATA|RE_TEST_NEEDS|RE_TEST_CASE_)\((\w+)[,)]"
# Tests that start a program need all of its code: the game (FUNK_PROGRAM, Windows or SDL main), the launcher
# (FUNK_LAUNCHER, which starts the game), the setup (FUNK_SETUP, which carries game and launcher).
GAME_MAINS = ("app/main.cpp", "app/main_sdl.cpp")
STARTS = {
    r"tests/test_(film_sound|internal_menu|reports)\.cpp$": GAME_MAINS,
    r"tests/test_launcher\.cpp$": ("launcher/main.cpp", *GAME_MAINS),
    r"tests/test_setup\.cpp$": ("setup/setup.cpp", "launcher/main.cpp", *GAME_MAINS),
}
# report_no_original_content reads every file of the repository (inline assembly, files of the type of a game file).
SMOKE = (r"^report_no_original_content$",)
# Cases that share a file of a fixed name run one after another, never at the same time: the save folder of the
# internal menu tests (test_internal_menu.cpp Rig) and funkflitzer.log beside the built game, which these cases remove
# and read while the game they start writes it.
SERIAL = (r"^internal_menu_|^film_sound_of_the_real_program$|^report_start_failure_log$",)  # one pattern: one group
STARTED = ("tests/test_film_sound.cpp", "tests/test_internal_menu.cpp", "tests/test_reports.cpp",
           "tests/test_launcher.cpp", "tests/test_setup.cpp")  # the test sources that start a program of STARTS

# The normal build of the project, so --run finds what the work before it has built.
PROGRAM = {"win32": ".local/bin/funkflitzer_test.exe", "darwin": ".local/build-mac/tests/funkflitzer_test",
           "linux": ".local/build-linux/tests/funkflitzer_test"}
BUILD = {"win32": [["uv", "run", "--no-project", "python", "-I", "tools/build.py", "--no-test"]],
         "darwin": [["cmake", "-S", ".", "-B", ".local/build-mac", "-DCMAKE_BUILD_TYPE=Release"],
                    ["cmake", "--build", ".local/build-mac", "--target", "funkflitzer_test"]],
         "linux": [["cmake", "-S", ".", "-B", ".local/build-linux", "-DCMAKE_BUILD_TYPE=Release"],
                   ["cmake", "--build", ".local/build-linux", "--target", "funkflitzer_test"]]}
# --record, Windows only: a Release build of its own with a linker map, which tells what each case ran. The launcher
# has an output folder of its own (launcher/CMakeLists.txt); its map goes beside the test program, where the record
# looks for the maps, so the launcher the tests start is recorded too.
RECORD_DIR = ".local/build-record"
_ROOT = Path(__file__).resolve().parent.parent.as_posix()
RECORD_PROGRAM = f"{RECORD_DIR}/bin/Release/funkflitzer_test.exe"
RECORD_BUILD = [["cmake", "-S", ".", "-B", RECORD_DIR, "-G", "Visual Studio 17 2022", "-A", "Win32", "-T", "v141_xp",
                 "-DCMAKE_EXE_LINKER_FLAGS_RELEASE=/INCREMENTAL:NO /MAP /OPT:REF /OPT:NOICF",
                 f"-DCMAKE_RUNTIME_OUTPUT_DIRECTORY={_ROOT}/{RECORD_DIR}/bin"],
                ["cmake", "--build", RECORD_DIR, "--config", "Release", "--target", "funkflitzer_test", "--", "/nologo",
                 "/v:minimal", "/m:4", "/p:XPDeprecationWarning=false"],
                ["cmake", "-E", "copy", f"{RECORD_DIR}/app/Release/re-funkflitzer-launcher.map", f"{RECORD_DIR}/bin/Release/"]]
CACHE = {"win32": ".local/build/CMakeCache.txt", "darwin": ".local/build-mac/CMakeCache.txt",
         "linux": ".local/build-linux/CMakeCache.txt"}
GAME = ".local/game"  # in the main work tree, read only
GAME_FILE = "Data/frogpond.rbx"  # RE_TEST_DATA_FILE of tests/CMakeLists.txt
ENV = {"FUNKFLITZER_BACKGROUND": "1", "SDL_AUDIODRIVER": "dummy"}
CASE_TIMEOUT_S = 3600

# (pattern at the start of the path, tests, reason); the first match wins. Tests: EVERYTHING, or a tuple of test
# sources and patterns of case names. A C++ source also selects by the record or the include graph.
RULES = (
    (r"(docs|progress|data)/|[^/]+\.md$|\.github/|\.githooks/|\.clang-format$|\.clang-tidy(-befund)?$|"
     r"\.editorconfig$|\.gitignore$|\.re-allow$|\.recomp\.json$|\.sauber-basis\.json$|reccmp-project\.yml$|"
     r"pyproject\.toml$|uv\.lock$", (),
     "documentation, settings of the checks and tools, symbols of the matching decompilation"),
    (r"(.*/)?CMakeLists\.txt$|cmake/|\.gitattributes$", EVERYTHING, "build system"),
    (r"app/utf8\.manifest$", EVERYTHING, "manifest of the test program and the game (UTF-8 code page)"),
    (r"tools/(affected|affected_rules|build|machine|check_names)\.py$", EVERYTHING, "builds or runs the tests"),
    (r"tools/", (), "tool, its own tests are tools/test_*.py"),
    (r"src/", (r"^report_no_original_content$",),
     "the matching decompilation (tools/build_match.py), only the scan for original content reads it"),
    (r"engine/data/controls\.cpp$|engine/core/settings\.cpp$|app/main(_sdl)?\.cpp$",
     ("tests/test_launcher.cpp", "tests/test_film_sound.cpp"), "read as text by the test"),
    (r"(LICENSE|NOTICE)$", ("tests/test_setup.cpp",), "carried by the setup, which the test installs"),
    (r"launcher/art/[^/]+\.png$", ("tests/test_launcher.cpp",), "picture built into the launcher"),
    (r"launcher/art/", (), "makes the launcher pictures, the build reads the .png"),
    (r"(app|launcher)/[^/]+\.(rc|manifest)$|app/windows/|app/app_resource\.h$", STARTED,
     "resources of the Windows programs the tests start"),
    (r"app/macos/", (), "icon of the Mac app bundle (tools/make-app-mac.sh), no test reads it"),
    (r"engine/platform/view_ps\.hlsl$", (), "source of view_ps.h, compiled by hand with fxc; the build reads the .h"),
    (r"setup/portable-readme\.txt$", (r"^report_portable_zip$",), "goes into the portable zip of tools/build_setup.py"),
)
