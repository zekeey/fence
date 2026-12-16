# Misura 0.4.1 handoff

The source bundle contains `main` at `v0.4.1-alpha.1` and the earlier releases. [Build instructions and controls](../README.md) cover the Mac app and the editable project. The [design brief](BRIEF.md) describes one uninterrupted duel through death.

## See the changes

1. In **Practice**, select the side camera with **C**. From a wide gap hold **W** for one second and release it. Watch the next foot land as the body slows. Hold **S** and switch to **W**. Use **T** for quarter speed or **period** to inspect individual ticks. The foot readings show where the load goes.
2. Press **G** to release the moving partner’s muscles, then press it again. **Shift + G** does the same to your fighter. A recovering body needs six consecutive ticks of load through its feet, sufficient control, a high enough torso and a low vertical speed to finish standing.
3. Open **Watch example** on a fresh profile. The two Rival controllers use seed 34267. Luca takes a second hit as he rises at tick 1272 and stands at 1787. Matteo’s later recovery is interrupted at 3106. He stands again at 3903. The fight ends at 4840. Scrub to 5680 to see the final resting pose.
4. Lesson seven continues after a damaging hit. Lesson eight requires a full win. Both lessons support the other side.

## Reproduce the pressure bug

The 0.4.0 case is seed 34034, mode 2. The original release went 109 consecutive ticks without support in slot 1. [The saved pose](../tests/pressure_pose.hpp) starts at tick 2250 and includes the next 200 ticks of commands. It isolates the contact from later AI and gait changes.

Run `./tools/pressure.sh` in the Git clone to [compare the floor and opponent impulses](checks/pressure.txt) against 0.4.0. At tick 2400 the updated figure has 550.7 N of floor support. [The regression](../tests/dynamics.cpp) in `./tools/test.sh` also exchanges the slots. Compare [the measurements](checks/dynamics.txt) with [the same view at tick 2400](visual/pressure-2400.png).

## Code and recordings

Start with the [tick loop](../native/simulation.hpp), [body constraints](../native/physics/body.hpp), [contact solver](../native/physics/world.hpp) and [motor targets](../native/combat/rig.hpp). The [module guide](MODULES.md) explains load, pose and replay fields. [Validation](VALIDATION.md) covers the standard and extended samples, tests of glancing contacts between substeps, camera coverage, Mac export and known limits.

Recordings use input format 1, tuning profile 7 and `last-match-v7.misura`. Keep earlier recordings in place. Open profile 6 with 0.4.0 and profile 5 with 0.3.1. The original 0.4.0 project remains at `v0.4.0-alpha.1` in the bundle.
