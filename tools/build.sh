#!/bin/bash
# Build the simulation core as a static library. Deterministic floating
# point: no fused multiply-add, no fast-math.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/obj
CXX=${CXX:-c++}
FLAGS=(-std=c++20 -O2 -ffp-contract=off -fno-fast-math -Wall -Wextra -Wno-unused-parameter)
objs=()
pids=()
for src in core/*.cpp; do
  obj="build/obj/$(basename "${src%.cpp}").o"
  if [ ! -f "$obj" ] || [ "$src" -nt "$obj" ] || [ -n "$(find core \( -name '*.hpp' -o -name '*.inc' \) -newer "$obj")" ]; then
    $CXX "${FLAGS[@]}" -c "$src" -o "$obj" &
    pids+=($!)
  fi
  objs+=("$obj")
done
# (Side by side. One that fails fails it all, and leaves nothing half made.)
failed=0
for p in ${pids[@]+"${pids[@]}"}; do wait "$p" || failed=1; done
[ $failed -eq 0 ] || exit 1
rm -f build/libmisura_core.a
ar rcs build/libmisura_core.a "${objs[@]}"
