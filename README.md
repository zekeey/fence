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
| Move the mouse | choose a side: above, below, left, right, upper left, upper right; push back for the middle |
| Left button | cut from that side; from the middle, thrust |
| Hold left | keep the cut raised, and change its side; let go to strike |
| Hold right | parry on that side; the middle one meets a thrust |
| F, or the middle button | thrust from any side |
| Space | lunge |
| Shift with left | a strong cut: slower to raise, and it costs more breath |
| W A S D | step |
| Z X, or the arrows | turn left, right |
| Q E | lean |
| C, B | crouch, kneel |
| Hold G | take up your sword |
| V, T, H, Esc | change the view, slow time, the list of keys, pause |

The gold mark at the bottom shows the side chosen, and its arrow the way your blade will go;
it turns blue while you really are in a parry. You turn yourself: nothing faces your opponent for
you, and the view stays still when you turn. The blue bar is your blood and the thin one your breath.

A sword leaves the hand only when a blow on the blade strikes it out. A parry held in time bears any
blow; a cut that runs into a parry is the easiest to disarm. Falling does not cost you
your sword.

## Build and check

| | |
| --- | --- |
| `tools/build.sh` | the simulation as a library |
| `tools/test.sh` | every test, results in `docs/checks/` |
| `tools/bridge.sh` | the simulation for the game window |
| `tools/app.sh` | the Mac app |

`core/` is the simulation, `bridge/` hands it to the window, `game/` is the window (Godot).
