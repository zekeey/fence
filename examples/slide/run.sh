#!/bin/sh
set -eu
cd "$(dirname "$0")"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
module=../../native/motion
if [ -f contact.hpp ]; then module=.; fi
cp main.cpp "${1:-$module}/contact.hpp" "$dir/"
cd "$dir"
${CXX:-c++} -std=c++17 -O2 main.cpp -o slide
./slide
