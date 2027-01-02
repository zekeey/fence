#!/bin/bash
# Build the core and run every test in tests/ (or the ones named).
# Each test prints PASS/FAIL lines and exits non-zero on failure.
set -uo pipefail
cd "$(dirname "$0")/.."
tools/build.sh || exit 1
mkdir -p build/tests build/checks build/visual
CXX=${CXX:-c++}
FLAGS=(-std=c++20 -O2 -ffp-contract=off -fno-fast-math -Wall -Wextra -Wno-unused-parameter -Icore)
names=("$@")
if [ ${#names[@]} -eq 0 ]; then
  for f in tests/*.cpp; do names+=("$(basename "${f%.cpp}")"); done
fi
# Built and run side by side; the results are shown in order.
one() {
  $CXX "${FLAGS[@]}" "tests/$1.cpp" build/libmisura_core.a -o "build/tests/$1" 2>"build/tests/$1.err" ||
    { cat "build/tests/$1.err"; echo "BUILD FAIL $1"; return 1; }
  "build/tests/$1" >"build/checks/$1.txt"
}
pids=()
for t in "${names[@]}"; do one "$t" & pids+=($!); done
failed=0
for i in "${!names[@]}"; do
  wait "${pids[$i]}" || failed=1
  echo "== ${names[$i]}"
  cat "build/checks/${names[$i]}.txt" 2>/dev/null
done
if [ $failed -ne 0 ]; then echo "SOME TESTS FAILED"; exit 1; fi
echo "ALL TESTS PASSED"
