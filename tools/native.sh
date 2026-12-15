#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
case "$(uname -s)" in
 Darwin) flags="-dynamiclib -arch arm64 -arch x86_64 -mmacosx-version-min=12.0"; ext=dylib ;;
 Linux) flags="-fPIC -shared"; ext=so ;;
 *) echo 'Use Linux x86_64 or macOS'; exit 1;;
esac
${CXX:-c++} -std=c++17 -O3 -ffp-contract=off -fno-exceptions -fvisibility=hidden $flags native/bridge/extension.cpp -o "build/liblinea.$ext"
cp "build/liblinea.$ext" "game/bin/liblinea.$ext"
# Load the extension at startup, before the first editor filesystem scan.
# Once Godot has created its own list, leave that list under editor control.
mkdir -p game/.godot
if [ ! -e game/.godot/extension_list.cfg ]; then
    printf '%s\n' 'res://bin/linea.gdextension' > game/.godot/extension_list.cfg
fi
