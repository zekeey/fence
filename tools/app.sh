#!/bin/bash
# Pack the game into outputs/Misura.app (or outputs/NAME.app, given a NAME, to
# keep two of them side by side), for this Mac: the Godot engine found
# here, the game, and the simulation library, signed for local use only.
# (A smaller app for others needs Godot's export templates and a Developer ID.)
set -euo pipefail
cd "$(dirname "$0")/.."
ENGINE="${GODOT_APP:-}"
for g in "$HOME/Library/Application Support/Steam/steamapps/common/Godot Engine/Godot.app" /Applications/Godot.app; do
  [ -n "$ENGINE" ] || { [ -d "$g" ] && ENGINE="$g"; }
done
[ -d "$ENGINE" ] || { echo "Godot 4.7 or later was not found; set GODOT_APP to its .app"; exit 1; }
tools/bridge.sh
"$ENGINE/Contents/MacOS/Godot" --headless --path game --import >/dev/null 2>&1 || true
# (Out of style or over budget it is not packed; SKIP_ART=1 packs it all the same.)
[ -n "${SKIP_ART:-}" ] || GODOT="$ENGINE/Contents/MacOS/Godot" tools/art.sh || { echo "Not packed. SKIP_ART=1 tools/app.sh packs it all the same."; exit 1; }
NAME="${1:-Misura}"
case "$NAME" in *[!A-Za-z0-9\ -]*) echo "The name may have letters, digits, spaces and dashes"; exit 1;; esac
ID=studio.misura.rebuild
[ "$NAME" = Misura ] || ID="$ID.$(echo "$NAME" | tr "A-Z " "a-z-")"
APP="outputs/$NAME.app"
NEW=$(mktemp -d "${TMPDIR:-/tmp}/misura.XXXXXX")/Misura.app
mkdir -p outputs "$NEW/Contents/MacOS" "$NEW/Contents/Resources"
cp "$ENGINE/Contents/MacOS/Godot" "$NEW/Contents/MacOS/Engine"
cp -R game "$NEW/Contents/Resources/game"
cat > "$NEW/Contents/MacOS/Misura" <<'RUN'
#!/bin/bash
HERE="$(cd "$(dirname "$0")" && pwd)"
exec "$HERE/Engine" --path "$HERE/../Resources/game" "$@"
RUN
chmod +x "$NEW/Contents/MacOS/Misura"
ICONS=$(dirname "$NEW")/icon.iconset
mkdir -p "$ICONS"
if qlmanage -t -s 1024 -o "$ICONS" game/art/icon.svg >/dev/null 2>&1; then
  for s in 16 32 128 256 512; do
    sips -z $s $s "$ICONS/icon.svg.png" --out "$ICONS/icon_${s}x${s}.png" >/dev/null
    sips -z $((s*2)) $((s*2)) "$ICONS/icon.svg.png" --out "$ICONS/icon_${s}x${s}@2x.png" >/dev/null
  done
  mv "$ICONS/icon.svg.png" "$(dirname "$NEW")/"
  iconutil -c icns "$ICONS" -o "$NEW/Contents/Resources/Misura.icns" || true
fi
VERSION=$(sed -n 's/^config\/version="\(.*\)"/\1/p' game/project.godot)
cat > "$NEW/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>Misura</string>
<key>CFBundleIdentifier</key><string>$ID</string>
<key>CFBundleName</key><string>$NAME</string>
<key>CFBundleIconFile</key><string>Misura</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>$VERSION</string>
<key>CFBundleVersion</key><string>$VERSION</string>
<key>LSMinimumSystemVersion</key><string>12.0</string>
<key>LSApplicationCategoryType</key><string>public.app-category.games</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
codesign --force -s - "$NEW/Contents/Resources/game/bin/libmisura.dylib"
codesign --force -s - "$NEW/Contents/MacOS/Engine"
codesign --force -s - "$NEW"
# The app made before, by this script, makes way for the new one.
if [ -d "$APP" ]; then mv "$APP" "$(dirname "$NEW")/before.app"; fi
mv "$NEW" "$APP"
echo "$APP is ready ($(du -sh "$APP" | cut -f1))"
