# Misura 0.18.0 validation

These tests measure the rules of the game. They provide no evidence about human injury. From 0.12.0 the checks in `docs/checks` were run on macOS 27 on Apple silicon with Apple clang 21 and Godot 4.8 stable. The sections below from earlier versions describe runs on Linux arm64 with GCC 11.4. The two maths libraries differ in the last digits, which changes long duels: the example recording is the same up to tick 3761 and ends at 9111 on macOS instead of 7135.


## 0.18.0

These checks were run on Linux x86_64 with GCC 13.3 and Godot 4.8 stable, not on the Mac, so the example recording, `docs/checks/trace.txt` and the duel statistics differ from what the Mac gives; remake them there with `tools/test.sh` before release.

Profile 22: a stroke made by hand counts for 48 ticks after the aim stops, the wrist turns the edge to lead a fast stroke (at most 1.92 rad from rest, 0.12 rad a tick, 0.24 for a scimitar's flick), the last of any blade cuts when it moves fast with the edge in front, and fast strokes cost stamina. [`techniques.txt`](checks/techniques.txt), from clean starts against a man standing still in 54 placements: the riverso ridoppio opens the belly 20 times at 6 aim/s and 20 at 20 (9 and 0 in 0.17.0), the stramazzone 9 and 10 (2 and 0), the mandritto tondo at most 2, the fendente at most 7, the riverso tondo 15 at the slowest rate and at most 2 faster. Against the computer, 30 seeds a level: the stramazzone 5 to 9 against Apprentice and Rival, 1 to 5 against Master; the ridoppio up to 14 against Apprentice at the fastest rate, none against Master. Short flicks across the belly from out of line, 180 each: ordinary 18 (0), strong 21 (24). No cut with the last of the blade opened the ribs. Of 1394 strokes that reached him at cutting speed, none scored nothing. Walking a still blade into him from ten guards marked him never. Five seconds of circles of radius 0.4 at two turns a second leave no stamina, though tiny fast circles that the blade cannot follow cost little; slow guard moves cost under one point in two seconds. The edge leads every stroke in the air by 0.98 or more. `dynamics.cpp`: in violent swirls the longsword's edge trails its target by up to 76 degrees in flight and 4 once the hand stops turning it. `scimitar.cpp`: slow aiming leaves the edge still; fast circles turn it 111 degrees, against a reach of 110.

[`point.txt`](checks/point.txt) drives the point scheme through the events a mouse or trackpad sends and [`camera.txt`](checks/camera.txt) the still camera: turning 97 degrees either way, cutting and leaning turn the view by nothing; it turns only when he leaves the middle, at most 1 rad/s, and rests 8 degrees short of him.

## 0.17.0

Profile 21: no contact leash, steel glances off steel, steel friction 0.35 once a step, no automatic spacing, players turn by aim. Over 40 duels a level (seeds 60000 to 60039): Rival binds last a median of 97 ticks (126 with the old mechanics), the worst tenth 289 (327), the longest 1278 (1915), with 358 hits (365); Master binds 53 (66), 222 (246), 965 (1096), with 417 hits (374). Bodies came no closer than 0.70 m and every duel ended. Over 100 Master duels a lodged blade turned a median 13 degrees in the torso, 43 for the worst tenth, 80 at worst, and no impalement turned a body more than half a turn.

## 0.14.0

Profile 18: a lodged blade is held to the line of its wound. Over 100 Master duels (seeds 70000 to 70099), measured in the frame of the torso, a lodged blade turned a median 13 degrees (17 in 0.13.5), 34 for the worst tenth (61) and 69 at worst (147). No impalement turned either body more than half a turn. 22% of thrust entries came from a blade already in the body, all of them during a thrust, none into the part already pierced. `clinch.cpp`: eight drives right through within 1.5 s, palms within 2.7 mm of the grip, and the scimitar drives. `withdrawal.cpp`: a lunge left alone clears in 5.8 s (3.25 s before), a pull in 0.33 s. The example is a new duel, seed 34194. A tapped pull frees a driven blade in 0.7 to 0.85 s (0.86 s before).

## 0.13.0

Blood is drawn only and changes no result. The native tests, the Godot scenarios, the lessons, the effects check and the deliberate controls give the same results as 0.12.0. `tests/spill.cpp` plays the example: 2981 ml shed, 2971 ml on the floor, 13 ml in the air, 3.4 m² wet, 842 cells of it in the carved channels. A seek gives the same floor as playing through, and the live floor matches the replay. The tests that compare whole replies leave out the floor tiles, which each core sends only when they change.

## 0.12.0

- **Skill gap.** 800 duels a pairing, seeds 50000 to 50399, each from both sides, with `tests/skill.cpp`. Master beat Apprentice in 611 (76%, 486 before), Master beat Rival in 485 (61%, 443), Rival beat Apprentice in 506 (63%, 447). The Master wounded first in 671 of his duels with the Apprentice.
- **Deliberate controls.** A drag while holding aims and then thrusts, in both slots, with Space and with the button. The preview test covers the aims it always used. A drag no longer widens them, because a wide thrust past a guard is turned aside by the other sword where the preview shows a clear path.
- **Impaled fighters in 0.11.0.** Not part of this version; see the handoff for the measurements behind the spin.

## Clean cuts, new in 0.10.0

[The test](checks/slice.txt) cuts along every link, swings at partners in four guards from both sides, and runs whole duels.

- 255 staged cuts, at five places on each link and three angles. The two faces of every cut match, nothing moved faster than 13 m/s, and every piece came to rest above the floor.
- 128 swings took off 44 parts, up to two in one swing. The same swings with a longsword took off none. Neither did slow steering or thrusts with a scimitar.
- In 100 duels between Rivals with one of each, 123 parts came off: the waist 26 times, the head 22, arms 56 and legs 19. 48 of those ended the duel. Another 126 fast cuts did not go through, mostly because only the end of the blade caught.
- The scimitar won 149 of 200 such duels. In 0.9.0 it won 82. It is the stronger sword now.
- Opposing overlap stayed at or below 0.001 mm for the simulated shapes, with the blade and the link it is cutting left out. Pieces pass through fighters and each other.
- Aiming in wide circles for five seconds rolls the edge by 3 degrees at most.

## Picking up a sword, new in 0.10.0

- 16 of 16 staged pick-ups worked, with either hand and either weapon. The hand closed after 0.4 s at best, and he was standing again within 2.6 s.
- In 300 duels between a longsword and a scimitar, 40 sword arms came off. 20 of those fighters got their sword back, and 2 of them won. Losing the sword arm is close to losing the duel.

## The drive, from 0.9.0

[The test](checks/clinch.txt) stages the moment from both sides, with light and weighted swords, and with the sword arm gone.

- All eight drives went right through, in 0.4 to 1.7 s of pushing. Both palms stayed within 1.5 mm of the grip.
- With 25% or more of his strength left, a twist broke every push and a shove broke every set stance. The wrong answer never worked. At 18% and below nothing did.
- Holding the blade cut 1.3 s of pushing from 18 cm to 5 cm.
- With the scimitar the second hand joins as well, and the guard ends up within 6 cm of the body. Computer players hardly ever try it, because they hardly thrust with one.
- Counters add no momentum to the pair, to within 1e-6.

Between computer players of each strength, 200 duels a row:

| | Drives | Broken | Escapee won the duel |
| --- | ---: | ---: | ---: |
| Rival, Rival | 74 | 28 | 2 |
| Master, Apprentice | 62 | 18 | 0 |
| Master, Rival | 74 | 27 | 2 |

Master beat Apprentice in 116 of 200 duels, and Rival in 98.

## Injury poses, from 0.9.0

| | Leans | To the side | Walks |
| --- | ---: | ---: | ---: |
| Unhurt | 6.2 cm | -0.2 cm | 1.37 m/s |
| Right lung | 12.9 cm | +4.0 cm | 1.11 m/s |
| Left lung | 13.2 cm | -4.7 cm | 1.11 m/s |
| Stomach | 18.5 cm | -0.6 cm | 1.07 m/s |
| Liver | 10.6 cm | +4.6 cm | 1.11 m/s |
| Left kidney | 11.2 cm | -5.8 cm | 1.10 m/s |
| Heart | 11.6 cm | -1.0 cm | 1.15 m/s |
| Windpipe | 10.8 cm | -0.3 cm | 1.11 m/s |

[The pose test](checks/poses.txt) holds each injury for several seconds from both sides, without pain or blood loss. Nobody fell or overlapped. A lung or windpipe also brings heavy breathing and coughing.

## Scimitar, from 0.8.0

[The scimitar test](checks/scimitar.txt) compares both weapons with the same input, from both sides.

| Wound-up swing to the right | Longsword | Scimitar |
| --- | ---: | ---: |
| Fastest point | 8.9 m/s | 10.5 m/s |
| Time to get there | 125 ms | 79 ms |
| Ready to act again | 300 ms | 217 ms |
| Loss per cut on a still partner | 10.3 VP | 17.3 VP |
| Bleeding per cut | 0.22/s | 0.78/s |
| Thrusts that enter, of 16 | 12 | 6 |

- The losses per cut are for cuts that do not go through.
- Opposing overlap stayed at or below 0.001 mm for the simulated shapes. The drawn curve is not part of that.

## Deliberate controls, from 0.7.1

[79 checks](checks/deliberate.txt) send mouse and key events through the real input code, from both sides. The user has played it on a trackpad. The steadier aim in 0.7.2 has only been measured with simulated fingers.

| Check | Classic | Deliberate |
| --- | ---: | ---: |
| Unwanted swings in 12 quick slides of the finger | 12 | 0 |
| Swings from 40 hurried presses in 2 s | not tested | 4 |

- Frame-to-frame roughness of the aim ring in pixels, 0.7.1 to 0.7.2: 1.13 to 0.04 with a resting finger, 1.05 to 0.08 in a slow slide and 1.97 to 0.42 in a medium one. With the finger off the pad it was and is zero. After a slide of .40 the aim settles in 8 to 16 ms, and after a tiny one of .03 in about 0.2 s.
- Wound up for a quarter of a second, cuts of three lengths reached 6.1, 7.9 and 8.7 m/s. Released at once they reached 3.7, 5.2 and 6.5. The scheme waits for the wind-up.
- Against a still partner, strokes drawn clear passed within 5.3 cm of the drawn end and wounded nobody. All five strokes drawn into a body part met it. 22 of 23 drawn into steel met steel. These figures are per side.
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
| Rival against Rival | 23.2 s | 80.6 s |
| Hold Advance as Luca | 49.2 s | 141.5 s |
| Hold Advance as Matteo | 48.2 s | 168.2 s |
| Weighted and reinforced | 27.6 s | 71.2 s |
| Rival without contact preference | 16.7 s | 57.1 s |

- Two fighters can run each other through, fall and die with both blades still in. The longest such hold was 35 s.
- Residual overlap outside an entered region stayed at or below 0.001 mm.
- 1,993 of the 2,000 duels had no unsupported upright ticks, and the longest interval was 2 ticks.

## Focused checks

Momentum, gravity in flight, footing, braking, sweeps, grazes, friction, walls, handovers, get-ups, replay, seeking and branching all pass. See [movement](checks/dynamics.txt), [contacts](checks/live-contacts.txt), [airborne](checks/grounding.txt), [replay](checks/replay.txt), [withdrawal](checks/withdrawal.txt) and [memory checks](checks/sanitizers.txt).

The dynamics test was too slow to finish under the memory checks. The other nine finished without errors.

All [92 tutorial and interaction checks](checks/lessons.txt) pass, along with poses, cameras, wounds after seeking, saved replays and the pull control.

## Mac app

[The package report](checks/misura-mac.txt) covers both architectures, signatures and file hashes. This build has not been launched on a Mac by its author. The app is ad hoc signed without Apple notarization. Intel execution is untested.
