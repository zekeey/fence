# Rebuild status

The rebuild follows [REBUILD_PROMPT.md](REBUILD_PROMPT.md). The previous game is
not on this branch; it lives on `misura-0.18-mac` (commit `ce6f413`) and is
there for reference measurements only.

## Where it stands

Stage 1 of 9 (the articulated human body) is **mostly built**: he stands, takes
pushes, steps, walks slowly, turns, leans and crouches; he cannot yet walk fast,
kneel or get up. Nothing from
stages 2–9 (swords, damage, blood, organs, controls, AI, game) exists yet, and
there is no playable game or Godot project on this branch.

### Works, with tests (`tools/test.sh`)

| Part | Files | Checked by |
| --- | --- | --- |
| Deterministic maths: sin, cos, atan2, exp written from + − × ÷ √ only; swing-twist joint angles about any axis | `core/math.hpp` | `tests/solver.cpp` |
| Body plan: 29 segments (pelvis, abdomen, thorax, neck, head; shoulder girdle, upper arm, forearm, hand, fingers in two segments, thumb in two; thigh, shin, foot, toes), de Leva masses and inertia for a 75 kg, 1.78 m man, anatomical ranges and peak torques per axis, left side mirrored from the right | `core/anatomy.*` | `tests/solver.cpp` |
| XPBD rigid-body solver at 240 Hz, 8 substeps, 2 passes: ball joints with swing-twist limits, muscle drives with torque caps, force–velocity, feed-forward torque, floor contact with persistent static-friction anchors and dynamic friction | `core/physics.*` | pendulum period within 0.5 %; a body rests on the floor and carries its weight; sliding stops where μ says; elbow stops at its range; a muscle too weak to hold a forearm lets it fall; a limp body falls and settles; bit-identical reruns |
| Human in the world: spawn, pose, centre of mass, floor loads, support points, fatigue and strength scaling | `core/human.*` | `tests/solver.cpp`, `tests/body.cpp` |
| Whole-body coordination: from the wanted motion of every segment and the chosen centre of pressure, the joint torques that go with them (inverse dynamics of a floating body). The feet's grip bounds what is asked; twist beyond it is taken up by the upper body | `core/wholebody.*` | through everything below |
| Balance and gait: capture-point standing, recovery steps planned each tick, walking, turning, crouching, leaning | `core/control.*` | `tests/body.cpp` (hard checks), `tests/score.cpp`, `tests/robust.cpp` |
| Software renderer for checks (capsules to PNG contact sheets) | `tests/sketch.hpp` | `docs/visual/*.png` |

Performance: one body costs about 0.18 ms a tick on an M6 (two fighters: about
9 % of one core at 240 Hz) before any swords or damage.

### How reliable it is

`tests/robust.cpp` tries each task many times with direction, size and timing
varied. A single run of a chaotic system can be luck, so these rates are what
the gait was tuned on, by a random search; there is no separate set of trials
it was not tuned on, so expect somewhat less in new situations.

| Task | Ends standing |
| --- | --- |
| Push at the chest for 0.1 s, 150 N, 16 directions | 32 / 32 |
| 250 N | 31 / 32 |
| 350 N | 32 / 32 |
| 450 N | 27 / 32 |
| Walk at 0.4 m/s, 8 directions (at least 60 % of the distance) | 12 / 16 |
| Walk at 0.8 m/s | 10 / 16 |
| Walk at 1.2 m/s, forward and forward diagonals | 0 / 6 |
| Turn, 30 to 180 degrees either way | 24 / 24 |
| Crouch and stand | 8 / 8 |
| Kneel on one knee and rise | 0 / 8 |
| Get up after a fall | 0 / 16 |

The scorecard (`tests/score.cpp`, each scenario once) stands at 24 of 30.

### Not working yet

- **Fast walking.** At 1.2 m/s he goes about 3 m and falls. The stance ankle
  runs out of range late in a long step; the heel has to come up and the foot
  roll over its ball, which the gait does not do.
- **Kneeling.** He steps back onto the ball of the foot and goes most of the
  way down, then topples, about 4 s after setting out. The knee does not quite
  reach the floor, so the legs never brace on it. Rising is untested.
- **Getting up from the floor** (roll, hands and knees, kneel, rise): old code,
  never completes. It needs the kneel first.

### What was learned about the body

- Pushing with one leg while swinging the other cannot be done leg by leg: the
  swinging leg's reaction has to be anticipated. This took the scorecard from
  12 to 19 in one step.
- A sole holds little turning moment (about 20 N m at full weight). Asked for
  more, the planted foot spins; most falls while walking began so.
- An upright trunk drives the ankles to their stop when crouching or lowering
  on one leg; the trunk has to come forward.

### Measured limits of the solver

- First-order XPBD damps a free pendulum by about 0.7 % of its energy a
  second at 8 substeps (0.2 % at 32).
- In a limp fall, end stops give up to 12° under impact and finger joints up
  to 30° and 1 cm, transiently; they recover.

## Building and checking

```bash
tools/test.sh
```

Builds `core/` with `-ffp-contract=off` (no fused multiply-add, no fast-math)
and runs every program in `tests/`, writing results to `docs/checks/`.
