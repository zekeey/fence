#!/bin/bash
# From how far each attack meets a man: see tools/reach.cpp.
set -euo pipefail
cd "$(dirname "$0")/.."
tools/build.sh
${CXX:-c++} -std=c++20 -O2 -Icore tools/reach.cpp build/libmisura_core.a -o build/reach
if [ "${1:-}" = meets ]; then
  # The table is made with the one before it taken out.
  cp core/meets.inc build/meets.before
  printf '    {{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}},\n%.0s' 1 2 3 > core/meets.inc
  touch core/duel.cpp; tools/build.sh
  ${CXX:-c++} -std=c++20 -O2 -Icore tools/reach.cpp build/libmisura_core.a -o build/reach
  build/reach meets > build/meets.inc && cp build/meets.inc core/meets.inc && touch core/duel.cpp && tools/build.sh
  cat core/meets.inc
else
  build/reach "$@"
fi
