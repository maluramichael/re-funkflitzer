#!/bin/sh
# Draws app/macos/funkflitzer.icns from app/macos/icon.svg (own drawing, no assets from the game).
# Needs rsvg-convert (brew install librsvg) and iconutil (macOS). The .icns is committed, so the app build
# does not depend on this tool.
#   tools/make-icon-mac.sh [docs/images/icon.png]
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
svg="$here/app/macos/icon.svg"
out="$here/app/macos/funkflitzer.icns"
work="$here/.tmp/funkflitzer.iconset"
mkdir -p "$work"
for s in 16 32 128 256 512; do
  rsvg-convert -w "$s" -h "$s" "$svg" -o "$work/icon_${s}x${s}.png"
  rsvg-convert -w $((s * 2)) -h $((s * 2)) "$svg" -o "$work/icon_${s}x${s}@2x.png"
done
iconutil -c icns "$work" -o "$out"
if [ "${1:-}" != "" ]; then rsvg-convert -w 512 -h 512 "$svg" -o "$1"; fi
echo "wrote $out"
