# LINEA Duel · Handoff

All paths start at the extracted LINEA directory. Use the corresponding commit to reproduce a milestone.

## 01 · First exchange

Project `game/project.godot`. Run `tools/native.sh`, `godot --headless --path game --import`, then `godot --path game res://plain.tscn`. The side camera and two solid models remain available independently. Move in with W, use a light mouse correction while holding left click, and retreat with S. R restarts. Esc exits.

Checked the engine bridge on Linux, scoring and draw thresholds in both positions, independent motion import and a rendered opening. The initial four AI runs exposed occasional stalls, excessively long rounds and stuck poses during contact. Continue with the courtyard, animation, menu, training, replay, adversarial input and solver tests.

## 02 · Courtyard and character pass

Run `godot --path game res://test_view.tscn` with SHOT set to a writable absolute folder for a camera check. Source geometry lives in `game/view` and the spatial shaders in `game/art`. The side view revealed upper sleeve overlap. The first close view clipped into the collar. The revised cameras hide the near upper body while preserving the solved hand, blade and cuff. Remaining work includes menu integration, trials and reviewing transitions in motion.

## 03 · Offline game and diagnostic runs

The interactive entry is `game/main.tscn`. Launch with `godot --path game`. Select Tutorial or Practice on the title screen. Use `CASE=smoke godot --headless --path game -- --qa` to exercise the application. Run `tools/test.sh` after building. Logs and deterministic exchanges are under `docs/checks`.

The contact-plane solver was extended to resolve multiple normals and angular motion. A body-coordinate sign error uncovered by the reversal case is fixed. Matched runs now complete on both policies. The visible release on death follows a further constrained path. Next, validate the export, package the kit and inspect the final footage.
