#!/bin/bash
# Compare the same unopposed actions against the release tag or an extracted
# Misura 0.5.0 source tree passed as the sole argument.
set -euo pipefail
if (( $# > 1 )); then
    echo "Usage: $0 [path-to-0.5.0-source]" >&2
    exit 2
fi
if (( $# )); then baseline=$(cd "$1" && pwd); fi
cd "$(dirname "$0")/.."
mkdir -p build
work=$(mktemp -d "$PWD/build/attack-motion.XXXXXX")
trap 'rm -rf "$work"' EXIT
if (( ! $# )); then
    baseline="$work"
    git archive v0.5.0-alpha.1 native tests/scenes.hpp | tar -xf - -C "$baseline"
fi
for revision in old current; do
    include=tests
    if [[ "$revision" == old ]]; then include="$baseline/tests"; fi
    "${CXX:-c++}" -std=c++17 -O3 -ffp-contract=off -I"$include" tests/attack_motion.cpp -o "$work/$revision"
    "$work/$revision" > "$work/$revision.txt"
done
# Require at least 10% less peak speed and a longer movement in every case.
# Check travel too so a frozen or severely shortened action cannot pass.
paste "$work/old.txt" "$work/current.txt" | LC_ALL=C awk '
    BEGIN {
        print "Unopposed attacks at 240 Hz, both player slots"
        print "0.5.0 and working source, peak outward tip speed, time to 90% travel, maximum travel"
        print "Handling  Input     Speed (m/s)      Slower      Time (ms)        Travel (m)"
    }
    {
        if (NF != 10 || $1 != $6 || $2 != $7 || $3 <= 0 || $8 <= 0) exit 2
        printf "%-9s %-8s  %5.2f -> %5.2f   %5.1f%%    %5.1f -> %5.1f    %.3f -> %.3f\n", \
               $1,$2,$3,$8,100*(1-$8/$3),$4,$9,$5,$10
        if ($8 > .9*$3 || $9 <= $4 || $10 < .8*$5) failed=1
    }
    END {
        if (failed || NR != 10) exit 1
        print "PASS all actions slower in both slots, support and grip retained, 30/144 Hz replay positions agree"
    }
'
# Build the same withdrawal study on each revision. The isolated damper
# check only exists on the current revision, which also runs in test.sh.
cp tests/withdrawal.cpp "$work/probe.cpp"
for revision in old current; do
    args=(-Itests)
    if [[ "$revision" == old ]]; then args=(-I"$baseline/tests" -DMISURA_BASELINE); fi
    "${CXX:-c++}" -std=c++17 -O3 -ffp-contract=off "${args[@]}" "$work/probe.cpp" -o "$work/measure"
    "$work/measure" > "$work/$revision.exit"
done
paste "$work/old.exit" "$work/current.exit" | LC_ALL=C awk '
    BEGIN {
        print ""
        print "Withdrawal, 1.90 m setup, both slots, time from first impact to clearance"
        print "Pull or retreat begins 16 ticks after impact. One impact and one release."
        print "Handling   Input     Hit speed (m/s)  Automatic (ms)    Pull (ms)        Retreat (ms)"
    }
    {
        if (NF!=12 || $1!=$7 || $2!=$8) exit 2
        printf "%-10s %-8s  %4.2f -> %4.2f   %5.1f -> %5.1f  %5.1f -> %5.1f  %5.1f -> %5.1f\n", \
               $1,$2,$3,$9,$4/0.24,$10/0.24,$5/0.24,$11/0.24,$6/0.24,$12/0.24
        if ($9 >= $3 || $10 <= $4 || $11 <= $5 || $12 <= $6) failed=1
    }
    END {
        if (failed || NR!=4) exit 1
        print "PASS lower contact speed and longer withdrawal for all handling modes"
    }
'
