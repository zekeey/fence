# Misura 0.5.0 handoff

[Play and build](../README.md) covers controls, export and installation. The Git bundle contains the full source on `main`, tagged `v0.5.0-alpha.1`. The [design brief](BRIEF.md) describes one continuous duel. The [validation report](VALIDATION.md) distinguishes game rules from measured results.

## Watch the example

On a fresh profile choose **Watch example**. Use **Space** to pause, the arrows to step a tick, or **Contact** to jump between events. The timeline uses bars for impacts and amber dots for withdrawals. The [example](../game/training/exchange.misura) has two Rival controllers, seed 35304. The [event log](checks/trace.txt) gives exact ticks at 240 Hz.

| Tick | Elapsed | Look for |
| ---: | ---: | --- |
| 1669 | 6.95 s | Luca takes the first cut. The duel continues. |
| 1947 | 8.11 s | Matteo's left arm changes colour and the HUD marks it disabled. |
| 2641 | 11.00 s | A scratch costs 2 VP. The existing rate is unchanged. |
| 2912 | 12.13 s | Matteo regains his footing. Event 6 adds 0.438 VP/s to his existing loss. |
| 2960 | 12.33 s | The amber marker and **Lodged** banner are visible. The total loss is 1.23 VP/s. |
| 3008 | 12.53 s | **Withdrawn** adds 1.313 VP/s. The total reaches 2.54 VP/s without a second impact. Step back one tick to compare. |
| 3691–3730 | 15.38–15.54 s | The same sequence occurs on Luca. |
| 4432 | 18.47 s | A critical contact ends the duel. |
| 5272 | 21.97 s | The last 3.5 seconds of settling are complete. |

![Matteo's impaired arm and the hit banner in the exported game](visual/wound-disabled.png)

## What changed

- The contact solver distinguishes a moving endpoint, glancing surface contact and a solid impact. Qualifying endpoint contact with a critical sensor can finish the duel immediately. The figures use simple game regions. Individual internal structures are outside the simulation.
- Impact damage, loss of control, limb condition and continuing loss are separate. A scratch never creates a new bleed or takes the final point. A disabled arm can force a handover. A disabled leg affects movement even after the fighter recovers balance.
- A point wound starts at a quarter of its open rate. The solver allows a limited overlap for that one pair of colliders. Clearing a confirmed entry adds the remainder once. Contact that bounces off without entry gets no withdrawal bonus. Earlier wounds retain their own rates.
- Review and saved playback reconstruct events, impaired limbs and the active rate. Taking over a training session before a withdrawal removes the old future change.

## Try the movement

In **Practice**, set a wide gap and select the side camera with **C**. Hold **W** for a second and release it, then try **S** directly into **W**. Watch a foot take the load as the body slows. Use **T** for quarter speed and **period** to step. Press **G** to release and restore the moving partner's muscles. **Shift + G** does the same to your fighter.

In 0.4.0 the pressure case at seed 34034, mode 2, went 109 consecutive ticks without foot support in slot 1. Run `./tools/pressure.sh` from the bundle clone to repeat 200 input ticks from the [original pose](../tests/pressure_pose.hpp). At tick 2400 the updated figure has 550.7 N of floor support with zero measured gap. See the [impulse comparison](checks/pressure.txt) and [movement tests for both slots](checks/dynamics.txt).

## Find the code

Start with the [tick loop](../native/simulation.hpp), [contact solver](../native/physics/world.hpp), [wound rules](../native/rules/wounds.hpp), [limb control](../native/combat/fighter.hpp) and [recording](../native/record/tape.hpp). The [module guide](MODULES.md) documents the public fields. Run `./tools/test.sh` after building the extension and importing the project. The focused [injury tests](../tests/wounds.cpp) exercise both slots, including a disarm, loss of movement, mutual results and release after a confirmed entry.

Recordings use input format 1, tuning profile 8 and `last-match-v8.misura`. Older recordings stay in place. Use 0.4.1 for profile 7 and 0.4.0 for profile 6. These versions remain available as Git tags.
