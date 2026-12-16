# Misura 0.4.0 validation

The game runs at 240 simulation ticks per second. The checks below exercise the native solver, the Godot view and the packaged Mac game. See [build and test instructions](../README.md#build-from-source).

## Continuous play

[The 500-duel run](checks/summary.txt) covers seeds 34000–34099 with five configurations per seed. Each tick checks that the round stays at one, no reset pause occurs, vitality never increases, and the verdict agrees with a death. All 500 duels finished. Direct damage decided 424 and ongoing blood loss decided 76. Separate [rules tests](checks/results.txt) cover simultaneous deaths.

| Scenario | Completed | Median duration | Longest |
| --- | ---: | ---: | ---: |
| Rival against Rival | 100 | 12.76 s | 26.91 s |
| Hold Advance as Luca | 100 | 15.76 s | 104.18 s |
| Hold Advance as Matteo | 100 | 15.95 s | 226.82 s |
| Weighted handling and reinforced protection | 100 | 14.41 s | 26.35 s |
| Rival with contact preference disabled | 100 | 8.36 s | 19.12 s |

[The per-duel data](checks/matches.csv) includes 1,837,288 ticks through death, 3,718 damaging hits, 1,058 falls and 749 recoveries. A fall counts when a live figure enters the down state. A recovery counts when that figure regains its stance during live play. A duel can end while someone is down. The final 840 ticks of settling are checked separately and excluded from the durations above.

## A replay you can inspect

[The bundled example](../game/training/exchange.misura) uses two Rival controllers and seed 34009. Run `tests/make_trace.cpp` through `./tools/test.sh` to regenerate the command stream and [event log](checks/trace.txt).

| Tick | Seconds | Event |
| ---: | ---: | --- |
| 419 | 1.75 | First crossing |
| 1656 | 6.90 | First damaging hit, followed by Matteo’s knockdown |
| 2369 | 9.87 | Matteo regains his stance |
| 2465 and 2510 | 10.27 and 10.46 | Further damage in the same duel |
| 3688 | 15.37 | Luca takes damage |
| 3948 and 4051 | 16.45 and 16.88 | Matteo takes two more hits and dies |
| 4891 | 20.38 | End of the settling interval |

## What the physics checks cover

- [Grounding and release](checks/grounding.txt) check momentum and gravity in flight with muscle control on and off. They also check supported recovery in both player slots, resting floor load, different landings from opposite velocities and independent motion after the grip opens.
- [Contact and input](checks/regression.txt) cover sustained pressure, moving targets, passive contact, hand position, grip transfer, play at different display rates and branching from a knockdown.
- In the 500 duels, the largest measured live end-of-tick overlap between opposing equipment, or between the long moving segment and the opposing body, was 0.381 mm. The highest pelvis reached 1.023 m. The longest run without foot support with the pelvis at least 0.69 m high was 109 ticks (0.45 s). The highest chest centre of a defeated fighter at the end of settling was 0.504 m.
- The [100,000-pair sweep test](checks/stress.txt) covers the independent rigid motion helper. The articulated game uses a separate iterative contact solver with up to 12 substeps per tick.

The figures use point masses, joint constraints, capsule contacts and selected self collisions. Muscle control, damage and blood loss follow game rules. Small residual overlaps and brief periods with both feet off the ground are possible. These measurements describe the tested scenarios. They do not establish a bound for every input or every part of the visible meshes.

## Game and Mac build

The [Godot tests](checks/lessons.txt) passed all 74 checks, including lesson seven continuing through the final hit. [Markers](checks/effects.txt) were checked at all three settings across seeks. [Replay checks](checks/replay.txt) cover both player slots, recorded AI, reverse seeks and rejection of broken or incompatible files.

The [Mac report](checks/misura-mac.txt) includes the ZIP hash, architecture and signature checks, launch, review, replay replacement and reopening, and 320 sampled poses covering collapse, recovery and rewind. The app was tested on Apple Silicon with isolated preferences. The Intel executable and library were inspected but have not been run on Intel. The package is ad hoc signed and has no Apple notarization. Cross-platform replay identity and Gatekeeper launch after a browser download remain unverified.

Older validation reports and their fixtures are available in Git at their release tags. The files `mac-data-linux.txt`, `mac-package.txt` and `standalone.txt` in `checks` describe the original LINEA build.
