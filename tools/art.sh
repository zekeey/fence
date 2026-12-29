#!/bin/bash
# Whether everything that is drawn keeps to its budget of triangles and to the style of the game
# (docs/ART_STYLE.md). Needs Godot 4.7: from GODOT, the path, or where tools/app.sh looks. Opens no window.
set -uo pipefail
cd "$(dirname "$0")/.."
ENGINE="${GODOT:-$(command -v godot || true)}"
for g in "$HOME/Library/Application Support/Steam/steamapps/common/Godot Engine/Godot.app" /Applications/Godot.app; do
  [ -n "$ENGINE" ] || { [ -d "$g" ] && ENGINE="$g/Contents/MacOS/Godot"; }
done
[ -n "$ENGINE" ] || { echo "Godot 4.7 or later was not found; set GODOT to its program"; exit 1; }
tools/bridge.sh || exit 1
"$ENGINE" --headless --path game --import >/dev/null 2>&1 || true
# (It ends of itself; if it cannot even begin, after so many frames.)
said=$("$ENGINE" --headless --audio-driver Dummy --quit-after 3000 --path game -- --qa art /tmp 2>&1)
echo "$said" | grep -E '^(kind|all|fighter|sculpted|weapon|dressing|innards|prop|place|effect|FAIL|[0-9]+ FAILED)|SCRIPT ERROR|SHADER ERROR'
if echo "$said" | grep -qE 'SCRIPT ERROR|SHADER ERROR'; then echo "THE CHECK ITSELF WENT WRONG"; exit 1; fi
echo "$said" | grep -q '^all in style and within budget$' || { echo "NOT IN STYLE"; exit 1; }
