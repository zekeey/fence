# Misura 0.2.0 validation

## Mac build

The game was built with Apple Clang 21.0.0, Godot 4.8 stable and matching export templates on macOS 27.3 (26C60), arm64. The project retains the supplied 4.7.2 GDExtension header. The app and native library contain both arm64 and x86_64 slices. The ad hoc signature passed `codesign --verify --deep --strict` and the [offline ZIP audit](checks/misura-mac.txt).

The packaged app launched in a normal window on Apple Silicon. Visual checks covered the title, built-in example in motion, timeline seeking, jumping to the next contact, single stepping, entering Practice and opening its live Review. The app was closed after verification. No Intel launch, downloaded-file Gatekeeper test, sound evaluation, trackpad playtest, performance study or human skill trial was performed. The package has no Developer ID signature or notarization.

Two independent headless runs of the exported app exercised saving and replacing an isolated recording, reopening it on a fresh launch, restoring the original side and rules, stepping, reverse seeking, rejecting a damaged file, falling back to the example and starting a fresh match. The engine reported a certificate-store lookup error in the restricted headless environment. The game runs offline. The interactive launch was checked separately.

The [native replay tests](checks/replay.txt) compared recorded state for each human slot with an AI partner, both AI slots, continuous rules and the example. The first contact in the example occurred at tick 140 and the point at tick 1128. Input, scoring, independent import and effects tests passed. All 40 automated lesson checks passed. The contact stress test reported zero missed, false or unresolved cases in 100,000 seeded pairs. All 200 paired AI matches finished. See the [Mac run summary](checks/misura-mac.txt).

To run the package checks from the project root after extracting the app to `outputs`, use the following commands.

```sh
python3 tools/verify_mac.py outputs/Misura-macOS.zip
codesign --verify --deep --strict outputs/Misura.app
for scenario in smoke replay-save replay-open; do
  CASE="$scenario" outputs/Misura.app/Contents/MacOS/Misura --headless --quit-after 3000 -- --qa
done
```

## Original 0.1.0 validation

The following sections are the original Linux report and playtest plan from `handoff-0.1.0`. The earlier in-memory playback limitation and absence of a Mac launch refer to that build. The visual sheet also shows the earlier build.

### Original test environment

The game runs offline on two input slots. In normal play, one receives live controls and the other receives commands based on delayed observations. The deterministic core runs at 240 Hz, uses double precision and has no dependency on a display. Rerun the suite from the source root after building the extension with `./tools/test.sh`.

The host for this pass was Linux x86_64 with Mesa 25.0.7, llvmpipe and Godot 4.7.2 in OpenGL compatibility mode. The Linux executable ran independently of the editor. A second smoke test used the PCK extracted from the actual Mac ZIP beside the Linux executable and Linux extension. It exercised starting, pausing, inspecting a prior tick, returning to live play and branching in practice. See [standalone](checks/standalone.txt) and [Mac data on Linux](checks/mac-data-linux.txt).

**Mac hardware tested: none.** The ZIP contains an ad hoc signed universal application and universal GDExtension. The [offline audit](checks/mac-package.txt) checked archive integrity, manifest, executable permission, PCK header, Mach-O slices, native entry point, code page hashes and available resource hashes. Apple Silicon and Intel launches, Gatekeeper, device handling, frame times, sound and thermal performance remain unverified. There is no Apple Developer ID signature or notarization.

## Results

| Check | Result |
| --- | --- |
| Result priority | Both slots passed threshold and score tests, including an earlier nonfatal event before a later lethal one, doubles, simultaneous lethal outcomes, the 1–2 death victory and a terminal state that cannot award more points. |
| Input and return | Held keys and wheel bursts, 83–85 and 215–217 tick boundaries, denied attacks, two ordered changes in one tick, checked lunges and fine steering passed. Closed and open fixtures change only the other pose. Both swipes and prepared launches score in clear space and stop on contact. |
| Moving X | Both slots held a single contact for 805, 814 and 805 ticks in the combined, hand-only and feet-only trials. Each trial separated with one onset. |
| Restore and reuse | A mid-draw contact restored at tick 518 and reproduced tick 1128 first blood. Simulated 30, 60, 120 and 144 Hz update groups with periodic 27-tick stalls matched the uninterrupted simulation. A counter substituted for the score policy preserved paths through the first decision. These are simulation checks. |
| Independent collision comparison | 100,000 seeded pairs, 39,427 reference hits, zero missed hits, false contacts or unresolved pairs. The independent witness uses long-double endpoint calculations, line and segment projections, speed-bounded subdivision and an analytic grazing family. 9,829 additional response paths were sampled at six times each with a minimum sampled clearance of 0.0000014845 m. No solver budget holds in this sample. |
| Presentation | Three blood modes produced identical public state over 103 batches for one seeded match. Backward seeks removed future marks, repeats retained stable counts and prior hits survived reset. See [effects log](checks/effects.txt). |
| Tutorial | [40 automated checks](checks/lessons.txt) using both slots. These cover an incomplete attempt followed by retry on each lesson, remapped F1/J/K/L controls, no wheel, successful tasks and a practice branch. The last two lessons use selected reproducible seeds. This does not measure beginner success. |

See [raw regression checks](checks/regression.txt), [stress run](checks/stress.txt), [threshold checks](checks/results.txt) and [independent import](checks/import.txt). No finite suite certifies every trajectory.

## Paired AI matches

Seeds 34000–34099 were run once per policy at equal Rival skill. The comparison switches off the agent's preference for sustained contact. Physical collisions stay enabled. A moving contact requires at least 36 ticks and over 22 mm travel of the crossing. Recontact counts subsequent onsets in a round, including short separations. Match duration includes resets. Trials were capped at 150 seconds for measurement only.

| Metric | Contact policy | Comparison |
| --- | ---: | ---: |
| Completed matches | 100 / 100 | 100 / 100 |
| Median live round | 6.888 s | 1.837 s |
| Median match | 29.446 s | 13.515 s |
| Rounds with moving contact | 385 / 385 | 43 / 408 |
| Recontacts | 2,529 | 180 |
| Swipes / quick / lunges / prepared | 121 / 163 / 483 / 136 | 239 / 312 / 33 / 275 |
| Death finishes | 64 | 7 |
| Doubles | 0 | 2 |
| Stalemates / budget holds | 0 / 0 | 0 / 0 |

The normal median match is 0.55 seconds below the desired lower bound. Lunges make up 53.5% of normal launches. Review short recontacts for chatter and check the unusually high contact rate with humans before treating this pacing as finished. [CSV](checks/matches.csv) columns are row kind, seed, policy, round count, live ticks, moving count, onsets, four cumulative launch counts, reason, winner, holds and elapsed ticks. Recompute with `python3 tools/report.py`.

[Repeated-input trials](checks/patterns.csv) used 12 seeds per side per behaviour and a single-point target. Across 24 runs, repeated swipes won twice, constant retreat won none, a stationary defence won none with one timeout, and repeated prepared attacks won 11. This is a small set of automated policies.

[Delay experiment](checks/latency.csv) used 60 timing offsets per defender, applied to the same recorded approach. At 0, 40, 80 and 120 ms of fixed delay, 55, 45, 36 and 26 blocks held for each side. Mean opponent travel was 0, 2.68, 5.09 and 7.64 cm. The changed outcomes were 0, 10, 19 and 29 per side. At 120 ms with bounded ±12 ms jitter, 25 and 27 blocks held. This is an offline timing test only.

## Tuning and known limits

- Profile 3 is in `native/combat/profile.hpp`. Times are integer ticks. Preparation opens at 84 ticks and expires at 216. A reservation uses 20 stamina after the initial 15. The simultaneous event tolerance is 0.12 ms in a tick. Events across a tick boundary are ordered by tick. The motor, proxy dimensions and AI cadence still have local constants in their respective modules.
- The solver uses finite capsule compounds, bounded yaw and pitch sweeps, separating-plane interval tests and repeated projections for crowded contact. It can hold a last verified pose on budget exhaustion. Live and replay presentation use resolved tick poses. Subtick paths are available within the solver and recomputed during restore. There is no interpolated subframe replay inspector.
- Body volumes are articulated approximations. During a tick the body sweep approximates each proxy by its centre translation. Limb surfaces, cloth and contacts at the edges of a moving sleeve can disagree. Very fast changes within one simulation tick are ordered as commands but are combined into one motor goal. The swipe history is based on ticks. Wheel rejection uses a 38-tick quiet interval and has not been tested on a real trackpad.
- Animation uses analytic limbs and a procedural gait. Sliding feet, joint intersections, imperfect hand transfers, stretched limbs near limits and clipping against walls remain possible. The free hand transfer is a pose blend. The rig, skin, cloth, lighting and local surface marks are visibly stylized. Recessed injury detail, deformable torn cloth, convincing long-lived pools, close-up material transitions and the full photorealism target are unfinished. The near camera hides the local upper body and retains the solved hand, cuff and lower arm. The clips are silent Linux game captures.
- Review is in memory for the current match. Branching discards the replaced future. The text trace has commands and reconstruction metadata. No persistent snapshot browser, full scenario-by-scenario motion inspector or platform parity validation is supplied. Trigonometric libraries and compiler differences can change threshold outcomes across platforms. Some menus and training prompts can be crowded with long custom bindings.
- Visual inspection was sampled. The complete three-pass Mac comparison, recorded hardware performance, Full versus Off frame-time comparison, opposite-side human duel and human evaluations are open. The [shot sheet](visual/index.html) identifies the changes actually inspected.

## Human playtest plan

Human participants and matches so far are both zero. On the test Mac record chip, OS, architecture, device, resolution and frame times. Play the repeated approach for one minute, then count five fresh attempts with the HUD hidden. Record whether four or more blocks succeed and when each player notices a draw. Compare early, late and cancelled draws at fixed camera positions. Alternate sides and devices.

Play at least 30 short beginner-versus-experienced matches with balanced side assignment, then a separate series of closely matched pairs. Keep score wins, deaths, doubles, durations and complaints about missed contact separate. The experienced win-rate target is 85%. Do not alter outcomes based on player history. Repeat unassisted from the opposite side with the HUD and audio off. Ask an observer to identify the initiator, start and end of each contact and the scoring movement. Preserve failing traces with the exact build and settings.
