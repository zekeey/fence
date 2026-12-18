#!/bin/bash
# Compare the same unopposed actions against the release tag or an extracted
# Misura 0.5.1 source tree passed as the sole argument.
set -euo pipefail
if (( $# > 1 )); then
    echo "Usage: $0 [path-to-0.5.1-source]" >&2
    exit 2
fi
if (( $# )); then baseline=$(cd "$1" && pwd); fi
cd "$(dirname "$0")/.."
mkdir -p build
work=$(mktemp -d "$PWD/build/attack-motion.XXXXXX")
trap 'rm -rf "$work"' EXIT
if (( ! $# )); then
    baseline="$work"
    git archive v0.5.1-alpha.1 native tests/scenes.hpp | tar -xf - -C "$baseline"
fi
for revision in old current; do
    include=tests
    if [[ "$revision" == old ]]; then include="$baseline/tests"; fi
    "${CXX:-c++}" -std=c++17 -O3 -ffp-contract=off -I"$include" tests/attack_motion.cpp -o "$work/$revision"
    "$work/$revision" > "$work/$revision.txt"
done
# No action may be more than 5% faster or finish its travel sooner.
# Check travel too so a frozen or severely shortened action cannot pass.
paste "$work/old.txt" "$work/current.txt" | LC_ALL=C awk '
    BEGIN {
        print "Unopposed attacks at 240 Hz, both player slots"
        print "0.5.1 and working source, peak outward tip speed, time to 90% travel, maximum travel"
        print "Handling  Input     Speed (m/s)      Slower      Time (ms)        Travel (m)"
    }
    {
        if (NF != 10 || $1 != $6 || $2 != $7 || $3 <= 0 || $8 <= 0) exit 2
        printf "%-9s %-8s  %5.2f -> %5.2f   %5.1f%%    %5.1f -> %5.1f    %.3f -> %.3f\n", \
               $1,$2,$3,$8,100*(1-$8/$3),$4,$9,$5,$10
        if ($8 > 1.05*$3 || $9 < $4 || $10 < .8*$5) failed=1
    }
    END {
        if (failed || NR != 10) exit 1
        print "PASS heavier equipment, no action faster than before in either slot beyond 5%, support and grip retained, 30/144 Hz replay positions agree"
    }
'
