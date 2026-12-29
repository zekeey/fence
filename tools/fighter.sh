#!/bin/bash
# Regenerate both Blender templates and exercise whole and partial exports.
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${GODOT:-godot}"
blender="${BLENDER:-blender}"
steam="$HOME/Library/Application Support/Steam/steamapps/common/Godot Engine/Godot.app/Contents/MacOS/Godot"
if [ -z "${GODOT:-}" ] && [ -x "$steam" ]; then engine="$steam"; fi
if [ -z "${BLENDER:-}" ] && [ -x /Applications/Blender.app/Contents/MacOS/Blender ]; then
  blender=/Applications/Blender.app/Contents/MacOS/Blender
fi
mkdir -p build
out=$(mktemp -d "$PWD/build/fighter.XXXXXX")
godot_args=(--headless --path game --log-file "$out/godot.log")
blender_args=(--background --factory-startup --disable-autoexec --python-exit-code 1)
"$engine" "${godot_args[@]}" --script "$PWD/tools/fighter.gd" -- "$out/fighter.json"
"$blender" "${blender_args[@]}" --python tools/fighter_blend.py -- \
  "$out/fighter.json" "$out/Fighter.blend" "$out/Fighter HD.blend"
"$blender" "${blender_args[@]}" "$out/Fighter.blend" --python tests/fighter_export.py -- "$out"
"$engine" "${godot_args[@]}" --script "$PWD/tests/fighter.gd" -- "$out"
"$blender" "${blender_args[@]}" "$out/Fighter.blend" --python tools/duelist.py -- "$out"
"$engine" "${godot_args[@]}" --script "$PWD/tests/duelist.gd" -- "$out/duelist.glb"
echo "Blender templates and duelist are in $out"
