#!/bin/sh
# Builds "Funk Flitzer.app" from the macOS build (see CMakeLists.txt) and puts the SDL libraries inside.
#   tools/make-app-mac.sh [--install] [build-dir]
# Output: <build-dir>/Funk Flitzer.app, with --install also /Applications/Funk Flitzer.app.
# The game data is not part of the app (it is not ours): the program looks next to itself, in the current folder
# and then in ~/Games/funk-flitzer, so a double click works with the data in that folder.
# The app is signed ad hoc (no developer ID): the first start from another Mac needs right click, Open.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
install=0
if [ "${1:-}" = "--install" ]; then install=1; shift; fi
build=${1:-$here/.local/build-mac}
exe="$build/app/funkflitzer"
[ -x "$exe" ] || { echo "no program at $exe, build first: cmake -S . -B .local/build-mac && cmake --build .local/build-mac" >&2; exit 1; }
linked=$(otool -L "$exe" | awk '/libSDL2/ {print $1; exit}')
[ -n "$linked" ] || { echo "$exe does not link SDL2" >&2; exit 1; }
sdl2=$(realpath "$linked")
# sdl2-compat (Homebrew's SDL2) loads SDL3 next to itself at run time.
sdl3=$(realpath /opt/homebrew/lib/libSDL3.dylib 2>/dev/null || true)
[ -f "$sdl3" ] || { echo "libSDL3.dylib not found (brew install sdl3)" >&2; exit 1; }

app="$build/Funk Flitzer.app"
# Replace an old app (find -delete instead of rm -rf: the path is fixed above).
if [ -d "$app" ]; then find "$app" -delete; fi
mkdir -p "$app/Contents/MacOS" "$app/Contents/Frameworks" "$app/Contents/Resources"
cp "$exe" "$app/Contents/MacOS/funkflitzer"
cp "$sdl2" "$app/Contents/Frameworks/libSDL2-2.0.0.dylib"
cp "$sdl3" "$app/Contents/Frameworks/libSDL3.dylib"
cp "$here/app/macos/funkflitzer.icns" "$app/Contents/Resources/funkflitzer.icns"
version=$(git -C "$here" describe --tags --always 2>/dev/null || echo 0)
cat > "$app/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>CFBundleName</key><string>Funk Flitzer</string>
	<key>CFBundleDisplayName</key><string>Funk Flitzer</string>
	<key>CFBundleIdentifier</key><string>de.malura.funkflitzer</string>
	<key>CFBundleExecutable</key><string>funkflitzer</string>
	<key>CFBundleIconFile</key><string>funkflitzer</string>
	<key>CFBundlePackageType</key><string>APPL</string>
	<key>CFBundleVersion</key><string>$version</string>
	<key>CFBundleShortVersionString</key><string>$version</string>
	<key>LSMinimumSystemVersion</key><string>11.0</string>
	<key>LSApplicationCategoryType</key><string>public.app-category.racing-games</string>
	<key>NSHighResolutionCapable</key><true/>
	<key>NSSupportsAutomaticGraphicsSwitching</key><true/>
</dict>
</plist>
PLIST

# The libraries are found through @rpath (the exe) and @loader_path (SDL2 finds SDL3 beside itself).
install_name_tool -id "@rpath/libSDL2-2.0.0.dylib" "$app/Contents/Frameworks/libSDL2-2.0.0.dylib"
install_name_tool -id "@rpath/libSDL3.dylib" "$app/Contents/Frameworks/libSDL3.dylib"
install_name_tool -change "$linked" "@rpath/libSDL2-2.0.0.dylib" "$app/Contents/MacOS/funkflitzer"
# The build leaves rpaths into Homebrew in the exe, they would win over the copies in the app: drop all of them.
for rp in $(otool -l "$app/Contents/MacOS/funkflitzer" | awk '/LC_RPATH/ {f=1} f && /path / {print $2; f=0}'); do
  install_name_tool -delete_rpath "$rp" "$app/Contents/MacOS/funkflitzer"
done
install_name_tool -add_rpath "@executable_path/../Frameworks" "$app/Contents/MacOS/funkflitzer"
# Nothing may still point into /opt/homebrew (the rpath of SDL2 points there only as a search path for SDL3).
if otool -L "$app/Contents/MacOS/funkflitzer" "$app/Contents/Frameworks/"*.dylib | grep -q /opt/homebrew; then
  echo "a library still points into /opt/homebrew:" >&2
  otool -L "$app/Contents/MacOS/funkflitzer" "$app/Contents/Frameworks/"*.dylib | grep /opt/homebrew >&2
  exit 1
fi
# install_name_tool invalidates the signature, arm64 needs at least an ad hoc one.
codesign --force --sign - "$app/Contents/Frameworks/libSDL2-2.0.0.dylib" "$app/Contents/Frameworks/libSDL3.dylib"
codesign --force --sign - "$app/Contents/MacOS/funkflitzer"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
echo "built $app"

if [ "$install" = 1 ]; then
  target="/Applications/Funk Flitzer.app"
  if [ -d "$target" ]; then find "$target" -delete; fi
  cp -R "$app" "$target"
  touch "$target"
  echo "installed $target"
fi
