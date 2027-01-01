#!/bin/bash
# A picture of one moment of a duel, with no window: tools/physics/look.sh --seed 1 --duel 12 --tick 900 [--every 2]. See look.cpp.
set -euo pipefail
cd "$(dirname "$0")/../.."
tools/build.sh
${CXX:-c++} -std=c++20 -O2 -ffp-contract=off -fno-fast-math -Wall -Wextra -Icore tools/physics/look.cpp build/libmisura_core.a -o build/look
build/look "$@"
if command -v sips >/dev/null && [ -f build/look.bmp ]; then sips -s format png build/look.bmp --out build/look.png >/dev/null && echo "build/look.png"; else echo "build/look.bmp"; fi
