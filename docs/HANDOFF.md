# Misura 0.5.1 handoff

[Play and build](../README.md) covers controls, export and installation. The Git bundle contains the full source on `main`, tagged `v0.5.1-alpha.1`. The [design brief](BRIEF.md) describes one continuous duel. The [validation report](VALIDATION.md) distinguishes game rules from measured results.

## Watch the example

On a fresh profile choose **Watch example**. Use **Space** to pause, the arrows to step a tick, or **Contact** to jump between events. The timeline uses bars for impacts and amber dots for withdrawals. The [example](../game/training/exchange.misura) has two Rival controllers, seed 35304. The [event log](checks/trace.txt) gives exact ticks at 240 Hz.

| Tick | Elapsed | Look for |
| ---: | ---: | --- |
| 976 | 4.07 s | Matteo takes the first cut. The duel continues and he goes down at 1045. |
| 1321 | 5.50 s | A scratch costs 2 VP. The existing rate is unchanged. |
| 1780 | 7.42 s | Event 4 lodges and adds 0.257 VP/s. |
| 1867 | 7.78 s | The last tick of contact. The total loss is 0.94 VP/s. |
| 1868 | 7.78 s | **Withdrawn** adds 0.772 VP/s after 88 ticks. The total reaches 1.72 VP/s without a second impact. Step back one tick to compare. |
| 2406 | 10.03 s | Matteo regains his footing. |
| 2686 | 11.19 s | Both fighters score on the same tick. Luca takes a lodged point and Matteo's right arm is disabled. |
| 2826 | 11.78 s | Luca's wound opens after 140 ticks and adds 1.664 VP/s. |
| 3896 | 16.23 s | A critical contact ends the duel. |
| 4736 | 19.73 s | The last 3.5 seconds of settling are complete. |

![Matteo's impaired arm and the hit banner in the exported game](visual/wound-disabled.png)

## What changed in 0.5.1

- Swipes, thrusts and lunges take longer to extend and return, and the arm and held object are driven with less force. Peak tip speed fell by 15–25% with similar reach. Walking, gravity and the 240 Hz clock are unchanged.
- A lodged point meets a dissipative resistance along the surface normal. It has a fixed force limit and cannot attract a separated pair. The arm's return slows while the point is held.
- One press of **Q** or wheel down starts a steady pull. It does not queue a new draw. A step back also clears the point sooner. New attacks are refused until it is out.
- The HUD names the pull control while a point is lodged. Tutorial checks now follow the end of an action, so they tolerate the new timing.

See the [measured comparison with 0.5.0](checks/attack-motion.txt) and the [known long holds](VALIDATION.md#long-holds).

## Carried over from 0.5.0

- The contact solver distinguishes a moving endpoint, glancing surface contact and a solid impact. Qualifying endpoint contact with a critical sensor can finish the duel immediately. The figures use simple game regions. Individual internal structures are outside the simulation.
- Impact damage, loss of control, limb condition and continuing loss are separate. A scratch never creates a new bleed or takes the final point. A disabled arm can force a handover. A disabled leg affects movement even after the fighter recovers balance.
- A point wound starts at a quarter of its open rate. The solver allows a limited overlap for that one pair of colliders. Clearing a confirmed entry adds the remainder once. Contact that bounces off without entry gets no withdrawal bonus. Earlier wounds retain their own rates.
- Review and saved playback reconstruct events, impaired limbs and the active rate. Taking over a training session before a withdrawal removes the old future change.

## Try the movement

In **Practice**, set a wide gap and select the side camera with **C**. Hold **W** for a second and release it, then try **S** directly into **W**. Watch a foot take the load as the body slows. Use **T** for quarter speed and **period** to step. Press **G** to release and restore the moving partner's muscles. **Shift + G** does the same to your fighter.

In 0.4.0 the pressure case at seed 34034, mode 2, went 109 consecutive ticks without foot support in slot 1. Run `./tools/pressure.sh` from the bundle clone to repeat 200 input ticks from the [original pose](../tests/pressure_pose.hpp). At tick 2400 the updated figure has 555.6 N of floor support with zero measured gap. See the [impulse comparison](checks/pressure.txt) and [movement tests for both slots](checks/dynamics.txt).

## Find the code

Start with the [tick loop](../native/simulation.hpp), [contact solver](../native/physics/world.hpp), [wound rules](../native/rules/wounds.hpp), [limb control](../native/combat/fighter.hpp) and [recording](../native/record/tape.hpp). The [module guide](MODULES.md) documents the public fields. Run `./tools/test.sh` after building the extension and importing the project. The focused [injury tests](../tests/wounds.cpp) exercise both slots, including a disarm, loss of movement, mutual results and release after a confirmed entry.

Recordings use input format 1, tuning profile 9 and `last-match-v9.misura`. Older recordings stay in place. Use 0.5.0 for profile 8, 0.4.1 for profile 7 and 0.4.0 for profile 6. These versions remain available as Git tags.
