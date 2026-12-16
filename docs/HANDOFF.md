# Misura 0.4.0 handoff

Use the [README](../README.md) for controls and build steps. The release is on `main` at `v0.4.0-alpha.1`. The [current design](BRIEF.md) calls for one uninterrupted duel through death.

## Check the change in game

1. Open **Watch example** on a fresh profile. At 6.90 seconds Matteo loses his balance. He recovers at 9.87 seconds and the fight continues. The last hit lands at 16.88 seconds. Drag the timeline back across the fall and orbit the camera.
2. Open **Practice** and choose a moving partner. Press **G** to cut the partner’s muscle power, then press it again to restore control. Repeat with **Shift + G** for your own fighter. Try different directions of travel. Watch the foot support and balance readings.
3. Try tutorial lesson seven. The first damaging hit leaves the lesson running with the same fighters and injuries. Lesson eight is a complete duel against Rival.

## Code and recording changes

The native simulation updates the bodies throughout movement, impact, recovery and death. Start with [the physics solver](../native/physics/world.hpp), [body constraints](../native/physics/body.hpp) and [tick loop](../native/simulation.hpp). The renderer consumes the resulting joint positions. The [module guide](MODULES.md) covers the host and recording interfaces.

Recordings use input format 1 and tuning profile 6. Earlier files stay in place. To reopen a profile 5 save, use 0.3.1. The old release notes and tests remain in the bundle under the earlier release tags. The full milestone log through 0.3.1 is available with `git show v0.3.1-alpha.1:docs/HANDOFF.md`.

See [validation](VALIDATION.md) for the Mac build checks, automated runs and remaining limits. Further manual testing should focus on the feel of recovery when another hit interrupts it and on performance on Intel hardware.
