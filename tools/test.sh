#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build docs/checks
for t in check regression trace stress make_trace latency patterns matches grounding dynamics live_contacts input_stress wounds organs scimitar slice clinch poses withdrawal boundary spill viscera hew techniques; do
 ${CXX:-c++} -std=c++17 -ffp-contract=off -O3 "tests/$t.cpp" -o "build/$t"
done
examples/slide/run.sh | tee docs/checks/import.txt
build/check | tee docs/checks/results.txt
build/regression | tee docs/checks/regression.txt
build/trace | tee docs/checks/replay.txt
build/grounding | tee docs/checks/grounding.txt
build/dynamics | tee docs/checks/dynamics.txt
build/live_contacts | tee docs/checks/live-contacts.txt
build/input_stress | tee docs/checks/input-stress.txt
build/wounds | tee docs/checks/wounds.txt
build/poses | tee docs/checks/poses.txt
build/clinch | tee docs/checks/clinch.txt
build/scimitar | tee docs/checks/scimitar.txt
build/slice | tee docs/checks/slice.txt
build/viscera | tee docs/checks/viscera.txt
build/hew | tee docs/checks/hew.txt
build/techniques full
build/withdrawal | tee docs/checks/withdrawal.txt
build/boundary | tee docs/checks/boundary.txt
build/stress | tee docs/checks/stress.txt
build/make_trace | tee docs/checks/trace.txt
# The blood is checked on the example, so after it is made.
build/spill | tee docs/checks/spill.txt
build/latency > docs/checks/latency.csv
build/patterns > docs/checks/patterns.csv
build/matches > docs/checks/matches.csv
python3 tools/report.py
for scenario in smoke replay-save replay-open ground hands injuries pull; do
 CASE="$scenario" "${GODOT:-godot}" --headless --path game --quit-after 3000 -- --qa | tee "build/$scenario.log"
 grep -q '^PASS ' "build/$scenario.log"
done
"${GODOT:-godot}" --headless --path game --script "$PWD/tests/player.gd" | tee docs/checks/lessons.txt
"${GODOT:-godot}" --headless --path game --script "$PWD/tests/effects.gd" | tee docs/checks/effects.txt
"${GODOT:-godot}" --headless --path game --script "$PWD/tests/deliberate.gd" | tee docs/checks/deliberate.txt
"${GODOT:-godot}" --headless --path game --script "$PWD/tests/point.gd" | tee docs/checks/point.txt
"${GODOT:-godot}" --headless --path game --script "$PWD/tests/camera.gd" | tee docs/checks/camera.txt
