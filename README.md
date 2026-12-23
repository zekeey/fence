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
| Move the mouse | the point of your sword follows the cursor, a little behind it |
| R | thrust where you point |
| Q, then R | draw back, then lunge where you point: the longer you wait, the harder, and the plainer to see. Q again to leave it |
| Hold left and swipe | cut that way; let go to strike, or wait a moment for a strong one |
| Hold right | parry on the side you point to |
| W A S D | step |
| Z X | lean |
| C, B | crouch, kneel |
| Hold G | take up your sword |
| V, T, H, Esc | change the view, slow time, the list of keys, pause |

A red mark around your sword shows the side his stroke is coming from, and fills as it nears: point there
and hold the right button. In the middle, it is a thrust. You keep your front to him by yourself,
unless you choose in the menu to turn by hand with the arrow keys. The blue bar is your blood and
the thin one your breath.

### What beats what

- **A parry on the side of the stroke stops it, always**, and leaves him open: strike back at once,
  for your next stroke is raised faster.
- **A perfect parry**, begun just before the stroke lands, leaves him open longer. If he put all he had
  into it (a strong cut or a lunge) it also strikes the sword from his hand.
- **Your sword stops a plain stroke from the side it is on**, but it costs breath. A strong cut, or a lunge
  he has gathered himself for, breaks through and leaves you open for a second. A parry costs next to nothing.
- **Being hit** cuts short whatever you were doing.
- **Where you point is where it goes in**: the heart, the lungs, the belly and the vessels each bleed as they should.

## Build and check

| | |
| --- | --- |
| `tools/build.sh` | the simulation as a library |
| `tools/test.sh` | every test, results in `docs/checks/` |
| `tools/bridge.sh` | the simulation for the game window |
| `tools/app.sh` | the Mac app |

`core/` is the simulation, `bridge/` hands it to the window, `game/` is the window (Godot).
