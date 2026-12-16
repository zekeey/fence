#!/bin/bash
# Run both revisions from the same tick and input stream without switching branches.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build docs/checks
old=$(mktemp -d "$PWD/build/pressure.XXXXXX")
trap 'rm -rf "$old"' EXIT
git archive v0.4.0-alpha.1 native tests/scenes.hpp | tar -xf - -C "$old"
cp tests/pressure_pose.hpp tests/pressure_compare.cpp "$old/tests/"
flags=(-std=c++17 -O3 -ffp-contract=off)
"${CXX:-c++}" "${flags[@]}" "$old/tests/pressure_compare.cpp" -o "$old/compare"
"${CXX:-c++}" "${flags[@]}" tests/pressure_compare.cpp -o build/pressure_compare
{
    echo "Seed 34034, mode 2, slot 1, starting at the 0.4.0 pose at tick 2250"
    echo "v0.4.0-alpha.1"
    "$old/compare"
    echo "Working source"
    build/pressure_compare
} | tee "$old/pressure.txt"
cp "$old/pressure.txt" docs/checks/pressure.txt
