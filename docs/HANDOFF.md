# LINEA Duel · Handoff

All paths start at the extracted LINEA directory. Use the corresponding commit to reproduce a milestone.

## 01 · First exchange

Project `game/project.godot`. Run `tools/native.sh`, `godot --headless --path game --import`, then `godot --path game res://plain.tscn`. The side camera and two solid models remain available independently. Move in with W, use a light mouse correction while holding left click, and retreat with S. R restarts. Esc exits.

Checked the engine bridge on Linux, scoring and draw thresholds in both positions, independent motion import and a rendered opening. The initial four AI runs exposed occasional stalls, excessively long rounds and stuck poses during contact. Continue with the courtyard, animation, menu, training, replay, adversarial input and solver tests.
