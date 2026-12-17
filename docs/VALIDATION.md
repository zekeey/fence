# Misura 0.5.0 validation

The simulation runs at 240 Hz. The [build guide](../README.md#build-from-source) explains how to run the checks. All measurements below come from the Apple Silicon build. The largest values describe the tested runs. Other inputs, platforms and body configurations can give different results.

## Hits, impairment and blood loss

[Focused checks](checks/wounds.txt) use both player slots, moving endpoints and side contacts, near misses, passive contact and repeated touches. The figures have simple game sensors and condition scores. These tests measure the rules implemented for Misura. They provide no evidence about human injury.

- The tests repeat an ordinary scratch 160 times for each recipient and protection setting, then test with only 0.12 VP remaining. Scratches cannot cause a death, take away control, impair a limb or add to the loss rate. A qualifying moving endpoint on a critical sensor can end the duel even when the motion would otherwise score as a scratch.
- Losing the holding arm interrupts actions through a handover. With both arms disabled the equipment falls free, and later inputs cannot cause damage with it. One disabled leg reduced measured movement from 1.43 to 0.25 m/s in the test and prevented a lunge. Two kept the fighter down.
- An [independent check](../tests/injury_audit.hpp) reconstructs each recipient's vitality and cumulative loss every tick, including the last tick. It verifies that the rate increase on release only appears once per wound, after actual entry, while the duel is still live. It checks impairments and bounded contact depth as well.
- The [recorded duel](checks/trace.txt) contains two withdrawals. The first occurs 96 ticks after contact, the second after 39 ticks. Only 95 and 38 ticks, respectively, show actual entry. The first tick registers the initial collision. The tests seek backward, restore a save and branch from inside a contact. Replaying the original inputs produces the original final state.

| During contact at tick 2960 | After release at tick 3008 |
| --- | --- |
| ![The amber marker with total loss of 1.23 VP per second](visual/wound-lodged.png) | ![The withdrawal banner with total loss of 2.54 VP per second](visual/wound-opened.png) |

In the first example, the new wound initially contributes 0.438 VP/s. The withdrawal adds 1.313 VP/s to the same player's rate without scoring a second impact. The prior rate of approximately 0.79 VP/s remains in force throughout. The HUD rounds the total to two decimals.

## The lift under pressure

In 0.4.0, Matteo went without foot support from tick 2318 through 2426 in seed 34034, mode 2. A trace of the solver showed that the opposing contact applied upward force through the held object. The floor supplied none. The new controller limits effort at the wrists and on the held object, lets the knees absorb a rise, and reaches for the ground when the soles unload. Gravity stays active.

[The comparison](checks/pressure.txt) starts **both versions from the original pose and velocities at tick 2250**, then repeats the next 200 ticks of recorded commands. The two versions follow different paths when started from the beginning of a duel.

| Slot 1 measurement | 0.4.0 | 0.5.0 |
| --- | ---: | ---: |
| Longest interval with both feet clear | 109 ticks (454 ms) | 0 ticks |
| Maximum clearance of the lowest sole | 42.336 mm | 0.000 mm |
| Clearance at tick 2400 | 41.301 mm | 0.000 mm |
| Floor load at tick 2400 | 0.0 N | 550.7 N |
| Upward impulse from the floor over ticks 2318–2426 | 0.000 N·s | 220.233 N·s |
| Upward impulse from the opposing figure over those ticks | 252.748 N·s | 79.779 N·s |

![Same camera and commands at tick 2400, with the original and updated physics](visual/pressure-2400.png)

Run `./tools/pressure.sh` in a clone of the supplied Git bundle. It compiles the [same diagnostic](../tests/pressure_compare.cpp) against the tagged release and the working source. It measures vertical momentum including the held object, accounts for gravity and measured floor load, and checks that the two opposing impulses cancel. The held objects stay clear of the ground throughout the measured interval. The image above is the original 0.4.0 to 0.4.1 comparison. The table reports the 0.5.0 recheck.

## Movement and recovery

[Movement tests](checks/dynamics.txt) cover both slots, 6,601 starting distances, four directions, braking, reversal, steering, interrupted handovers, obstructions underfoot and the pressure pose with the players exchanged.

- After one second of forward input the centre of mass was moving at 1.267 m/s. It travelled another 20.0 cm after release. In the direct reversal test the body continued 10.5 cm in the original direction before reversing after 279 ms.
- The [airborne tests](checks/grounding.txt) check gravity with muscle control on and off. A separate test raises both figures together in the original pressure pose. While the two remain in contact, the combined velocity follows gravity for all 85 ticks in each of the four equipment combinations.
- A stunned or uncontrolled fighter can still fall. Returning to standing requires six consecutive ticks of foot loading above 12% of total weight, sufficient torso height and control, and vertical speed below 0.62 m/s. In the interrupted-recovery test, seed 35904, slot 0 took a hit at tick 1594 and stood at 2452. Slot 1 was interrupted at 3085 and stood again at 3722. Replay and branching checks cover both recoveries.

## Collision checks

The live solver uses 1–64 substeps per tick, ten joint and contact passes per substep, and additional passes for strain and residual overlap. It checks moving endpoints inside the substep to catch grazing contact even when the endpoints start and finish clear.

[Live tests](checks/live-contacts.txt) passed 2,000 fast opposing sweeps, 1,000 glancing impacts with known timing, 1,000 rotating contacts with moving forearms and palms, and 3,000 clear passes. Under sustained pressure the measured tangential slip fell from 0.42 to 0.000036 m/s in 120 ticks. Both player slots registered a single body event during an existing crossing. A [separate rigid sweep test](checks/stress.txt) compared 100,000 pairs with a reference and reported no missed or false hits.

[Boundary tests](checks/boundary.txt) include 312 oblique approaches and 374,400 ticks, alternating both slots and all equipment options. Every case reached the wall, 290 included a fall and one third included a released object. No wall or floor penetration was measured to six decimal places in millimetres.

[Per-tick sampling](../tests/scenes.hpp) checks all 20 × 20 opposing capsule pairs and enabled self contacts independently of the solver's candidate list. Connected joints, the enclosing grip and the temporary 48-tick release allowance follow the game's self-contact rules. Sampling continues through 840 ticks of settling after death.

The largest **unintended residual overlap** in the duel and input runs was **0.001 mm** at the reported precision. A lodged contact deliberately permits limited entry on one pair. The check reconstructs that pair separately, verifies the actual depth against the allowance and measures residual error outside it. In the 10,000-duel sample, the largest permitted entry observed was 73.419 mm in scene coordinates. These are end-of-tick capsule measurements. They cannot guarantee clearance between every pair of rendered triangles or at every intermediate instant.

## Continuous play

The [standard sample](checks/summary.txt) uses seeds 34000–34099. The [per-duel records](checks/matches.csv) cover 1,451,288 ticks through death, 3,432 scored contacts, 691 live falls and 390 returns to standing. Direct damage decided 388 duels and blood loss decided 112. [Separate tests](checks/results.txt) cover simultaneous deaths. Death can interrupt a recovery. The 840 settling ticks are excluded from duel times.

| Mode | Scenario | Finished | Median | Longest |
| ---: | --- | ---: | ---: | ---: |
| 0 | Rival against Rival | 100 | 10.43 s | 21.19 s |
| 1 | Hold Advance as Luca | 100 | 16.54 s | 31.35 s |
| 2 | Hold Advance as Matteo | 100 | 15.34 s | 34.73 s |
| 3 | Weighted handling and reinforced protection | 100 | 10.21 s | 19.91 s |
| 4 | Rival with contact preference disabled | 100 | 5.70 s | 15.52 s |

The longest 0.4.0 case, seed 34056 in mode 2, went from 226.82 seconds to 10.80 seconds. The [regression suite](checks/regression.txt) checks a separate case where the opponent backed away indefinitely after the first fall. In seed 36001 at a 5.25 m opening with reinforced protection, the maximum separation between the first two hits was 1.81 m.

### Extended checks

The [10,000-duel sample](checks/endurance.txt) includes the first 500. It ran for 29,016,705 ticks through death, plus 8,400,000 ticks of settling. All finished, with 8,154 impact decisions and 1,846 decisions from blood loss. It recorded 13,986 falls and 8,110 recoveries. The [opening and equipment sample](checks/setups.txt) adds another 2,112 completed duels across three difficulties, four equipment combinations, all ten Practice distances plus 5.85 m, both player slots and two input patterns.

| Event | 10,000 duels | 2,112 additional duels |
| --- | ---: | ---: |
| Scratch | 21,089 | 5,140 |
| Cut | 31,785 | 6,274 |
| Point contact | 12,598 | 2,753 |
| Critical | 4,350 | 887 |
| Arm disabled | 2,384 | 549 |
| Leg disabled | 182 | 52 |
| Withdrawal | 10,556 | 2,270 |

The first four rows count distinct scored contacts. The last three measure consequences of those contacts. A point contact that clears without entering, or a duel that ends before withdrawal, will not produce a withdrawal event.

### How much time is spent off the ground?

The upright measure counts consecutive live ticks when the pelvis is at least 0.69 m high and all ankle and toe contact points are more than 3 mm above the court. It includes stunned figures as they start to fall. A separate whole-body measure checks all 17 body masses regardless of pelvis height. The powered-rise measure restricts this second check to downed figures with some control and upward velocity.

- In the 500 standard duels, 498 stayed within the upright threshold. Two had a one-tick gap. Peak clearance was 4.216 mm.
- In the extended sample, 9,959 of 10,000 had no unsupported upright ticks. Seed 35820, mode 2, had both the longest interval (ten ticks or 42 ms) and greatest upright clearance (13.010 mm). The figure was already falling at tick 3107. Its vertical velocity changed from −0.687 to −0.944 m/s by tick 3116.
- Whole-body flight includes tumbling. The longest such interval lasted 31 ticks. Two duels showed whole-body flight during a powered rise, with a maximum of two ticks and 4.221 mm.
- In the additional 2,112 duels, 2,103 stayed within the upright threshold. The longest gap was four ticks. A replay of all 54 upright intervals across the combined 12,112 duels found downward mean acceleration for every interval. The full handoff includes the CSV files and an independent replay script under `measurements`.
- A separate input stress test ran 2,400 sequences of 4,000 ticks with independent changes in both slots including muscle release. The longest unsupported interval was 17 ticks. With control above 82% while standing it was six ticks. Maximum grip error was 2.541 mm. [Sanitizer checks](checks/sanitizers.txt) cover movement, live contact, injury rules and a 12-sequence sample.

## Example and Mac app

The [example](../game/training/exchange.misura) uses seed 35304. Its first crossing is at tick 344, first damage at 1669, critical result at 4432 and end at 5272. See the [timeline](HANDOFF.md#watch-the-example).

All [82 Godot interaction checks](checks/lessons.txt) passed, including a loss, retry and full win in lesson eight for both slots. Tests also cover [effects after seeking](checks/effects.txt) and [replay reconstruction and rejection of damaged or incompatible recordings](checks/replay.txt).

The [Mac checks](checks/misura-mac.txt) include the ZIP hash, both binary architectures, signatures, launch, Practice, review, withdrawal, reverse seeking, replacement and reopening of a saved replay. Checks with isolated preferences covered 320 poses through collapse and rewind, 3,552 camera poses and 528 samples of visible geometry against the floor through settling. Camera checks verify projected positions and visibility flags. They do not exclude occlusion by another body. The exported game passed at 1280 × 800, 1024 × 768, 1280 × 720 and 800 × 800.

Apple Silicon execution was tested on macOS 27.3. Intel binaries were checked statically. This ad hoc signed build has no Apple notarization. Intel execution, Gatekeeper approval after download and cross-platform replay identity remain unverified. See Git release tags for earlier reports.
