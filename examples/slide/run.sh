#!/bin/sh
set -eu
cd "$(dirname "$0")"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
cp main.cpp "${1:-../../native/motion}/contact.hpp" "$dir/"
cd "$dir"
${CXX:-c++} -std=c++17 -O2 main.cpp -o slide
./slide
