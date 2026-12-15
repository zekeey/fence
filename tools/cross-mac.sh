#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build game/bin
for cpu in x86_64 aarch64; do
 "${ZIG:-zig}" c++ -std=c++17 -dynamic -shared -O3 -ffp-contract=off -fno-exceptions -fvisibility=hidden -target "${cpu}-macos.12.0" -Wl,-headerpad,0x400 -Wl,-install_name,@rpath/libmisura.dylib native/bridge/extension.cpp -o "build/${cpu}.dylib"
done
python3 tools/universal.py build/x86_64.dylib build/aarch64.dylib game/bin/libmisura.dylib
chmod +x game/bin/libmisura.dylib
