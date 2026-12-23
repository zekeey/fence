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

makes `outputs/Misura.app` (`tools/app.sh "Misura Aim"` makes `outputs/Misura Aim.app`, to keep two side by side; it needs Xcode's command line tools and Godot 4.7 or
later, from Steam or in Applications). It is signed for this Mac only.

| | |
| --- | --- |
| Move the mouse | the point of your sword follows the cursor, a little behind it |
| R | thrust where you point |
| Q, then R | draw back, then lunge where you point: the longer you wait, the harder, and the plainer to see. Q again to leave it |
| Hold left and swipe | cut that way; let go to strike, or wait a moment for a strong one |
| Hold right | parry on the side of him you point to |
| W A S D | step |
| Space, with W A S D | skip that way; back, if none is held |
| W and Space, then R | a running lunge |
| Z X | lean |
| C, B | crouch, kneel |
| Hold G | take up your sword |
| V, T, H, Esc | change the view, slow time, the list of keys, pause |

The marks are on the other man and go with him: his blood and breath over his head, and a red mark round him on
the side his stroke is coming from, which fills as it nears. Point there and hold the right button. In the
middle, it is a thrust. You keep your front to him by yourself,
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

### Aim, time and distance

This branch is an experiment (`misura-aim-rhythm`) with three things on top of those rules.

- **Aim.** The gold diamond on him is where he is open just now: the place farthest from his sword. A hit there is
  worth about half as much again, and gives you a little breath back. A thrust within 5 cm of the middle of the head,
  the throat, the heart, a shoulder or the belly is clean, and worth more too; one that only grazes him is worth
  little. Your aim opens while you run or skip and closes again in a third of a second when you stand: stop, then thrust.
- **Time.** Every meeting of blades and every hit strikes a beat, and how fast the two of you go sets it. A ring closes
  on your aim with each beat, and a drum keeps it. A stroke let go as the ring closes hits harder and costs less
  breath, and each one running (the dots under your aim, four at most) makes the next quicker. Out of time you lose
  one, hit you lose them all, and the same stroke twice running earns none, costs more, and is easier to parry perfectly.
- **The skip.** About a metre in a quarter of a second.

| | It gives | It costs |
| --- | --- | --- |
| Any skip | out of the way at once | a sixth of your breath, and no breath back for 0.7 s; a second within 1.2 s costs twice that and goes less far. In the air you can neither strike nor parry, a hit then is worth 1.4 times as much, and you land with your aim wide open |
| Back | any stroke falls short | you are out of your own reach too |
| Aside | downward and slanting cuts miss; a thrust or lunge does too, unless his aim keeps up with you | a level cut often still finds you |
| Forward, then R | a lunge that reaches about a metre farther, and quicker | if it is parried you are open for a third longer; if it meets nothing you can neither parry nor skip for most of a second |

A stroke at nothing takes half as long again to come back from as one that lands.

## Build and check

| | |
| --- | --- |
| `tools/build.sh` | the simulation as a library |
| `tools/test.sh` | every test, results in `docs/checks/` |
| `tools/bridge.sh` | the simulation for the game window |
| `tools/app.sh` | the Mac app |

`core/` is the simulation, `bridge/` hands it to the window, `game/` is the window (Godot).
