#!/bin/bash
# Build the core and run every test in tests/ (or the ones named).
# Each test prints PASS/FAIL lines and exits non-zero on failure.
set -uo pipefail
cd "$(dirname "$0")/.."
tools/build.sh || exit 1
mkdir -p build/tests docs/checks
CXX=${CXX:-c++}
FLAGS=(-std=c++20 -O2 -ffp-contract=off -fno-fast-math -Wall -Wextra -Wno-unused-parameter -Icore)
names=("$@")
if [ ${#names[@]} -eq 0 ]; then
  for f in tests/*.cpp; do names+=("$(basename "${f%.cpp}")"); done
fi
failed=0
for t in "${names[@]}"; do
  $CXX "${FLAGS[@]}" "tests/$t.cpp" build/libmisura_core.a -o "build/tests/$t" || { echo "BUILD FAIL $t"; failed=1; continue; }
  if "build/tests/$t" | tee "docs/checks/$t.txt"; then :; else failed=1; fi
done
if [ $failed -ne 0 ]; then echo "SOME TESTS FAILED"; exit 1; fi
echo "ALL TESTS PASSED"
