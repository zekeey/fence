# Misura

An offline 3D duelling game for macOS. Misura 0.3.1 continues the supplied LINEA Duel source at `4fad5f0`. Its Godot project, native extension, macOS bundle and preferences have separate names. The 240 Hz C++17 simulation and courtyard come from that specific revision.

See the [original design](docs/BRIEF.md), [handoff](docs/HANDOFF.md) and [validation notes](docs/VALIDATION.md).

## Play

Unzip the macOS download and open **Misura.app**. Target macOS 12 or later. The download is ad hoc signed. There is no Developer ID signature or Apple notarization, so macOS may prevent launch. The source build below is also available. No account or network service is used.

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

## Contact and training

Both fighters stay on the courtyard floor as pressure builds. The hands can move up and down independently. At least one boot stays planted while walking or backing away.

The hands and sleeves follow the same joints used to detect a touch. Both players keep their free glove in front of the chest. Crossed blades resist sliding under pressure. A clash can redirect a move and still allow a later hit. A light touch stops at the body and gives a short sound. Practice and Tutorial also show an amber ring and identify the area touched. Review includes these contacts on the timeline. A committed movement through a crossing can score once. Resting on someone or being pushed into them by the simulation awards no point.

A demonstration runs before each guided lesson. Press **R** to skip it or reset just the current step. Timed actions run more slowly in selected drills. Press **Enter** or the right arrow after completing a lesson. The seventh lesson uses a stationary partner for two scoring scenarios. The eighth is an unaided match.

## Replays

Choose **Watch example** on the title screen for a recorded exchange. Drag the timeline to scrub, drag the scene to orbit and use the wheel to zoom. Space pauses and resumes. The left and right arrows pause and step by one tick. The contact buttons pause on the previous or next event.

During a match, press **V** for Review. **Save replay** writes the entire session up to the latest live tick, even if you are looking at an earlier point. **Watch saved replay** replaces the example on the title screen. Playback starts at normal speed, shows the recorded side and rules, and leaves your preferences alone. Use **Main menu** to exit playback.

One saved replay is kept. Saving again replaces it. The limit is 30 minutes or 32 MiB, whichever comes first. A damaged file produces a message and leaves the example available. Reopened recordings are read-only. You can still use **Take over** in the current practice session or tutorial.

On macOS, the default folder is `~/Library/Application Support/Godot/app_userdata/Misura/`. Misura 0.3.1 writes `last-match-v5.misura` and keeps the settings in `misura.cfg`. The ground constraints change the outcome of recorded inputs. Older replays stay in place. Open `last-match-v4.misura` with Misura 0.3.0 and `last-match.misura` with Misura 0.2.0.

## Git project

The source ZIP contains an editable tree named `Misura` and the self-contained `Misura.bundle`. From the extracted folder, restore a working repository with history using the following commands.

```sh
git clone Misura.bundle Misura-dev
cd Misura-dev
git remote remove origin
git status --short --branch
git log --oneline --decorate
```

The clone's initial origin points at the bundle. Removing it leaves a local project ready for a chosen remote. Branch `main` contains the game. Tag `exchange-01` preserves the first milestone, `v0.1.0-alpha.1` identifies the original game build and `handoff-0.1.0` includes the original clean-import build fix. All three tags predate Misura. Tags `v0.2.0-alpha.1` and `v0.3.0-alpha.1` preserve the earlier builds. Tag `v0.3.1-alpha.1` identifies this release. No external repository was created or pushed.

From the Git clone, run `python3 tools/package_source.py` on `main` to recreate the two source ZIPs in `outputs` using committed files. The module ZIP includes an independent `Slide-only` folder with a runnable C++17 example.

## Build from source

From either source tree, install Godot **4.8 stable**, its matching export templates, Python 3 and a C++17 toolchain. On a Mac use Apple command line tools. Set `GODOT` to the engine binary if it is outside PATH. The C interface header is included. There is no external game project, asset download or godot-cpp build step.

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
python3 tools/verify_mac.py outputs/Misura-macOS.zip
```

On Linux x86_64, `./tools/native.sh` builds the local library. For the Mac export also run `ZIG=/path/to/zig ./tools/cross-mac.sh` with Zig 0.14.1 before exporting. The two releases share the same native source and extension manifest. The Linux test package can be built with `"$GODOT" --headless --path game --export-release Linux`. Launch `outputs/Misura` beside its PCK and shared library.

See [the module guide](docs/MODULES.md), [original 0.1.0 visual comparisons](docs/visual/index.html), [versions and licences](docs/NOTICES.md) and [milestone handoff](docs/HANDOFF.md).
