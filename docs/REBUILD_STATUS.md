# Rebuild status

The rebuild follows [REBUILD_PROMPT.md](REBUILD_PROMPT.md). The previous game is
not on this branch; it lives on `misura-0.18-mac` (commit `ce6f413`) and is
there for reference measurements only.

## Where it stands

Stage 1 of 9 (the articulated human body) is **mostly built**: he stands, takes
pushes, steps, walks slowly, turns, leans, crouches, kneels on one knee and
rises, and gets up from the floor after a fall; he cannot yet walk fast.

Stage 2 (swords in the hands) is **mostly built**: four swords, a grip that
slips and fails, steel on steel and on bodies, guards, cuts, thrusts, parries
and disarms. Picking a sword up again and seizing a blade are not done.

Nothing from stages 3-9 (damage, blood, organs, controls, AI, game) exists
yet: a cut that lands pushes, it does not wound. There is no playable game or
Godot project on this branch.

### Works, with tests (`tools/test.sh`)

| Part | Files | Checked by |
| --- | --- | --- |
| Deterministic maths: sin, cos, atan2, exp written from + − × ÷ √ only; swing-twist joint angles about any axis | `core/math.hpp` | `tests/solver.cpp` |
| Body plan: 29 segments (pelvis, abdomen, thorax, neck, head; shoulder girdle, upper arm, forearm, hand, fingers in two segments, thumb in two; thigh, shin, foot, toes), de Leva masses and inertia for a 75 kg, 1.78 m man, anatomical ranges and peak torques per axis, left side mirrored from the right | `core/anatomy.*` | `tests/solver.cpp` |
| XPBD rigid-body solver at 240 Hz, 8 substeps, 2 passes: ball joints with swing-twist limits, muscle drives with torque caps, force–velocity, feed-forward torque, floor contact with persistent static-friction anchors and dynamic friction | `core/physics.*` | pendulum period within 0.5 %; a body rests on the floor and carries its weight; sliding stops where μ says; elbow stops at its range; a muscle too weak to hold a forearm lets it fall; a limp body falls and settles; bit-identical reruns |
| Human in the world: spawn, pose, centre of mass, floor loads, support points, fatigue and strength scaling | `core/human.*` | `tests/solver.cpp`, `tests/body.cpp` |
| Whole-body coordination: from the wanted motion of every segment and the chosen centre of pressure, the joint torques that go with them (inverse dynamics of a floating body). The feet's grip bounds what is asked; twist beyond it is taken up by the upper body | `core/wholebody.*` | through everything below |
| Balance and gait: capture-point standing, recovery steps planned each tick, walking, turning, crouching, leaning, kneeling, getting up | `core/control.*` | `tests/body.cpp` (hard checks), `tests/score.cpp`, `tests/robust.cpp` |
| Four swords (longsword, rapier, scimitar, greatsword): mass, balance and inertia from their parts; a blade has a true edge, a flat and a width | `core/weapon.*` | `tests/steel.cpp` |
| Contact between blades, bodies and floor, with friction and a little ring of steel; no blade passes through another | `core/touch.cpp` | `tests/steel.cpp` |
| The grip: friction of the fist, with limits along, across, about and against the handle, that share one budget; beyond them it slips and is lost. Its strength is the fingers' and forearm's | `core/touch.cpp`, `core/human.cpp` | `tests/steel.cpp`, `tests/sword.cpp` |
| Arms that take a sword to a wanted place (inverse kinematics), one hand or two; guards, seven strokes, a parry for each | `core/weapon.*` | `tests/sword.cpp` |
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
| 350 N | 29 / 32 |
| 450 N | 29 / 32 |
| Walk at 0.4 m/s, 8 directions (at least 60 % of the distance) | 15 / 16 |
| Walk at 0.8 m/s | 9 / 16 |
| Walk at 1.2 m/s, forward and forward diagonals | 0 / 6 |
| Walk crouched | 16 / 16 |
| Turn, 30 to 180 degrees either way | 24 / 24 |
| Crouch and stand | 8 / 8 |
| Kneel on one knee and rise | 8 / 8 |
| A new walking direction each second for 9 s | 24 / 24 |
| A new facing every 1.5 s for 9 s | 21 / 24 |
| Both at once, each second | 16 / 24 |
| Reverse from 0.6 m/s | 12 / 16 |
| Get up after a fall: any direction, 1100 to 2000 N, facing anywhere | 24 / 24 |

The scorecard (`tests/score.cpp`, each scenario once) stands at 27 of 30. One body now costs about 0.2 ms a tick.

### Not working yet

- **Fast walking.** At 1.2 m/s he goes about 3 m and falls. The stance ankle
  runs out of range late in a long step; the heel has to come up and the foot
  roll over its ball, which the gait does not do.
- **Changing direction and facing together**, and hard reversals, fall in about
  a quarter to a third of trials.
- **Kneeling is slow**: about 3 s to the knee. Quicker versions fell.
- **Getting up is slow**: about 9 s from going down to standing still, where a
  fit man takes 3 or 4. Hurrying the postures made him fall; they would have to
  be searched again for speed.

### What was learned about the body

- Pushing with one leg while swinging the other cannot be done leg by leg: the
  swinging leg's reaction has to be anticipated. This took the scorecard from
  12 to 19 in one step.
- A sole holds little turning moment (about 20 N m at full weight). Asked for
  more, the planted foot spins; most falls while walking began so.
- An upright trunk drives the ankles to their stop when crouching or lowering
  on one leg; the trunk has to come forward.

### How he gets up

Six postures lead him from flat on the floor to a foot planted in front with
the hands still down: gather and roll over (two), prop on the forearms, hands
and knees, lean and tuck a leg, set its foot down. The balance controller then takes
over, straightens the trunk over foot and knee, and he rises as from a kneel.

The postures were found by a search that dropped him 40 different ways and
scored how far each candidate got him. Only the targets were searched; the
muscles, with their real limits, and the floor decide what comes of them. The
24 falls in the table are not among the 40. Thrown back down on the way, he
starts again. Limbs still pass through each other, so an arm caught under the
body does not hinder him as it would a real man; that will need another look
when bodies collide.

Kneeling became steadier on the way: his weight now rests inside the triangle
of foot, knee and toes instead of on the line between his feet.

### What the review found

Three independent reviews (December 2026) found 14 separate faults, all
confirmed by a fourth reviewer and since fixed. The ones that broke the rule that
physics decides are held by `tests/honest.cpp`:

- Muscles could give up to twice their peak torque, and full torque beyond
  their top speed.
- The floor could grip well beyond its friction, and pinned round parts that
  should roll.
- The shoulder's end stop could throw a limp arm with 400 J.
- A body placed slightly inside the floor was launched.

Balance was measured again on the corrected physics; it did not depend on them.

### Measured limits of the solver

- First-order XPBD damps a free pendulum by about 0.7 % of its energy a
  second at 8 substeps (0.2 % at 32).
- In a limp fall, end stops give up to 12° under impact and finger joints up
  to 45° and 1 cm, transiently; they recover. Energy can rise by up to 14 J
  within a tick at such an impact (a fall holds about 700 J).

## Building and checking

```bash
tools/test.sh
```

Builds `core/` with `-ffp-contract=off` (no fused multiply-add, no fast-math)
and runs every program in `tests/`, writing results to `docs/checks/`.
