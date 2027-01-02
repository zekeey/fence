<!-- What the code did at commit 9c93dc4, read on 2027-01-01 before the rewrite of the movement. Line numbers are of that commit: some have moved a little. Where it speaks of the areas `body` and `steel`, those are the old ones. -->

TRUNK, LEGS, FEET: map at 9c93dc4. Read only; nothing was run. Bare line numbers are core/motion.cpp.

**Main fact.** While a man is led, the pose is solved afresh each tick as places and rotations. Velocity is only the difference to the last pose: `b.v = (to - b.x) / dt; b.w = qlog(as * conj(b.q)) / dt;` (1370-1371; rise.cpp:423-424). World::carry then moves the body exactly there (touch.cpp:377-382, 437-438). No leg, trunk or head joint keeps an angle with its velocity. Springs exist only on a few scalar offsets upstream.

## 1. Order within one tick

**Standing** (Duel::step, duel.cpp:1837)
1. `think`: part of the stored blow goes to `p.jolt` (duel.cpp:549-551), i.e. `sway_v` and the footing velocity (motion.hpp:220).
2. The Wish is filled in turn:
   - walking and spacing, 642-652; lunge, attack, skip, 655-670
   - foul given or suffered, 679-680; hand on wound, 681
   - shove, 683; slide off the point, 689; stagger, 695
   - leg gives, 700; rising posture, 711-717
   - stroke carriage (`carried_so`, 795); coil, 923-931; `bears`, 948 (all duel.cpp)
   - **Overwrite:** `carried_so` assigns `in.bow = c.bow; in.roll…; in.sink…` in Raising, Raised and Striking/Lunging (795, 808, 818, 854). That discards what fouls, wound-pressing and rising (715) had added.
3. `Performer::step`:
   - yaw 831; vel and root 837-838; footing 843; scalar offsets 846-865
   - feet 874-1009 (skip 881, swing 896, kick 920, new step 987)
   - pelvis height and place 1021-1027; trunk, neck, head rotations 1034-1039
   - heel pitch and sinking 1045-1104; pelvis written 1105; trunk hung 1108; legs by two-bone IK 1109-1121
   - arms; then `melds` 1364, `bridles` 1365, carry 1373
4. `dragged`: a lodged blade jolts him and snaps the head (caught.cpp:210-211). This comes after `step`, so it shows next tick.
5. `solid` → `bends`: arm and sword only (758-800).
6. `w.step`. Then `meet`: snaps, buckles, fells, sinks_back, `rise = 4` (duel.cpp:1561-1577). Then `after`: unconscious → `let_go` (duel.cpp:983).

**On the floor** (`floored()`, rise 1..4; duel.cpp:575 → `gets_up`, rise.cpp:539)
- **rise < 2:** the physics solver moves him; root and vel are copied from the pelvis (549).
- **rise 2-4, `crawls` (232):**
  - posture mix 237; writhing 238; yaw, vel, root 302-314
  - hips 318-321; knees pinned 323-347; lift to floor 349
  - arms to hand props 352-376; lift 379-381
  - `melds` plus drop to floor 407-414; `bridles` plus lift 415-419; carry 426

After the fight, `withdraw` replaces `think` for standing men (duel.cpp:1603, 1814). It has no rise posture and does not advance `rise`.

## 2. What carries velocity, what is set outright

`spring()` (55-58) is critically damped: k = s², c = 2s.

| Quantity | Value / velocity | Stiffness, damping |
|---|---|---|
| weight forward | press_/press_v_ | s=28 |
| lunge | reach_/reach_v_ | s=38 out, 12 back |
| stoop | stoop_/_v_ | s=19 |
| bow, roll, sink | bow_, side_, low_ | s=30 |
| twist, nod | twist_, nod_ | s=26, 24 |
| blow on trunk | sway_/sway_v | 190, 21; cap 0.30 (859-861) |
| head knocked | snap_/snap_v_ | 210, 17; caps 0.75 rad, 14 rad/s (862-863) |
| knee gives | dip_/dip_v_ | 130, 20; 0-0.22 m (864-865) |
| balance | Footing e_/v_ | inverted pendulum, falls=3.2 /s (footing.cpp:19-50) |
| all fours | roll, pitch, drop, each with _v_ | per limb 18000 N/m, 1000 N s/m, less for hurt limbs (footing.cpp:96, 161-190) |
| root | root/vel | acceleration limit 16-20 m/s², skip 90, else in.brisk (836) |
| turning on fours | yaw/spin | acceleration limit ≤16 rad/s² (footing.cpp:118) |

**Rate-limited or eased, no velocity state:**
- yaw ±7 rad/s (831); turn_ 16 rad/s (857)
- crouch_, lean_ 11/s (846-847); limp_ 16/s (1018)
- kneel_ linear over 0.32 s (848); heel pitch 16 rad/s (1088)
- sink_ 30/s, at most 3.5 m/s down (1095-1097)

**Set outright:**
- Foot path: `vlerp(from,to,smoothstep)` with a sine height (908-910). The sine starts and ends at non-zero vertical speed.
- Kick path: a Bézier of `in.kick` (940-957). Skip hop: a sine (1023).
- Pelvis x,z (1027); all trunk and leg rotations; neck `qslerp(...,0.55)` (1038); head (1039).
- "Knees not in the floor": `height += wants` (1102), no rate limit.
- Every `lowest()` lift in rise.cpp.

## 3. Hand-overs

- **Standing ↔ kneeling:** kneel_ 0→1 in 0.32 s, then smoothstep (866). It lowers the hips 0.40 m (1024) and moves the foot homes (876-877); the feet follow as steps. Continuous.
- **Kneeling → all fours:** no such path found. Fours are reached only from the floor (rise 2→3). Getting up, all fours → kneeling is `gets_off`.
- **Blow → falling:** `let_go` clears `led`. `fells` rewrites every velocity: `b.v*0.4 + push*…; b.w*0.3` (rise.cpp:501-505). Muscles go off (507). No blend.
- **Falling → floor posture:** after ≥0.55 s and when slow, or at 1.00 s regardless (rise.cpp:550-551). `lands` sets `vel = {}` (221). `sets_out(...,0.30)` then blends joint by joint with smoothstep (555, 131-146). The physics velocities are not carried over, so the blend starts from rest.
- **rise 2→3:** posture mix over level (237); nominal 0.60 s, longer if hurt (rise.cpp:476, 531-535). The pinned props fade in through `stands_on`, level 0.55-0.85 (316). Fours restarts every tick below 0.55 (301).
- **All fours → kneeling (`gets_off`, 434-470):** `sets_out` 0.30 s in world rotations. Feet are placed outright in the stance (446); `kneel_ = 1`, `bow_ = 0.5`; all spring velocities, sway, snap and dip are zeroed. `melds` refolds the legs to blended ankles (151-175).
- **`bridles` (187):** caps hips at 5 m/s, pelvis 13 rad/s, joints 19 rad/s. Speed only, no acceleration cap. Always on in `crawls`; in `step` only after `gets_off`, until nothing holds it back.
- **rise 4→6:** kneels until 4.9, then crouch 0.9 easing out; bow +0.80 fading (duel.cpp:713-715).
- **A leg gives:** `Footing::gives` → `rise = 4; p.buckles(1.5)` (duel.cpp:700). The fall is the 0.32 s kneel plus the dip spring. Footing velocity is zeroed (footing.cpp:55).
- **Blow's push:** stored in shock_, released with τ=15 ms (duel.cpp:549).
  - Shove: 0.44 s (foul.cpp:314). Kick suffered: 0.30 s (foul.cpp:323).
  - Slide off the point: 0.34/0.42 s (duel.cpp:1577).
  - Each replaces `in.move` and keeps 20-30 % of his own wish (duel.cpp:683-692).
- **Struck while down:** `sinks_back` sets vel to 2.2 m/s outright (rise.cpp:516). At rise ≥4 it takes one off rise at once (515).
- **Kick:** starts from the foot's present place (923), and a front foot in the air is brought down in 0.09 s (925-932). Cut short, it becomes a 0.18 s step (962-969). Foot velocity is not carried at either end.
- **Skip:** both feet leave together for 0.21/0.25 s (881-893); velocity is a half-sine over 0.28 s (duel.cpp:664; duel.hpp:203). Afterwards hop_ eases at 14/s. A foot already in mid-step restarts from its place with zero progress.
- **Spawn, new bout:** `fresh_` writes x and q directly (1369).

## 4. Joint limits

Ranges are in anatomy.cpp: abdomen 95, thorax 107, neck 118, head 129, hip 255, knee 269, ankle 289, toes 301.

- **Enforced for this area only in physics:** `solve_limits` skips led bodies (physics.cpp:80). Neither motion.cpp nor rise.cpp reads `j.lo/hi`. Elsewhere in the duel's code they are read for the sword arm (arms.cpp:119, solid.cpp:183, crossed.cpp:176, duel.cpp:441).
- **Ankle:** own constant 0.52 rad, about 30° against the anatomical 32° (39, 1078). Kneeling allows the rear ankle +0.8 rad, about 76°, beyond the range. The kicking foot is exempt (1079). Plantar flexion is not checked.
- **Knee:** hinge by construction (`folded`, 21). Only the hip-ankle distance is clamped, so 150° is not enforced.
- **Hip:** no check.
- **Trunk:** no clamp on total bow, roll or turn. By my arithmetic (shares 0.45/0.72/1.0) the abdomen passes its 15° twist once |turn_+twist_| exceeds about 0.97 rad. `turn_` alone may reach 1.2.
- **Head:** extension limit 25°. The head is held level while the neck keeps 45 % of the thorax's tilt, so a bow above roughly 1.2 rad passes it. snap_ adds up to 43°.
- **Floor postures:** the written angles (rise.cpp:51-63) looked inside the ranges where I compared them, trunk and legs only. The result after props, `melds` and refolding is not checked.
- **Blends:** `melds` interpolates rotations, with no limit test.

I did not measure how often any limit is broken in play.

## 5. What else reads the results

- **Reach and spacing:** `p.root`/`vel` via `seen()` (duel.cpp:504-505), man-to-man distance (645-651), fouls (foul.cpp:291-299), the computer's judgement (duel.cpp:1010-1020).
- **Sword aiming:** thorax body in `holds`, `reaches`, `way_to` (656-695). `tip` uses root and yaw (686). Thorax velocity: solid.cpp:314 drops the contact solver for that man if it moves over 0.25 m in a tick.
- **Blade contact:** solid.cpp:454-471 takes both men's parts at b.x + b.v·u. crossed.cpp:92 predicts with `p.vel`.
- **Hit places:** capsules of every led segment in `carry` (touch.cpp:387-436), then `meet`. Also `on_him`, `place_near`, `press_at` (hurt.cpp:44-181). A kick aims at the other's pelvis from his own hip (foul.cpp:185-194).
- **Balance:** `footing.unsteady()` changes speed and steadiness (duel.cpp:695, 704).
- **Free arm and falls:** lagged body places feed the next Wish (foul.cpp:142-169; hurt.cpp:292). On `let_go`, b.v/b.w become real physics velocities, so any pose jump becomes an impulse, damped only in `fells`.
- **Feet planted:** `planted()` is read only by tests and tools (tests/duel.cpp:1658, 2150; tools/physics/score.cpp:152, 182). `steps` drives the footfall sound (game/main.gd:908).
- **Bridge:** writes every body's x and q (session.hpp:199), plus yaw, faces, rise, unsteady, gave. Between ticks it rewinds with `b.x -= b.v * back` (session.hpp:186), so b.v must stay equal to the last displacement.
- **Camera (game/main.gd:1189):** follows pelvis bones 0. First person follows head bone 4 (1255) and `rise` (1258). Heading comes from the line between the men or `faces`. Positions are smoothed at 7/s, first person 14/s.
- **Replay hash:** mixes root, vel, yaw, steps and `Performer::digest` (duel.cpp:1770; motion.hpp:256). sway_, snap_, dip_, kneel_, sink_ and the feet are not in that digest.

## Not determined
- The actual size of the jumps at each hand-over.
- Whether `gets_off`'s snapshot being one tick old shows. It reads the bodies before that tick's carry (rise.cpp:596-599).

