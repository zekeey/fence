# Misura: start here

A competitive one-on-one sword duel for macOS: sabre, épée, rapier. The fight is computed by a deterministic C++20 core, 240 ticks a second; Godot only draws it and takes the player's hands.

## Read these, in this order

1. This page.
2. [docs/PLAYER.md](docs/PLAYER.md): what the player wants and has decided. It wins over every other document.
3. [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): where everything is, and what happens in one tick.
4. Working on the movement? [docs/movement/PLAN.md](docs/movement/PLAN.md). **That is the work at hand.**

| | |
|---|---|
| [README.md](README.md) | how the game is played: controls, rules, weapons, wounds |
| [docs/ART_STYLE.md](docs/ART_STYLE.md), [docs/FIGHTER.md](docs/FIGHTER.md) | how it looks and what it may cost; the sculpted costume |
| [docs/history/](docs/history/README.md) | how it came to be. Long, and in part out of date: look things up there, do not read it through |

## Commands

| | |
|---|---|
| `tools/build.sh` | the core (seconds) |
| `tools/test.sh [names]` | every test, about 8 minutes, or only those named (`tools/test.sh session spill`). Results in `build/checks/` |
| `build/tests/duel 1` ... `8` | one part of the large duel test (after it was built) |
| `tools/physics/score.sh [--where]` | how good the movement is, as one table; 0 is perfect; half a minute |
| `tools/physics/look.sh --seed 1 --duel 4 --tick 2065` | a picture of any moment, with no window |
| `tools/bridge.sh` | the core as a library for Godot. Needed after every change in `core/` before the game shows it |
| `tools/app.sh "Misura NAME"` | packs `outputs/Misura NAME.app`. Always a new name |

The window's own checks run without a window: `Godot --headless --audio-driver Dummy --path game -- --qa MODE FOLDER` (modes: `hands`, `lessons N`, `drops`, `skin`, ... in `game/qa.gd`). `tools/app.sh` shows where Godot is looked for.

## Rules for whoever works here

- **Never open a window, play a sound or take the mouse** without asking: the player may be playing on this computer.
- **The same each time, and the same from both ends.** No chance, no clock, no system `sin`/`cos`/`exp` (use `core/math.hpp`), nothing that depends on which man is first. Tests hold you to it.
- **Tests and score are not to be bent** to let a change through. If one is wrong, say so and ask the player.
- **Ask before** merging to `main`, pushing anything but your own part, deleting what you did not make, or overwriting an app.
- `codex/*` branches, their worktrees and `fence-physics/` belong to the player's other model. Leave them alone.
- Commit messages say what was wrong and what is so now, in plain words.

## Where things stand (2027-01-02)

- The newest game is the branch `misura-contact`. `main` is a day behind it. `movement` is cut from it, for the work on the movement. All three are on GitHub.
- The physics was made better in a loop from score 62 to 17 (44 since joints and falls are counted too), on a light branch (`misura-physics`) that holds the same `core/`. That loop is stopped. What it learned is in `docs/history/physics-loop/`.
- The fault that is left is in the design: many systems move the same limb in turn, and where one hands over to the next, it jumps. Hence the plan for the movement.
