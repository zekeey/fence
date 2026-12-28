#!/bin/bash
# Build the simulation as a library the game window loads (macOS, Apple silicon and Intel).
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build game/bin
${CXX:-c++} -std=c++20 -O2 -ffp-contract=off -fno-fast-math -fvisibility=hidden -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wno-cast-function-type \
  -dynamiclib -Wl,-install_name,@rpath/libmisura.dylib -arch arm64 -arch x86_64 -mmacosx-version-min=12.0 bridge/extension.cpp core/*.cpp -o build/libmisura.dylib
# Replaced, not overwritten: macOS kills a program that loads a signed library rewritten in place.
rm -f game/bin/libmisura.dylib
cp build/libmisura.dylib game/bin/libmisura.dylib
mkdir -p game/.godot
[ -e game/.godot/extension_list.cfg ] || printf '%s\n' 'res://bin/misura.gdextension' > game/.godot/extension_list.cfg
