# Misura 0.11.0 validation

These tests measure the rules of the game. They provide no evidence about human injury. All simulation and engine checks ran on Linux arm64 with GCC 11.4 and Godot 4.8 stable. The Mac app was cross-compiled with Zig 0.14.1 from the same source. Other platforms can differ in the last digits, which changes long duels.

## The three swords, new in 0.11.0

[The weapon test](checks/weapons.txt) runs each sword from both sides with the same input. [The cutting test](checks/slice.txt) covers the greatsword.

| Wound-up swing to the right | Longsword | Rapier | Greatsword |
| --- | ---: | ---: | ---: |
| Fastest point | 9.5 m/s | 8.9 m/s | 6.9 m/s |
| Time to get there | 125 ms | 142 ms | 212 ms |
| Ready to act again | 300 ms | 208 ms | 1,258 ms |

Between Rivals, 200 duels a pair:

| | First wins | Median | Parts off | Swings that took two | Wedges | Ripostes that hit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Longsword, longsword | 116 | 24 s | 90 | 0 | 265 | |
| Longsword, rapier | 93 | 22 s | 47 | 0 | 148 | 10 of 21 |
| Longsword, greatsword | 88 | 24 s | 189 | 5 | 301 | |
| Rapier, rapier | 105 | 22 s | 0 | 0 | 0 | 9 of 24 |
| Rapier, greatsword | 121 | 21 s | 114 | 2 | 193 | 23 of 53 |
| Greatsword, greatsword | 100 | 29 s | 237 | 5 | 596 | |

- **Longsword.** In 144 staged swings and 30 duels it never took more than one part in a swing, and never went past the middle of the trunk.
- **Spring.** Loads of 4, 8 and 16 N bend the point 18, 34 and 66 mm. Let go, it swings past straight and is still within a quarter of a second. Under 18 heavy downward swings of the greatsword the point gave 12 cm on average and 48 at most.
- **Riposte.** 6 of 72 timed sweeps parried a lunge, and all 6 answers landed. Holding still never earned one.
- **Edge.** Aiming in wide circles for five seconds rolls it by 6 degrees at most.
- **Overlap** stayed at or below 0.001 mm for the simulated shapes, leaving out a blade and the part it is cutting. Every blade is simulated as a thin straight line. The greatsword is drawn up to 4.6 cm wider on each side, and a bent rapier runs a few centimetres off its line. Pieces pass through fighters and each other.

## A sword in the body, new in 0.11.0

- Held, the sword turned by up to 8 degrees in the body, and 6 as the body fell. In 0.10.0 the same falls turned it by up to 140.
- Wrenched sideways with far more force than an arm has, it turned 20 and cut new gashes. Left alone, one of eight deep thrusts cut the wound 2 cm wider on the way in.
- A pull takes 0.1 to 0.2 s to clear a thrust and around 3 s after a full drive.
- Two people joined by a blade can still lift each other. The largest gap under both feet in 4,112 duels was 13 cm.

## Picking up a sword, from 0.10.0

- 24 of 24 staged pick-ups worked, with either hand and any sword. The hand closed after 0.5 s at best, and he was standing again within 2.6 s.

## The drive, from 0.9.0

[The test](checks/clinch.txt) stages the moment from both sides, with light and weighted swords, and with the sword arm gone.

- All eight drives went right through, in 0.4 to 1.1 s of pushing. Both palms stayed within 1.2 mm of the grip.
- With 25% or more of his strength left, a twist broke every push and a shove broke every set stance. The wrong answer never worked. At 18% and below nothing did.
- Holding the blade cut 1.3 s of pushing from 50 cm to 11 cm.
- The second hand joins on the rapier as well.
- Counters add no momentum to the pair, to within 1e-6.

Between computer players of each strength, 200 duels a row:

| | Drives | Broken | Escapee won the duel |
| --- | ---: | ---: | ---: |
| Rival, Rival | 34 | 6 | 2 |
| Master, Apprentice | 40 | 7 | 0 |
| Master, Rival | 45 | 11 | 0 |

Master beat Apprentice in 118 of 200 duels, and Rival in 103. The gap in skill is still much too small.

## Injury poses, from 0.9.0

| | Leans | To the side | Walks |
| --- | ---: | ---: | ---: |
| Unhurt | 6.2 cm | -0.2 cm | 1.42 m/s |
| Right lung | 12.9 cm | +4.0 cm | 1.13 m/s |
| Left lung | 13.2 cm | -4.7 cm | 1.13 m/s |
| Stomach | 18.5 cm | -0.6 cm | 1.09 m/s |
| Liver | 10.6 cm | +4.6 cm | 1.13 m/s |
| Left kidney | 11.2 cm | -5.8 cm | 1.11 m/s |
| Heart | 11.6 cm | -1.0 cm | 1.19 m/s |
| Windpipe | 10.8 cm | -0.3 cm | 1.12 m/s |

[The pose test](checks/poses.txt) holds each injury for several seconds from both sides, without pain or blood loss. Nobody fell or overlapped. A lung or windpipe also brings heavy breathing and coughing.

## Deliberate controls, from 0.7.1

[79 checks](checks/deliberate.txt) send mouse and key events through the real input code, from both sides. The user has played it on a trackpad. The steadier aim in 0.7.2 has only been measured with simulated fingers.

| Check | Classic | Deliberate |
| --- | ---: | ---: |
| Unwanted swings in 12 quick slides of the finger | 12 | 0 |
| Swings from 40 hurried presses in 2 s | not tested | 4 |

- Frame-to-frame roughness of the aim ring in pixels, 0.7.1 to 0.7.2: 1.13 to 0.04 with a resting finger, 1.05 to 0.08 in a slow slide and 1.97 to 0.42 in a medium one. With the finger off the pad it was and is zero. After a slide of .40 the aim settles in 8 to 16 ms, and after a tiny one of .03 in about 0.2 s.
- Wound up for a quarter of a second, cuts of three lengths reached 6.1, 7.9 and 8.7 m/s. Released at once they reached 3.7, 5.2 and 6.5. The scheme waits for the wind-up.
- Against a still partner, strokes drawn clear passed within 4.7 cm of the drawn end. One of 32 still caught him. All five strokes drawn into a body part met it. 22 of 23 drawn into steel met steel. These figures are per side.
- Asking for a preview changes nothing, and a duel with the scheme replays exactly.

These figures are from 0.7.1. The checks still pass.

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

Most real wounds only do part of this, so fighters last longer. The order follows how fast each injury disables a person. The times were measured in 0.7.0, before the changes to falling, and are game rules, much shorter than in life.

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
| Rival against Rival | 25.4 s | 87.6 s |
| Hold Advance as Luca | 38.7 s | 139.7 s |
| Hold Advance as Matteo | 40.1 s | 121.9 s |
| Weighted and reinforced | 27.9 s | 147.6 s |
| Rival without contact preference | 15.1 s | 84.1 s |

- Two fighters can run each other through, fall and die with both blades still in. The longest such hold was 56 s.
- Residual overlap outside an entered region stayed at or below 0.001 mm.
- 1,887 of the 2,000 duels had no unsupported upright ticks, and the longest interval was 42 ticks.

## Focused checks

Momentum, gravity in flight, footing, braking, sweeps, grazes, friction, walls, handovers, get-ups, replay, seeking and branching all pass. See [movement](checks/dynamics.txt), [contacts](checks/live-contacts.txt), [airborne](checks/grounding.txt), [replay](checks/replay.txt), [withdrawal](checks/withdrawal.txt) and [memory checks](checks/sanitizers.txt).

The dynamics test was too slow to finish under the memory checks. The other nine finished without errors.

All [92 tutorial and interaction checks](checks/lessons.txt) pass, along with poses, cameras, wounds after seeking, saved replays and the pull control.

## Mac app

[The package report](checks/misura-mac.txt) covers both architectures, signatures and file hashes. This build has not been launched on a Mac by its author. The app is ad hoc signed without Apple notarization. Intel execution is untested.
