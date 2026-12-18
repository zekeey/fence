# Misura 0.6.0 validation

These tests measure the rules of the game. They provide no evidence about human injury. All simulation and engine checks ran on Linux arm64 with GCC 11.4 and Godot 4.8 stable. The Mac app was cross-compiled with Zig 0.14.1 from the same source. Other platforms can differ in the last digits, which changes long duels.

## Requested behaviour

| Request | Result |
| --- | --- |
| Less fling after pressure is released | Over 60 duels, the 99th percentile of tip speed in the 125 ms after loaded blades part fell from 8.24 to 4.53 m/s, and the median from 2.11 to 1.30 m/s. |
| Entry only point first with forward speed | [12 thrusts entered all six regions in both slots. 72 sideways, slow, shallow, edge, leaving and missed contacts did not.](checks/wounds.txt) |
| No immediate death | With no further hits, a vital torso wound took 33.5 s to kill and a vital head wound 24.8 s. No duel in the samples ended on an impact. |
| Gradual loss of a limb | Strength never falls faster than about 20 points a second. A ruined sword arm failed after 1.9 s more, having already been weakened to 42%. |
| Stumbling and recovery | After 12 thrusts into a standing figure, it staggered up to 58 cm, never fell and regained its balance every time. |
| Using the sword while down | With both legs failed, a figure still aimed and thrust, moving the point 78 cm. |

In 60 duels between Rivals there were 1.25 falls a duel. The mean vitality at a fall was 20. Four of the twelve standing thrusts went right through. A prepared thrust reached about 20 cm and a lunge about 30 cm.

## Larger samples

[10,000 duels](checks/endurance.txt) and [2,112 setups](checks/setups.txt) all finished, each with 840 more ticks of settling. Vitality, loss, strength and passages are [reconstructed independently](../tests/injury_audit.hpp) every tick.

| Mode, first 100 seeds | Median | Longest |
| --- | ---: | ---: |
| Rival against Rival | 20.77 s | 40.10 s |
| Hold Advance as Luca | 46.28 s | 103.62 s |
| Hold Advance as Matteo | 45.65 s | 95.57 s |
| Weighted and reinforced | 22.28 s | 38.05 s |
| Rival without contact preference | 13.54 s | 24.48 s |

- Residual overlap outside an entered region stayed at or below 0.001 mm.
- 9,974 of the 10,000 duels had no unsupported upright ticks. The longest interval was 48 ticks (0.2 s). Standing on a low blade, 28 mm off the floor, is not counted as flight.
- The median duel's longest hold was 236 ticks (1 s) and the 99th percentile 1,024 (4.3 s). The longest was 7,948 ticks (33 s), in a mode that holds Advance throughout. A blade left in someone after its owner is disarmed also counts.

## Focused checks

Momentum, gravity in flight, footing, braking, sweeps, grazes, friction, walls, handovers, get-ups, replay, seeking and branching all pass. See [movement](checks/dynamics.txt), [contacts](checks/live-contacts.txt), [airborne](checks/grounding.txt), [replay](checks/replay.txt), [withdrawal](checks/withdrawal.txt), [attack speed against 0.5.1](checks/attack-motion.txt) and [memory checks](checks/sanitizers.txt). The [pressure case](checks/pressure.txt) that lifted a fighter in 0.4.0 stays on the ground.

All [92 tutorial and interaction checks](checks/lessons.txt) pass, along with poses, cameras, holes after seeking, saved replays and the pull control.

## Mac app

[The package report](checks/misura-mac.txt) covers both architectures, signatures and file hashes. It has not been launched on a Mac yet. The app is ad hoc signed without Apple notarization. Intel execution is untested.
