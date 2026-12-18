# Misura 0.6.1 validation

These tests measure the rules of the game. They provide no evidence about human injury. All simulation and engine checks ran on Linux arm64 with GCC 11.4 and Godot 4.8 stable. The Mac app was cross-compiled with Zig 0.14.1 from the same source. Other platforms can differ in the last digits, which changes long duels.

## Requested behaviour

| Request | 0.6.0 | 0.6.1 |
| --- | ---: | ---: |
| Walking into a still fighter wounds them | 164 of 180 trials | 0 of 180 |
| Both walking at each other | 144 of 180 | 0 of 180 |
| Opening left by a thrust | 42 mm round | 21 by 3 mm slit |
| Blade thickness in collisions | 28 mm | 14 mm |
| Standing quick thrust at 1.90 m | 11 cm deep | 2 cm deep |
| Prepared thrust | 22 cm | 16 cm |
| Lunge | 32 cm | 30 cm |

[768 further walks](checks/wounds.txt) in both slots left no mark. 12 thrusts entered all six regions, and 72 sideways, slow, shallow, edge, leaving and missed contacts did not. Slow fine steering while walking still left a light scratch in 3 of 180 trials. In duels between Rivals, 56% of thrusts that entered went right through the part they hit.

A vital torso wound still takes 33.5 s to kill on its own and a vital head wound 24.8 s.

## Larger samples

[3,000 duels](checks/endurance.txt) and [2,112 setups](checks/setups.txt) all finished, each with 840 more ticks of settling. Vitality, loss, strength and passages are [reconstructed independently](../tests/injury_audit.hpp) every tick.

| Mode, 600 seeds | Median | Longest |
| --- | ---: | ---: |
| Rival against Rival | 27.6 s | 66.7 s |
| Hold Advance as Luca | 50.2 s | 111.5 s |
| Hold Advance as Matteo | 51.1 s | 126.6 s |
| Weighted and reinforced | 32.2 s | 65.1 s |
| Rival without contact preference | 19.5 s | 39.6 s |

- Residual overlap outside an entered region stayed at or below 0.001 mm.
- The longest a blade stayed caught was 766 ticks (3.2 s), down from 33 s.
- 2,990 of the 3,000 duels had no unsupported upright ticks, and the longest interval was four ticks. Standing on a low blade or guard is not counted as flight.

## Focused checks

Momentum, gravity in flight, footing, braking, sweeps, grazes, friction, walls, handovers, get-ups, replay, seeking and branching all pass. See [movement](checks/dynamics.txt), [contacts](checks/live-contacts.txt), [airborne](checks/grounding.txt), [replay](checks/replay.txt), [withdrawal](checks/withdrawal.txt) and [memory checks](checks/sanitizers.txt).

All [92 tutorial and interaction checks](checks/lessons.txt) pass, along with poses, cameras, wounds after seeking, saved replays and the pull control.

## Mac app

[The package report](checks/misura-mac.txt) covers both architectures, signatures and file hashes. This build has not been launched on a Mac by its author. The app is ad hoc signed without Apple notarization. Intel execution is untested.
