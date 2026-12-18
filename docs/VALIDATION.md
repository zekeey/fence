# Misura 0.8.0 validation

These tests measure the rules of the game. They provide no evidence about human injury. All simulation and engine checks ran on Linux arm64 with GCC 11.4 and Godot 4.8 stable. The Mac app was cross-compiled with Zig 0.14.1 from the same source. Other platforms can differ in the last digits, which changes long duels.

## Scimitar, new in 0.8.0

[The scimitar test](checks/scimitar.txt) compares both weapons with the same input, from both sides.

| Wound-up swing to the right | Longsword | Scimitar |
| --- | ---: | ---: |
| Fastest point | 8.9 m/s | 10.5 m/s |
| Time to get there | 125 ms | 79 ms |
| Ready to act again | 300 ms | 217 ms |
| Loss per cut on a still partner | 10.3 VP | 17.0 VP |
| Bleeding per cut | 0.22/s | 0.71/s |
| Thrusts that enter, of 16 | 12 | 6 |

- In 200 duels between Rivals with one of each, the scimitar won 88. A sample of 80 had 151 sabre cuts, of which 19 reached an organ.
- Opposing overlap stayed at or below 0.001 mm for the simulated shapes. The drawn curve is not part of that.
- The example duel with two longswords is identical to 0.7.2, command for command.
- The large samples below were not repeated. They use longswords only.

## Deliberate controls, from 0.7.1

[71 checks](checks/deliberate.txt) send mouse and key events through the real input code, from both sides. The user has played it on a trackpad. The steadier aim in 0.7.2 has only been measured with simulated fingers.

| Check | Classic | Deliberate |
| --- | ---: | ---: |
| Unwanted swings in 12 quick slides of the finger | 12 | 0 |
| Swings from 40 hurried presses in 2 s | not tested | 4 |

- Frame-to-frame roughness of the aim ring in pixels, 0.7.1 to 0.7.2: 1.13 to 0.04 with a resting finger, 1.05 to 0.08 in a slow slide and 1.97 to 0.42 in a medium one. With the finger off the pad it was and is zero. After a slide of .40 the aim settles in 8 to 16 ms, and after a tiny one of .03 in about 0.2 s.
- Wound up for a quarter of a second, cuts of three lengths reached 6.1, 7.9 and 8.7 m/s. Released at once they reached 3.7, 5.2 and 6.5. The scheme waits for the wind-up.
- Against a still partner, strokes drawn clear passed within 5.3 cm of the drawn end and wounded nobody. All five strokes drawn into a body part met it. 22 of 23 drawn into steel met steel. These figures are per side.
- Asking for a preview changes nothing, and a duel with the scheme replays exactly.

The duel simulation is the same as in 0.7.0, so the results below still stand.

## Organs, from 0.7.0

[The organ test](checks/organs.txt) ruins one part at a time, opens the wound and leaves the fighter alone.

| Ruined part | Falls | Passes out | Dies |
| --- | ---: | ---: | ---: |
| Brain | at once | at once | 5 s |
| Upper spine | at once | at once | 7 s |
| Heart | 4 s | 10 s | 18 s |
| Lower neck cord | at once | 106 s | 110 s |
| Aorta | 7 s | 11 s | 15 s |
| Right carotid | 7 s | 17 s | 19 s |
| Left carotid | 7 s | 17 s | 19 s |
| Vena cava | 7 s | 21 s | 24 s |
| Chest cord | at once | 119 s | 124 s |
| Airway | 42 s | 61 s | 68 s |
| Right lung | 58 s | 73 s | 76 s |
| Left lung | 60 s | 76 s | 78 s |
| Liver | 1 s | 44 s | 46 s |
| Spleen | 39 s | 49 s | 51 s |
| Right kidney | 1 s | 58 s | 60 s |
| Left kidney | 1 s | 58 s | 60 s |
| Stomach | 1 s | 79 s | 83 s |
| Lumbar nerves | 1 s | 127 s | 132 s |
| Bowel | 77 s | 96 s | 99 s |

Most real wounds only do part of this, so fighters last longer. The order follows how fast each injury disables a person. The times are game rules, much shorter than in life.

- Nine organ volumes fall within adult human ranges. All 19 parts stay at least 7 mm under the skin in six poses.
- 6,000 random blades match a walk along the blade in 0.1 mm steps to within 0.10 mm.
- 38 passages did no harm at rest, on the way out or when pushed back through the same channel.
- In 400 duels between Rivals, blades cut a lung 381 times, the bowel 167, the heart 155, the liver 129 and the brain 16.

## Grip, from 0.6.2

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

Organs now decide how long a body or head wound takes to kill.

## Larger samples

[2,000 duels](checks/endurance.txt) and [2,112 setups](checks/setups.txt) all finished, each with 840 more ticks of settling. Wins were even between the two sides.

| Mode, 400 seeds | Median | Longest |
| --- | ---: | ---: |
| Rival against Rival | 25.2 s | 109.4 s |
| Hold Advance as Luca | 51.3 s | 250.7 s |
| Hold Advance as Matteo | 51.6 s | 174.7 s |
| Weighted and reinforced | 29.2 s | 110.1 s |
| Rival without contact preference | 18.2 s | 47.8 s |

- Two fighters can run each other through, fall and die with both blades still in. The longest such hold was 27 s.
- Residual overlap outside an entered region stayed at or below 0.001 mm.
- 1,985 of the 2,000 duels had no unsupported upright ticks, and the longest interval was six ticks.

## Focused checks

Momentum, gravity in flight, footing, braking, sweeps, grazes, friction, walls, handovers, get-ups, replay, seeking and branching all pass. See [movement](checks/dynamics.txt), [contacts](checks/live-contacts.txt), [airborne](checks/grounding.txt), [replay](checks/replay.txt), [withdrawal](checks/withdrawal.txt) and [memory checks](checks/sanitizers.txt).

The dynamics test was too slow to finish under the memory checks. The other five finished without errors.

All [92 tutorial and interaction checks](checks/lessons.txt) pass, along with poses, cameras, wounds after seeking, saved replays and the pull control.

## Mac app

[The package report](checks/misura-mac.txt) covers both architectures, signatures and file hashes. This build has not been launched on a Mac by its author. The app is ad hoc signed without Apple notarization. Intel execution is untested.
