# Misura

A sword duel for macOS, built anew from the ground up. Two men, two swords, one
fight, to the death. Every movement is animated and takes its set time; what beats what is a matter
of clear rules, and the same action always gives the same result.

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
| Z X, or the arrows | turn left, right; left alone, you face him |
| Q E | lean |
| C, B | crouch, kneel |
| Hold G | take up your sword |
| V, T, H, Esc | change the view, slow time, the list of keys, pause |

The gold mark at the bottom shows the side chosen, and its arrow the way your blade will go;
it turns blue while you really are in a parry. A red mark outside the ring shows the side his stroke
is coming from: that is where to parry. You keep your front to him by yourself, unless you choose
to turn by hand in the menu. The blue bar is your blood and the thin one your breath.

### What beats what

- **A parry on the side of the stroke stops it, always**, and leaves him open: strike back at once,
  for your next cut is raised faster.
- **A perfect parry**, begun just before the stroke lands, leaves him open longer. If he put all he had
  into it (a strong cut or a lunge) it also strikes the sword from his hand.
- **Standing on a side stops a plain cut from there**, for some breath. A strong cut breaks through.
- **A strong cut** takes twice as long to raise, so it can be seen coming.
- **Being hit** cuts short whatever you were doing.
- **Changing sides with the cut raised** is a feint.

## Build and check

| | |
| --- | --- |
| `tools/build.sh` | the simulation as a library |
| `tools/test.sh` | every test, results in `docs/checks/` |
| `tools/bridge.sh` | the simulation for the game window |
| `tools/app.sh` | the Mac app |

`core/` is the simulation, `bridge/` hands it to the window, `game/` is the window (Godot).
