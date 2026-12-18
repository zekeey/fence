# Misura 0.6.2 validation

These tests measure the rules of the game. They provide no evidence about human injury. All simulation and engine checks ran on Linux arm64 with GCC 11.4 and Godot 4.8 stable. The Mac app was cross-compiled with Zig 0.14.1 from the same source. Other platforms can differ in the last digits, which changes long duels.

## Grip, new in 0.6.2

The same mouse input in both versions, fighters apart.

| Largest error | 0.6.1 | 0.6.2 |
| --- | ---: | ---: |
| Fast circles, sword turned in the hand | 180° | 10° |
| Fast circles, wrist bend | 134° | 70° |
| Hard flicks, wrist bend | 109° | 70° |
| Hard flicks, sword turned in the hand, in flight | 108° | 57° |
| Duels between Rivals, sword turned in the hand | 141° | 11° |

A harsher [test](checks/dynamics.txt) with full-range flicks reaches 76° while the sword is still catching up, and 11° a fifth of a second after each flick.

## Requested behaviour in 0.6.1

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

[2,000 duels](checks/endurance.txt) and [2,112 setups](checks/setups.txt) all finished, each with 840 more ticks of settling. Wins were even between the two sides.

| Mode, 400 seeds | Median | Longest |
| --- | ---: | ---: |
| Rival against Rival | 28.6 s | 60.5 s |
| Hold Advance as Luca | 55.3 s | 249.0 s |
| Hold Advance as Matteo | 54.3 s | 172.4 s |
| Weighted and reinforced | 32.5 s | 77.7 s |
| Rival without contact preference | 19.6 s | 40.9 s |

- Only holding Advance can now last up to four minutes. The longest was two in 0.6.1.
- Residual overlap outside an entered region stayed at or below 0.001 mm.
- The longest a blade stayed caught was 854 ticks (3.6 s).
- 1,991 of the 2,000 duels had no unsupported upright ticks. Eight had one tick. Seed 34240 in mode 0 had 26 ticks (0.11 s) with the soles 9 mm up. Its cause was not traced.

## Focused checks

Momentum, gravity in flight, footing, braking, sweeps, grazes, friction, walls, handovers, get-ups, replay, seeking and branching all pass. See [movement](checks/dynamics.txt), [contacts](checks/live-contacts.txt), [airborne](checks/grounding.txt), [replay](checks/replay.txt), [withdrawal](checks/withdrawal.txt) and [memory checks](checks/sanitizers.txt).

The dynamics test was too slow to finish under the memory checks. The other four finished without errors.

All [92 tutorial and interaction checks](checks/lessons.txt) pass, along with poses, cameras, wounds after seeking, saved replays and the pull control.

## Mac app

[The package report](checks/misura-mac.txt) covers both architectures, signatures and file hashes. This build has not been launched on a Mac by its author. The app is ad hoc signed without Apple notarization. Intel execution is untested.
