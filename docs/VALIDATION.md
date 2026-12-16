# Misura 0.4.1 validation

The simulation runs at 240 Hz. The [build guide](../README.md#build-from-source) explains how to run the checks. All measurements below come from the Apple Silicon build. The largest values describe the tested runs. Other inputs, platforms and body configurations can give different results.

## The lift under pressure

In 0.4.0, Matteo went without foot support from tick 2318 through 2426 in seed 34034, mode 2. A trace of the solver showed that the opposing contact applied upward force through the held object. The floor supplied none. The new controller limits effort at the wrists and on the held object, lets the knees absorb a rise, and reaches for the ground when the soles unload. Gravity stays active.

[The comparison](checks/pressure.txt) starts **both versions from the original pose and velocities at tick 2250**, then repeats the next 200 ticks of recorded commands. The two versions follow different paths when started from the beginning of a duel.

| Slot 1 measurement | 0.4.0 | 0.4.1 |
| --- | ---: | ---: |
| Longest interval with both feet clear | 109 ticks (454 ms) | 0 ticks |
| Maximum clearance of the lowest sole | 42.336 mm | 0.000 mm |
| Clearance at tick 2400 | 41.301 mm | 0.000 mm |
| Floor load at tick 2400 | 0.0 N | 550.7 N |
| Upward impulse from the floor over ticks 2318–2426 | 0.000 N·s | 220.233 N·s |
| Upward impulse from the opposing figure over those ticks | 252.748 N·s | 79.779 N·s |

![Same camera and commands at tick 2400, with the original and updated physics](visual/pressure-2400.png)

Run `./tools/pressure.sh` in a clone of the supplied Git bundle. It compiles the [same diagnostic](../tests/pressure_compare.cpp) against the tagged release and the working source. It measures vertical momentum including the held object, accounts for gravity and measured floor load, and checks that the two opposing impulses cancel. The held objects stay clear of the ground throughout the measured interval. Both views above use the current models.

## Movement and recovery

[Movement tests](checks/dynamics.txt) cover both slots, 6,601 starting distances, four directions, braking, reversal, steering, interrupted handovers, obstructions underfoot and the pressure pose with the players exchanged.

- After one second of forward input the centre of mass was moving at 1.267 m/s. It travelled another 20.0 cm after release. In the direct reversal test the body continued 10.5 cm in the original direction before reversing after 279 ms.
- The [airborne tests](checks/grounding.txt) check gravity with muscle control on and off. A separate test raises both figures together in the original pressure pose. While the two remain in contact, the combined velocity follows gravity for all 85 ticks in each of the four equipment combinations.
- A stunned or uncontrolled fighter can still fall. Returning to standing requires six consecutive ticks of foot loading above 12% of total weight, sufficient torso height and control, and vertical speed below 0.62 m/s. The simulation checks replay and branching through a second hit during each player's recovery.

## Collision checks

The live solver uses 1–64 substeps per tick, ten joint and contact passes per substep, and additional passes for strain and residual overlap. It checks moving endpoints inside the substep to catch grazing contact even when the endpoints start and finish clear.

[Live tests](checks/live-contacts.txt) passed 2,000 fast opposing sweeps, 1,000 glancing impacts with known timing, 1,000 rotating contacts with moving forearms and palms, and 3,000 clear passes. Under sustained pressure the measured tangential slip fell from 0.42 to 0.000036 m/s in 120 ticks. Both player slots registered a single body event during an existing crossing. A [separate rigid sweep test](checks/stress.txt) compared 100,000 pairs with a reference and reported no missed or false hits.

[Per-tick sampling](../tests/scenes.hpp) checks all 20 × 20 opposing capsule pairs and enabled self contacts independently of the solver's candidate list. Connected joints, the enclosing grip and the temporary 48-tick release allowance follow the game's self-contact rules. Sampling continues through 840 ticks of settling after death. The largest residual penetration in the duel and input runs was **0.001 mm** at the reported precision. The old 500-duel check measured a peak of 0.381 mm on a smaller subset of live opposing pairs. These are end-of-tick capsule measurements. They cannot guarantee clearance between every pair of rendered triangles or at every intermediate instant.

## Continuous play

The [standard sample](checks/summary.txt) uses seeds 34000–34099. The [per-duel records](checks/matches.csv) include 1,777,375 ticks through death, 4,047 damaging hits, 1,142 live falls and 788 returns to standing. Direct damage decided 432 duels and blood loss decided 68. [Separate tests](checks/results.txt) cover simultaneous deaths. Death can interrupt a recovery. The 840 extra ticks are excluded from duel durations.

| Mode | Scenario | Finished | Median | Longest |
| ---: | --- | ---: | ---: | ---: |
| 0 | Rival against Rival | 100 | 14.05 s | 27.81 s |
| 1 | Hold Advance as Luca | 100 | 16.17 s | 71.55 s |
| 2 | Hold Advance as Matteo | 100 | 15.84 s | 50.02 s |
| 3 | Weighted handling and reinforced protection | 100 | 14.45 s | 28.70 s |
| 4 | Rival with contact preference disabled | 100 | 9.33 s | 16.42 s |

The longest 0.4.0 case, seed 34056 in mode 2, went from 226.82 seconds to 12.35 seconds. [The regression suite](checks/regression.txt) also checks a separate case where the opponent backed away indefinitely after the first fall. The updated opponent resumes its approach. In seed 36001 at a 5.25 m opening with reinforced protection, the maximum distance between the first two hits was 2.97 m.

### How much time is spent off the ground?

The upright measure counts consecutive live ticks when the pelvis is at least 0.69 m high and all ankle and toe contact points are more than 3 mm above the court. It includes stunned figures as they begin to fall. A separate whole-body measure checks all 17 body masses regardless of pelvis height. The powered-rise measure restricts this second check to downed figures with some control and upward velocity.

- All 500 standard duels stayed within the upright threshold. The largest upright clearance was 2.670 mm.
- The [extended sample](checks/endurance.txt) covers 10,000 duels including the first 500. In 9,965 duels there were no unsupported upright ticks. The longest gap lasted seven ticks (29 ms) in seed 35605, mode 0. The greatest upright clearance was 11.857 mm in a different duel, seed 35736, mode 0.
- Whole-body flight includes tumbling. The longest such interval was 39 ticks. Two duels showed whole-body flight during a powered rise, with a maximum of three ticks and 8.890 mm. Brief unloading and rebounds remain possible.
- The [opening and equipment check](checks/setups.txt) adds 2,112 duels across three difficulties, four equipment combinations, all ten Practice distances plus 5.85 m, both player slots and two input patterns. All finished. In 2,101 the feet stayed within the upright threshold. The longest gap was six ticks.
- The extended run also includes 2,400 sequences of 4,000 ticks with independent changes of input in both slots, including muscle release. The longest unsupported interval was 25 ticks. With control above 82% while standing it was one tick. The largest grip error was 2.541 mm. [Sanitizer checks](checks/sanitizers.txt) cover movement, live contacts and a smaller 12-sequence sample.

## Example and Mac app

[The recorded duel](../game/training/exchange.misura) uses two Rival controllers with seed 34267. The [event log](checks/trace.txt) records the first crossing at tick 340 and damage at 971. Luca takes another hit at 1272 and stands at 1787 with 685.9 N on the soles. Matteo takes further hits at 3106 and 3292 and stands at 3903 with 590.8 N. Death occurs at 4840 and settling ends at 5680.

All [82 Godot interaction checks](checks/lessons.txt) passed, including a loss, retry and full win in lesson eight for both slots. The tests also cover [effects after seeking](checks/effects.txt) and [replay reconstruction and rejection of damaged or incompatible recordings](checks/replay.txt).

The [Mac checks](checks/misura-mac.txt) include the ZIP hash, both binary architectures, signatures, launch, Practice, review, replacement and reopening of a saved replay. Checks with isolated preferences covered 320 poses through collapse and rewind, 3,872 camera poses, and 569 samples of visible geometry against the floor through settling. Camera checks verify projected positions and visibility flags. They do not exclude occlusion by another body. The exported game passed at 1280 × 800, 1024 × 768, 1280 × 720 and 800 × 800.

Apple Silicon execution was tested on macOS 27.3. Intel binaries were checked statically. This ad hoc signed build has no Apple notarization. Intel execution, Gatekeeper approval after download and cross-platform replay identity remain unverified. See Git release tags for earlier reports.
