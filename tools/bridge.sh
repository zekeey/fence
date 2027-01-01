#!/bin/bash
# Build the simulation as a library the game window loads: on macOS for Apple silicon and Intel, on Linux for this machine.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build game/bin
FLAGS=(-std=c++20 -O2 -ffp-contract=off -fno-fast-math -fvisibility=hidden -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wno-cast-function-type)
if [ "$(uname)" = Darwin ]; then
  LIB=libmisura.dylib
  FLAGS+=(-dynamiclib -Wl,-install_name,@rpath/libmisura.dylib -arch arm64 -arch x86_64 -mmacosx-version-min=12.0)
else
  LIB=libmisura.so
  FLAGS+=(-shared -fPIC)
fi
${CXX:-c++} "${FLAGS[@]}" bridge/extension.cpp core/*.cpp -o "build/$LIB"
# Replaced, not overwritten: macOS kills a program that loads a signed library rewritten in place.
rm -f "game/bin/$LIB"
cp "build/$LIB" "game/bin/$LIB"
mkdir -p game/.godot
[ -e game/.godot/extension_list.cfg ] || printf '%s\n' 'res://bin/misura.gdextension' > game/.godot/extension_list.cfg
