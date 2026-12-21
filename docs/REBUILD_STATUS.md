# Rebuild status

The rebuild follows [REBUILD_PROMPT.md](REBUILD_PROMPT.md). The previous game is
not on this branch; it lives on `misura-0.18-mac` (commit `ce6f413`) and is
there for reference measurements only.

## Where it stands

Stage 1 of 9 (the articulated human body) is **partly built**. Nothing from
stages 2–9 (swords, damage, blood, organs, controls, AI, game) exists yet, and
there is no playable game or Godot project on this branch.

### Works, with tests (`tools/test.sh`)

| Part | Files | Checked by |
| --- | --- | --- |
| Deterministic maths: sin, cos, atan2, exp written from + − × ÷ √ only; swing-twist joint angles about any axis | `core/math.hpp` | `tests/solver.cpp` |
| Body plan: 29 segments (pelvis, abdomen, thorax, neck, head; shoulder girdle, upper arm, forearm, hand, fingers in two segments, thumb in two; thigh, shin, foot, toes), de Leva masses and inertia for a 75 kg, 1.78 m man, anatomical ranges and peak torques per axis, left side mirrored from the right | `core/anatomy.*` | `tests/solver.cpp` |
| XPBD rigid-body solver at 240 Hz, 8 substeps, 2 passes: ball joints with swing-twist limits, muscle drives with torque caps, force–velocity, feed-forward torque, floor contact with persistent static-friction anchors and dynamic friction | `core/physics.*` | pendulum period within 0.5 %; a body rests on the floor and carries its weight; sliding stops where μ says; elbow stops at its range; a muscle too weak to hold a forearm lets it fall; a limp body falls and settles; bit-identical reruns |
| Human in the world: spawn, pose, centre of mass, floor loads, support points, fatigue and strength scaling | `core/human.*` | `tests/solver.cpp`, `tests/body.cpp` |
| Standing balance: stance legs push the pelvis along the line from each foot's centre of pressure (Jacobian transpose), weight shared to place the overall centre of pressure from the capture point; trunk and head held upright in the world; arms in a guard, moving at a limited speed | `core/control.*` | stands 10 s, feet do not creep (0.7 mm), centre of mass within 3 cm of the middle of the feet |
| Pushes held in place | | 100 N for 0.1 s forward, backward and to the right; 1200 N knocks him down |
| Q/E leaning | | both ways without a step, head 8+ cm out (`docs/visual/lean.png`) |
| Software renderer for checks (capsules to PNG contact sheets) | `tests/sketch.hpp` | `docs/visual/*.png` |

Performance: one body costs about 0.5 ms a tick on an M6 at these settings
(two fighters ≈ 25 % of one core at 240 Hz) before any swords or damage.

### Built but not working yet (`TODO` lines in `docs/checks/body.txt`)

- **Recovery stepping.** The capture-point step is placed and the foot lands
  where aimed, but after the step he does not settle: the weight rocks between
  the feet and further steps make it worse. Pushes of 300 N fall in every
  direction; 100 N to the left falls after four steps (to the right one step
  holds it).
- **Walking** (steps toward a wanted velocity): about ten steps, then a fall.
- **Turning by stepping round**, **crouching**, **kneeling on one knee and
  rising**, **getting up from the floor** (roll, hands and knees, kneel, rise):
  the code paths exist in `core/control.cpp` and all end in a fall or never
  complete.

The next work is the step: what happens in the first 0.3 s after touchdown
(weight transfer to the new foot, the trailing foot's unloading), then
walking on top of it, then the rest of the list above.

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
