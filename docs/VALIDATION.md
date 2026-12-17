# Misura 0.5.1 validation

The simulation runs at 240 Hz. The [build guide](../README.md#build-from-source) explains how to run the checks. The largest values describe the tested runs. Other inputs, platforms and body configurations can give different results.

| Results | Where they ran |
| --- | --- |
| Attack and withdrawal comparison, 500 and 10,000 duels, 2,112 setups, 2,400 input sequences, pressure comparison, exported app | Apple Silicon, macOS 27.3 |
| Focused native tests, event log, latency, AI patterns and sanitizers | Linux on arm64, GCC 11.4 |

The two agree on every figure in the attack and withdrawal comparison and on every event tick checked in the example. They do not agree bit for bit. The 500-duel records, the last digits of the example's recorded input and the AI pattern counts differ, so use one platform when comparing files.

## Slower attacks and withdrawal

[The comparison](checks/attack-motion.txt) runs the same inputs on 0.5.0 and 0.5.1, for both player slots and both handling options. Run `./tools/attack_motion.sh` in the Git clone to repeat it.

| Standard handling | Peak tip speed, 0.5.0 → 0.5.1 | Time to 90% of travel |
| --- | ---: | ---: |
| Swipe | 9.58 → 7.49 m/s | 100 → 125 ms |
| Fine | 9.47 → 7.85 m/s | 96 → 117 ms |
| Quick thrust | 3.21 → 2.48 m/s | 133 → 175 ms |
| Prepared thrust | 5.92 → 4.59 m/s | 154 → 204 ms |
| Lunge | 2.62 → 1.98 m/s | 267 → 358 ms |

Across both handling options the reduction is 15–25%. Maximum travel stays within 7% of 0.5.0.

| Standard quick thrust, 1.90 m setup | 0.5.0 | 0.5.1 |
| --- | ---: | ---: |
| Contact speed | 2.87 m/s | 2.31 m/s |
| Clears without input | 100 ms | 379 ms |
| Clears with a pull begun 16 ticks after impact | 100 ms | 192 ms |
| Clears with a step back begun 16 ticks after impact | 100 ms | 275 ms |

The [withdrawal test](checks/withdrawal.txt) also checks that the key and wheel clear on the same tick, that each contact counts one impact and one release, and that the resistance conserves momentum, respects its force limit and never acts on a separated pair, an unattached grip or inward motion.

### Long holds

Holds in live duels last longer than in the controlled setup because both fighters keep moving. Across the 10,000 duels, the median of each duel's longest hold was 29 ticks for Rival against Rival, up from 18 in 0.5.0.

- A fighter who holds Advance without stopping can press onto the point faster than the opponent can draw it out. The longest case lasted 2,996 ticks (12.5 s), in the 2,112 setups at 5.75 m against a Master, seed 36003. In 0.5.0 the longest in that sample was 377 ticks. In a replay of this case, releasing Advance and holding Retreat from 240 ticks after contact ended it at 368 ticks.
- In 600 further AI duels a pull was requested 48 ticks into each lasting contact. The median release came 162 ms after the request, against 225 ms with no request. The slowest 5% took 742 ms or more. See [the results](checks/pull-study.txt) and [the source](../tests/pull_study.cpp).
- Blood loss continues during a hold, so these duels still finish.

## Hits, impairment and blood loss

[Focused checks](checks/wounds.txt) use both player slots, moving endpoints and side contacts, near misses, passive contact and repeated touches. The figures have simple game sensors and condition scores. These tests measure the rules implemented for Misura. They provide no evidence about human injury.

- The tests repeat an ordinary scratch 160 times for each recipient and protection setting, then test with only 0.12 VP remaining. Scratches cannot cause a death, take away control, impair a limb or add to the loss rate. A qualifying moving endpoint on a critical sensor can end the duel even when the motion would otherwise score as a scratch.
- Losing the holding arm interrupts actions through a handover. With both arms disabled the equipment falls free, and later inputs cannot cause damage with it. One disabled leg reduced measured movement from 1.43 to 0.25 m/s in the test and prevented a lunge. Two kept the fighter down.
- An [independent check](../tests/injury_audit.hpp) reconstructs each recipient's vitality and cumulative loss every tick, including the last tick. It verifies that the rate increase on release only appears once per wound, after actual entry, while the duel is still live. It checks impairments and bounded contact depth as well.
- The [recorded duel](checks/trace.txt) contains two withdrawals. The first occurs 88 ticks after contact, the second after 140 ticks. Only 87 and 139 ticks, respectively, show actual entry. The first tick registers the initial collision. The tests seek backward, restore a save and branch from inside a contact. Replaying the original inputs produces the original final state.

| Last tick of contact, 1867 | Release at tick 1868 |
| --- | --- |
| ![The amber marker with total loss of 0.94 VP per second](visual/wound-lodged.png) | ![The withdrawal banner with total loss of 1.72 VP per second](visual/wound-opened.png) |

In the first example, the new wound initially contributes 0.257 VP/s. The withdrawal adds 0.772 VP/s to the same player's rate without scoring a second impact. The prior rate of approximately 0.69 VP/s remains in force throughout. The HUD rounds the total to two decimals.

## The lift under pressure

In 0.4.0, Matteo went without foot support from tick 2318 through 2426 in seed 34034, mode 2. A trace of the solver showed that the opposing contact applied upward force through the held object. The floor supplied none. The new controller limits effort at the wrists and on the held object, lets the knees absorb a rise, and reaches for the ground when the soles unload. Gravity stays active.

[The comparison](checks/pressure.txt) starts **both versions from the original pose and velocities at tick 2250**, then repeats the next 200 ticks of recorded commands. The two versions follow different paths when started from the beginning of a duel.

| Slot 1 measurement | 0.4.0 | 0.5.1 |
| --- | ---: | ---: |
| Longest interval with both feet clear | 109 ticks (454 ms) | 0 ticks |
| Maximum clearance of the lowest sole | 42.336 mm | 0.000 mm |
| Clearance at tick 2400 | 41.301 mm | 0.000 mm |
| Floor load at tick 2400 | 0.0 N | 555.6 N |
| Upward impulse from the floor over ticks 2318–2426 | 0.000 N·s | 218.855 N·s |
| Upward impulse from the opposing figure over those ticks | 252.748 N·s | 80.063 N·s |

![Same camera and commands at tick 2400, with the original and updated physics](visual/pressure-2400.png)

Run `./tools/pressure.sh` in a clone of the supplied Git bundle. It compiles the [same diagnostic](../tests/pressure_compare.cpp) against the tagged release and the working source. It measures vertical momentum including the held object, accounts for gravity and measured floor load, and checks that the two opposing impulses cancel. The held objects stay clear of the ground throughout the measured interval. The image above is the original 0.4.0 to 0.4.1 comparison. The table reports the 0.5.1 recheck.

## Movement and recovery

[Movement tests](checks/dynamics.txt) cover both slots, 6,601 starting distances, four directions, braking, reversal, steering, interrupted handovers, obstructions underfoot and the pressure pose with the players exchanged.

- After one second of forward input the centre of mass was moving at 1.267 m/s. It travelled another 20.0 cm after release. In the direct reversal test the body continued 10.5 cm in the original direction before reversing after 279 ms.
- The [airborne tests](checks/grounding.txt) check gravity with muscle control on and off. A separate test raises both figures together in the original pressure pose. While the two remain in contact, the combined velocity follows gravity for all 85 ticks in each of the four equipment combinations.
- A stunned or uncontrolled fighter can still fall. Returning to standing requires six consecutive ticks of foot loading above 12% of total weight, sufficient torso height and control, and vertical speed below 0.62 m/s. In the interrupted-recovery test, seed 35093, slot 0 took a hit at tick 3813 and stood at 4324. Slot 1 was interrupted at 2545 and stood again at 3182. Replay and branching checks cover both recoveries.

## Collision checks

The live solver uses 1–64 substeps per tick, ten joint and contact passes per substep, and additional passes for strain and residual overlap. It checks moving endpoints inside the substep to catch grazing contact even when the endpoints start and finish clear.

[Live tests](checks/live-contacts.txt) passed 2,000 fast opposing sweeps, 1,000 glancing impacts with known timing, 1,000 rotating contacts with moving forearms and palms, and 3,000 clear passes. Under sustained pressure the measured tangential slip fell from 0.42 to 0.000036 m/s in 120 ticks. Both player slots registered a single body event during an existing crossing. A [separate rigid sweep test](checks/stress.txt) compared 100,000 pairs with a reference and reported no missed or false hits.

[Boundary tests](checks/boundary.txt) include 312 oblique approaches and 374,400 ticks, alternating both slots and all equipment options. Every case reached the wall, 290 included a fall and one third included a released object. No wall or floor penetration was measured to six decimal places in millimetres.

[Per-tick sampling](../tests/scenes.hpp) checks all 20 × 20 opposing capsule pairs and enabled self contacts independently of the solver's candidate list. Connected joints, the enclosing grip and the temporary 48-tick release allowance follow the game's self-contact rules. Sampling continues through 840 ticks of settling after death.

The largest **unintended residual overlap** in the duel and input runs was **0.001 mm** at the reported precision. A lodged contact deliberately permits limited entry on one pair. The check reconstructs that pair separately, verifies the actual depth against the allowance and measures residual error outside it. In the 10,000-duel sample, the largest permitted entry observed was 73.416 mm in scene coordinates. These are end-of-tick capsule measurements. They cannot guarantee clearance between every pair of rendered triangles or at every intermediate instant.

## Continuous play

The [standard sample](checks/summary.txt) uses seeds 34000–34099. The [per-duel records](checks/matches.csv) cover 1,641,151 ticks through death, 3,530 scored contacts, 682 live falls and 388 returns to standing. Direct damage decided 397 duels and blood loss decided 103. [Separate tests](checks/results.txt) cover simultaneous deaths. Death can interrupt a recovery. The 840 settling ticks are excluded from duel times.

| Mode | Scenario | Finished | Median | Longest |
| ---: | --- | ---: | ---: | ---: |
| 0 | Rival against Rival | 100 | 10.85 s | 21.84 s |
| 1 | Hold Advance as Luca | 100 | 18.81 s | 38.47 s |
| 2 | Hold Advance as Matteo | 100 | 19.22 s | 45.60 s |
| 3 | Weighted handling and reinforced protection | 100 | 10.48 s | 23.75 s |
| 4 | Rival with contact preference disabled | 100 | 6.07 s | 15.34 s |

The longest 0.4.0 case, seed 34056 in mode 2, went from 226.82 seconds to 16.90 seconds. The [regression suite](checks/regression.txt) checks a separate case where the opponent backed away indefinitely after the first fall. In seed 36001 at a 5.25 m opening with reinforced protection, the maximum separation between the first two hits was 1.80 m.

### Extended checks

The [10,000-duel sample](checks/endurance.txt) includes the first 500. It ran for 32,532,491 ticks through death, plus 8,400,000 ticks of settling. All finished, with 7,879 impact decisions and 2,121 decisions from blood loss. It recorded 13,590 falls and 7,874 recoveries. The [opening and equipment sample](checks/setups.txt) adds another 2,112 completed duels across three difficulties, four equipment combinations, all ten Practice distances plus 5.85 m, both player slots and two input patterns.

| Event | 10,000 duels | 2,112 additional duels |
| --- | ---: | ---: |
| Scratch | 22,223 | 4,918 |
| Cut | 30,198 | 5,975 |
| Point contact | 14,390 | 3,425 |
| Critical | 3,958 | 775 |
| Arm disabled | 2,425 | 580 |
| Leg disabled | 328 | 74 |
| Withdrawal | 12,042 | 2,950 |

The first four rows count distinct scored contacts. The last three measure consequences of those contacts. A point contact that clears without entering, or a duel that ends before withdrawal, will not produce a withdrawal event.

### How much time is spent off the ground?

The upright measure counts consecutive live ticks when the pelvis is at least 0.69 m high and all ankle and toe contact points are more than 3 mm above the court. It includes stunned figures as they start to fall. A separate whole-body measure checks all 17 body masses regardless of pelvis height. The powered-rise measure restricts this second check to downed figures with some control and upward velocity.

- In the 500 standard duels, 498 stayed within the upright threshold. The longest gap was two ticks and peak clearance was 4.351 mm.
- In the extended sample, 9,967 of 10,000 had no unsupported upright ticks. Seed 34771, mode 0, had both the longest interval (11 ticks or 46 ms) and the greatest upright clearance (13.868 mm).
- Whole-body flight includes tumbling. The longest such interval lasted 41 ticks. No duel showed whole-body flight during a powered rise.
- In the additional 2,112 duels, 2,108 stayed within the upright threshold. The longest gap was two ticks.
- A separate input stress test ran 2,400 sequences of 4,000 ticks with independent changes in both slots including muscle release. The longest unsupported interval was 10 ticks. With control above 82% while standing it was three ticks. Maximum grip error was 2.872 mm. [Sanitizer checks](checks/sanitizers.txt) cover movement, live contact, injury rules, withdrawal and a 12-sequence sample.

## Example and Mac app

The [example](../game/training/exchange.misura) uses seed 35304. Its first crossing is at tick 377, first damage at 976, critical result at 3896 and end at 4736. See the [timeline](HANDOFF.md#watch-the-example).

All 92 Godot interaction checks passed on the Mac before packaging, including a loss, retry and full win in lesson eight for both slots. That log was not kept, so [the saved one](checks/lessons.txt) still lists the 82 checks in 0.5.0. The [effects check](checks/effects.txt) was also last recorded on 0.5.0. Native tests cover [replay reconstruction and rejection of damaged or incompatible recordings](checks/replay.txt).

The [Mac checks](checks/misura-mac.txt) include the ZIP hash, both binary architectures, signatures, launch, Practice, review, withdrawal, a deliberate pull by key, remapped key and reversed wheel, reverse seeking, replacement and reopening of a saved replay. Checks with isolated preferences covered 320 poses through collapse and rewind, 3,120 camera poses and 474 samples of visible geometry against the floor through settling. Camera checks verify projected positions and visibility flags. They do not exclude occlusion by another body. The 0.5.0 app also passed at 1024 × 768, 1280 × 720 and 800 × 800. Those window sizes were not repeated for 0.5.1.

Apple Silicon execution was tested on macOS 27.3. Intel binaries were checked statically. This ad hoc signed build has no Apple notarization. Intel execution, Gatekeeper approval after download and cross-platform replay identity remain unverified. See Git release tags for earlier reports.
