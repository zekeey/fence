<!-- What the code did at commit 9c93dc4, read on 2027-01-01 before the rewrite of the movement. Line numbers are of that commit: some have moved a little. Where it speaks of the areas `body` and `steel`, those are the old ones. -->

RIGID BODIES: how an authored pose becomes bodies. Read only; nothing was run.

**Used in a duel or not**
- **Tests only:** core/control.cpp and core/wholebody.cpp. WholeBody is called only from control.cpp:452. Controller and Swordsman appear only in weapon.*, control.* and tests.
- **Mixed:** from weapon.cpp a duel uses `sword_def`, `give_sword` and `arm_reach`.
- **Dead in a duel:**
  - Muscles: both callers of `let_go` switch the body limp at once (rise.cpp:507, duel.cpp:991).
  - `World::help`: `helps` is filled only at weapon.cpp:1067 and in tests.
  - `Flesh::struck`: called only at tests/duel.cpp:2073.

## 1. Pose to bodies, each tick
Order in `Duel::step` (duel.cpp:1837):
1. `think` runs `Performer::step`, or `crawls` on the floor.
2. `dragged` (1863), then `solid` (1870).
3. `w.step` (1876), `meet` (1877), `after` (1897).

- **Writing.** `Performer::step` composes all `q[i], x[i]` down the tree, then `carry` (motion.cpp:1367-1373):
  `b.v = (to - b.x) / dt; b.w = qlog(as * conj(b.q)) / dt;`
  `crawls` has the same (rise.cpp:421-426). Position and rotation are not written, except when `fresh_` teleports (motion.cpp:1369).
- **Meaning.** Velocity is only "displacement still to come / dt". It is not a state, nothing in `carry` bounds its change, and the old `b.v` is discarded.
- **Arm override.** `solid` calls `Performer::bends` (solid.cpp:598), which rewrites v and w of 8 right-arm bodies and the sword (motion.cpp:788-798). It predicts the chest as `T.x + T.v * dt` (motion.cpp:763). So between think and `World::step`, every reader treats v as the coming displacement (also `part`, solid.cpp:68).
- **Moving.** `World::carry` sets `x = x_prev + v*dt`, `q = exp(w*dt)*q_prev` (touch.cpp:380-383, 437), reaching the target exactly.
- **After a halt.** `Duel::withdraw` integrates once itself, turns the arm clear, re-derives v and w, and restores x and q (duel.cpp:1820-1834). The later `clear_blades` (1919-1920) changes x and q after the step without touching v. The bridge interpolates with v and w (session.hpp:180-187), so that correction is not in the drawn in-between.

## 2. The solver and a led body
- It runs only if something is loose (physics.cpp:446). Led bodies are skipped in integrate (30), floor and wall contacts (197), velocity update (312), body pairs (touch.cpp:262-265) and grips (touch.cpp:571, 630). They get no gravity, floor, limits or contact.
- A falling man therefore passes through the standing one and his sword: "What is led is no hindrance to the others, nor they to it" (touch.cpp:262).
- **Led is not "infinitely heavy".** Joints, limits and drives test only the child: `if (bodies[J.b].led) continue;` (physics.cpp:61, 80, 137, 160, 363, 379). The correction helpers test only `inv_mass` (solve.hpp:12, 19, 25). A free child on a led parent would drag the parent. No duel path mixes them within one man today; an arms-first trial in this solver would.
- **Sweeps.** `carry` checks a led blade against led bodies in 8 looks and notes touches with impulse 0 (touch.cpp:387-436). Both must be led: `!W.led || !O.led` (390). `meet` reads these touches (duel.cpp:1363). Un-led an arm or sword and swept hits on or by it vanish.

## 3. Let go, and led again
**Let go** (`Performer::let_go`, motion.cpp:810-821) clears `on`, contacts and `led`, marks forearms and hands `own` (they then collide with his own body, touch.cpp:95-100), and sets drive targets to the present pose (unused, he is limp). It touches neither position nor velocity. There are two callers:

*Felled alive* (`fells`, rise.cpp:480-509; from `meet` duel.cpp:1569, collapse 1892, and a bridge command session.hpp:432). Runs after `w.step`, so that tick ends in the authored pose.
- Velocity is rewritten: `b.v = b.v * 0.4 + push * smoothstep(b.x.y / 1.55); b.w = b.w * 0.3;` The sword gets the hand's v and zero w (503-506).
- Continuous: x, q. Not continuous: v, w, and the joint-point velocities, since v and w are scaled differently per body.
- His fist stays shut (`clings`, `g.fast`, 498-499).

*Senseless or dead* (`after`, duel.cpp:977-990).
- x, q, v and w all carry over; v is the last tick's displacement/dt. The sword leaves the hand.

*First free tick, both cases:* gravity, floor, limits and own-body contact all start at once.
- Authored angles may lie outside the limits: `solid` widens them to whatever was wanted (solid.cpp:183). `solve_limits` then pushes them back in position.
- Body and steel overlaps part at 0.5 m/s (touch.cpp:35, 469). Floor overlap is removed in position at once (physics.cpp:278-281) and its launch speed cancelled (333-338).
- I did not measure the size of these corrections.

**Led again** (`gets_up`, rise.cpp:547-596):
1. Condition: lain 0.55 s and pelvis < 0.45 m/s, chest < 0.6 m/s, chest below 0.45 m; or 1.00 s regardless (550-551). Limb speeds are never checked.
2. `lands` sets root and yaw from pelvis and chest, rounded, and `vel = {}` (215-227).
3. `sets_out` stores the pelvis pose and each part's rotation relative to its parent, rounded to 1e-4 (116-127). No velocity is stored.
4. The same tick, `crawls` blends from that figure over 0.30 s. The first step is smoothstep(1/72), about 0.06 %.
5. The body is shifted vertically so its lowest part is on the floor (411-412). `bridles` caps joints at 19 rad/s, hips at 13 rad/s and 5 m/s (193-198). A further floor lift after it is uncapped (415-419).

- Nearly continuous: pelvis pose, relative joint rotations, sword in hand (`blade_was_`).
- Not continuous: all velocities (they drop to about zero); limb positions by whatever joint error the solver had left, since `hang` rebuilds from rotations; height, by the floor shift.

**Hands and knees to feet** (stage 4): `gets_off` runs after `crawls` in the same tick (596-599), but `figure` reads body x and q (105-107) before `World::step` moves them. The blend start is thus one tick old, which implies a small one-tick step back (inferred, not measured). It also zeroes all spring states (464-469).

**Swords.** Disarm un-leads the sword, can shift it clear of walls and floor, and sets a new velocity (duel.cpp:257-271). Taken up, it blends from where it lay over 0.20 or 0.36 s (motion.cpp:1288-1294): pose continuous, velocity not.

## 4. A caught blade
`holds_on` replaces the wanted arm with `drags` (duel.cpp:956) before `p.step`.

**Point** (`runs_through`, caught.cpp:62):
- Hand target: `c.x = c.from + c.across * left`, a world place fixed at entry plus dying leftover speed. Blade turn bends slightly after the wound, if he is neither floored nor out (74).
- The arm follows the stroke curve, then blends back over 0.24 s (87-96).
- **The last word is `solid`:** `keeps_line` solves the 12 arm numbers against 4 line conditions, 7 rounds (solid.cpp:210-289), then `bends` overwrites the arm. This is bounded by 0.60 rad per joint off the curve (288), 42 rad/s, and 11 rad/s change per tick (24, 585-590).

**Edge** (caught.cpp:117-196):
- A virtual 1.9 kg sword, spring-pulled by the arm (at most 300 N) and the wound, 8 substeps.
- `reaches` turns it into joint angles (11 rad/s cap, motion.cpp:682), then a per-joint velocity with capped change (187-193).
- The real sword follows the hand. Its actual place is never fed back into `c.x`.
- `solid` changes the result only for the other blade, his own body or the floor; the struck man is ignored (`in_him`, solid.cpp:301, 459).

**On the struck man** (`dragged`, caught.cpp:199-212): an impulse on the free body if senseless; otherwise a jolt to the Performer's springs. A living man who is falling gets only the jolt, and `gets_off` zeroes it, so a blade in him does not pull his body.

`World::lodged` is separate and needs both bodies free (find_near): in a duel, a loose sword and a fallen man.

## 5. Reusable, and in the way
**Reusable as is**
- `BodyPlan`, `JointDef` (limits, torque and speed per axis), anchors, masses (anatomy.hpp:60-90).
- `joint_angles_of`, `joint_rotation`, `qlog`, `qexp` (math.hpp).
- `World::nearest` (touch.cpp:312, private), and the swept test in `carry` with its memory of sides.
- From solid.cpp: `stands`, `learns`, `between`, `gives`. This is already a joint-space contact solve for one arm, with velocity memory `held_v` and capped change; but it is file-local, fixed to four right-arm joints, and keeps its velocity only while `held_off`.
- `solve.hpp` helpers and `force_velocity`.

**Reusable only if the limb is truly free in the solver:** `solve_drives` with `target_w` and torque caps, limit stops, floor friction. It needs a real "led" weight in joint corrections (point 2).

**In the way**
- `b.v` as displacement to come, discarded each tick.
- `led` meaning at once "authored", "no contact" and "can be hit".
- Joint state kept several times: Performer `arm_`, `aside_`, `told_`; `held_v`; `caught.joint`; `flow_`; Drive targets. None is the one truth.
- Fall and rise carrying no joint velocity.
- Authored poses allowed past the limits.
- Rounding with `whole` and `rough`, kept so a mirrored duel stays identical (e.g. caught.cpp:190). A new step must keep that property.
- Duel bodies use `drawn` joints with wider ranges than the muscle controller was tuned on (anatomy.hpp:93-95, duel.cpp:185).

## 6. What runs several times a tick
- Right arm posed at least twice: `Performer::step`, then `bends` when `solid` intervenes.
- `solid`: 1-10 looks, each up to 12 passes over shape pairs (solid.cpp:16, 414, 474). `learns` is 12 arm evaluations, usually once per look.
- `keeps_line`: 7 rounds, each one `stands` plus one `learns`, during a thrust or while the point is in.
- `arm_reach`: each pass is 10 arm evaluations and a 9x9 solve (weapon.cpp:349-389). 10 passes for a caught edge, 4 per propped arm, 30 when grabbing on the floor.
- `drags`: 8 substeps (edge only).
- `World::carry`: 8 looks over close shape pairs, only with sweeps; the two swords are swept whenever both are armed (duel.cpp:1873).
- `World::solve`: 8 substeps x 2 iterations over all joints, grips and contacts, whenever anything is loose, even one dropped sword. `find_near` is all pairs of 60 bodies, once a tick.
- `clear_blades`: up to 3 passes after a halt, trying angles in turn.

I took no timings, so I cannot say which dominates.
