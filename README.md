# LINEA Duel

A playable offline alpha for macOS. Built in an empty repository with Godot 4.7.2, a C++17 simulation and an original procedural courtyard. The supplied design is in [docs/BRIEF.md](docs/BRIEF.md). [Validation and remaining work](docs/VALIDATION.md) distinguishes the tests run here from release targets.

## Play

Unzip the macOS download and open **LINEA Duel.app**. Target macOS 12 or later. The download is ad hoc signed. There is no Developer ID signature or Apple notarization, so macOS may prevent launch. The source build below is also available. No account or network service is used.

**Start duel** opens Official against the selected AI. **Match setup** changes difficulty, target, side and camera. Select Continuous Duel there for protection and handling choices. **Tutorial** starts with a short demonstration. **Practice** supports a still partner, two repeated moves, moving contact and the three sparring levels.

| Default | Game action |
| --- | --- |
| Mouse | Steer and leave the pose in place. Flick horizontally or diagonally for a swipe. |
| Hold left mouse | Fine steering at 40% gain. Suppresses new swipes. |
| Wheel up or E | Quick thrust, or release the draw. |
| Wheel down or Q | Prepare, cancel the draw, or retract an active thrust. |
| Right mouse | Lunge. A fresh S before the foot lands checks the step. |
| W A S D | Move in the player's frame. |
| C / H | Cycle the six cameras / toggle the live HUD. |
| V / Esc | Review / pause. |
| R / Z / X | Reset, rewind 1.5 seconds, or switch sides in training. |
| T / period / F | Quarter speed, advance one tick, or inspect Practice targets. Press T to leave single-step mode. |
| Left / right arrow | Previous or next tutorial lesson. |

The thick bar shows vitality. The thin one shows stamina and the gold portion is reserved. Official carries vitality between rounds. A sole nonfatal hit earns a point. A surviving double undoes the hit and replays the round. Death ends the entire match without a point. The default target is three.

In Review, drag the timeline in either direction. Drag in the scene to orbit, use the wheel to zoom and press Space to play. Arrow keys move one tick. Change focus between the centre, the hand and the last impact. Take over in training to continue from the selected tick. Save trace writes `user://last-match.linea`. Bindings, presentation settings and completed lessons are saved in `user://linea.cfg`. On macOS the default user folder is `~/Library/Application Support/Godot/app_userdata/LINEA Duel/`.

## Git project

The source ZIP contains an editable tree named `LINEA` and the self-contained `LINEA.bundle`. From the extracted folder, restore a working repository with history using the following commands.

```sh
git clone LINEA.bundle LINEA-dev
cd LINEA-dev
git remote remove origin
git status --short --branch
git log --oneline --decorate
```

The clone's initial origin points at the bundle. Removing it leaves a local project ready for a chosen remote. Branch `main` contains the game. Tag `exchange-01` preserves the first milestone, `v0.1.0-alpha.1` identifies the game build and `handoff-0.1.0` includes the clean-import build fix. No external repository was created or pushed.

From the Git clone, run `python3 tools/package_source.py` on `main` to recreate the two source ZIPs in `outputs` using committed files. The module ZIP includes an independent `Slide-only` folder with a runnable C++17 example.

## Build from source

From either source tree, install Godot **4.7.2 stable**, its matching export templates, Python 3 and a C++17 toolchain. On a Mac use Apple command line tools. Set `GODOT` to the engine binary if it is outside PATH. The C interface header is included. There is no external game project, asset download or godot-cpp build step.

```sh
export GODOT="${GODOT:-godot}"
./tools/native.sh
"$GODOT" --headless --path game --import
"$GODOT" --path game
```

The native build creates a missing extension list before the first import. To revisit the two plain figures run `"$GODOT" --path game res://plain.tscn`. To test and package on macOS run the following.

```sh
./tools/test.sh
mkdir -p outputs
"$GODOT" --headless --path game --export-release macOS
python3 tools/verify_mac.py outputs/LINEA-Duel-macOS.zip
```

On Linux x86_64, `./tools/native.sh` builds the local library. For the Mac export also run `ZIG=/path/to/zig ./tools/cross-mac.sh` with Zig 0.14.1 before exporting. The two releases share the same native source and extension manifest. The Linux test package can be built with `"$GODOT" --headless --path game --export-release Linux`. Launch `outputs/LINEA` beside its PCK and shared library.

See [the module guide](docs/MODULES.md), [visual comparisons](docs/visual/index.html), [versions and licences](docs/NOTICES.md) and [milestone handoff](docs/HANDOFF.md).
