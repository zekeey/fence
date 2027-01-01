#!/bin/bash
# The score of the physics as it is now: builds what it needs and no more. tools/physics/score.sh [--seed N] [--against FILE] [--out FILE] [--where]
set -euo pipefail
cd "$(dirname "$0")/../.."
tools/build.sh
CXX=${CXX:-c++}
if [ ! -f build/score ] || [ build/libmisura_core.a -nt build/score ] || [ tools/physics/score.cpp -nt build/score ]; then
  $CXX -std=c++20 -O2 -ffp-contract=off -fno-fast-math -Wall -Wextra -Wno-unused-parameter -Icore tools/physics/score.cpp build/libmisura_core.a -lpthread -o build/score
fi
exec nice -n 10 build/score "$@"
