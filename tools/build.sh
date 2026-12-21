#!/bin/bash
# Build the simulation core as a static library. Deterministic floating
# point: no fused multiply-add, no fast-math.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/obj
CXX=${CXX:-c++}
FLAGS=(-std=c++20 -O2 -ffp-contract=off -fno-fast-math -Wall -Wextra -Wno-unused-parameter)
objs=()
for src in core/*.cpp; do
  obj="build/obj/$(basename "${src%.cpp}").o"
  if [ ! -f "$obj" ] || [ "$src" -nt "$obj" ] || [ -n "$(find core -name '*.hpp' -newer "$obj")" ]; then
    $CXX "${FLAGS[@]}" -c "$src" -o "$obj"
  fi
  objs+=("$obj")
done
rm -f build/libmisura_core.a
ar rcs build/libmisura_core.a "${objs[@]}"
