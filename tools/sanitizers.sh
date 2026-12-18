#!/bin/bash
# Optional memory and undefined-behavior checks for the live physics tests.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=build/sanitized
mkdir -p "$dir" docs/checks
{
    for name in dynamics live_contacts wounds organs scimitar slice clinch poses withdrawal input_stress; do
        echo "Running $name with AddressSanitizer and UndefinedBehaviorSanitizer"
        "${CXX:-c++}" -std=c++17 -O1 -g -ffp-contract=off -fsanitize=address,undefined \
            -fno-sanitize-recover=all -fno-omit-frame-pointer "tests/$name.cpp" -o "$dir/$name"
        if [[ "$name" == input_stress ]]; then
            "$dir/$name" 12
        else
            "$dir/$name"
        fi
    done
} | tee "$dir/results.txt"
cp "$dir/results.txt" docs/checks/sanitizers.txt
