# Misura

A sword duel for macOS, built anew from the ground up. Two men, two swords, one
fight, to the death. Nothing is acted: every step, cut, parry and wound comes out of muscles,
steel and flesh worked out 240 times a second.

This is the first playable version of the rebuild. What works, what does not and what was
measured is in [docs/REBUILD_STATUS.md](docs/REBUILD_STATUS.md). The game before the rebuild lives on the
branch `misura-0.18-mac`.

## Play

```bash
tools/app.sh
```

makes `outputs/Misura.app` (it needs Xcode's command line tools and Godot 4.7 or
later, from Steam or in Applications). It is signed for this Mac only.

| | |
| --- | --- |
| Move the mouse | choose a guard: up, down, left, right, middle |
| Flick the mouse | cut that way |
| Hold left, draw a line, let go | raise that cut, and make it when you let go |
| Click left, or F | thrust |
| Space | lunge |
| Hold right | parry on the side the mouse is |
| Shift with a cut | a strong one: slower to raise, and it costs more breath |
| W A S D | step |
| Z X, or the mouse pushed on past the edge | turn left, right |
| Q E | lean |
| C, B | crouch, kneel |
| Hold G | take up your sword |
| V, T, H, Esc | change the view, slow time, the list of keys, pause |

You turn yourself: nothing faces your opponent for you, and the view stays still when you
turn. The blue bar is your blood and the thin one your breath. A cut takes most of
a second from the flick to the blow, so begin it before he is in reach.

## Build and check

| | |
| --- | --- |
| `tools/build.sh` | the simulation as a library |
| `tools/test.sh` | every test, results in `docs/checks/` |
| `tools/bridge.sh` | the simulation for the game window |
| `tools/app.sh` | the Mac app |

`core/` is the simulation, `bridge/` hands it to the window, `game/` is the window (Godot).
