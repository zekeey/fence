<!-- What the code did at commit 9c93dc4, read on 2027-01-01 before the rewrite of the movement. Line numbers are of that commit: some have moved a little. Where it speaks of the areas `body` and `steel`, those are the old ones. -->

MAP OF THE SWORD ARM (read only, nothing run). M=core/motion.cpp, D=core/duel.cpp, S=core/solid.cpp, C=core/crossed.cpp, K=core/caught.cpp, R=core/rise.cpp, H=core/duel.hpp, MH=core/motion.hpp.

`ArmPose` = 4 joint vectors + chest `turn` + `tip`, `roll` of the handle (MH:23-30). `now()` is the arm as it is; `told()` is that minus `aside_`, the self-avoidance (MH:234-236).

## 5. Call order, `Duel::step` D:1837
1. `was[]=p.now()` for both, 1847; `seen()`, `comes()`, 1848-1852.
2. `think` for man 0, then man 1 (1858). After a halt: `withdraw` (1853). Inside `think`:
   - `flow_.watch(told())` 559
   - `begin` 602/609
   - `wards_…/rest_` 763-790, `aim` 793
   - the `switch` that writes `in.arm` 797-922
   - `lets_` 933-945
   - `sword_for_foul` 946, `holds_on` 947, `bears` 948
   - `p.step` 949
3. `dragged` 1863, `fouls()` 1868 (may disarm), `openings()` 1869.
4. `solid(was)` 1870, which ends in `p.bends` S:598.
5. `w.step()` 1876: only here do led bodies move (`World::carry`, touch.cpp:377).
6. `meet()` 1877: may stop, wound, disarm, fell, catch.
7. `after()` 1897: death lets go. `clear_blades()` 1920, only after the fight.

## 1. Writers, in order
| Where | Reads | Writes | Velocity memory |
|---|---|---|---|
| `rest_` D:768-789 | cursor, `p.tip`, other's body | guard pose | on the point only (`point_v_`) |
| `switch` D:797-922 | `from`, `swing`, `up_`, `rest_` | `in.arm` | none, except ArmFlow and `wards` |
| `ArmFlow::step` M:637 | own `at_`, `v_` | 15 numbers, cubic to rest at the goal | yes |
| `wards` C:184 | `comes`, `found_`, `told()` | all | yes, via `flow_.goes` |
| `lets_` D:933-945 | `flow_.goes` | adds a fading offset | carries old speed |
| `sword_for_foul` foul.cpp:267 | `shown()` | mix toward a thrown-wide pose | no |
| `drags` K:115 (edge caught) | wound, arm | 4 joints through `reaches` M:668 | yes, `caught.joint` |
| `runs_through` K:62 (point caught) | `swing`, `caught.out` | all | sword and line only, not joints |
| `turn_` M:857 | `in.arm.turn` | chest turn; `twist_` is added at 1032 | `turn_` no, `twist_` yes |
| sword arm M:1252-1283 | `in.arm`, body | `arm_[0]`, `aside_`, `tip_`, `roll_` | position only |
| sword in hand M:1283-1299 | `in_hand`, `loose_*` | `sword_q`, `sword_x` | no |
| free arm M:1323-1336 | `in.left*`, idle pose | `arm_[1]` | no |
| `melds`/`bridles` M:1364-1365 | `was_` | whole figure and sword | no |
| `solid` S:294 | `was`, `p.now()`, both bodies | joints only | yes, `held_v`, `off_goes` |
| `bends` M:758 | the solved pose | `arm_[0]`, arm and sword `v`,`w` | no |
| `clear_blade` M:714 (after the fight) | other man | turns bodies at the shoulder, `arm_[0][1]` | no |

The output is a body velocity derived from a pose: `b.v = (to - b.x) / dt` (M:1370, M:785). `tip_` and `roll_` are assigned directly (M:1281-1282). `solid` never changes the chest.

Side effects:
- `bends` updates neither `aside_` nor `told_`, so contact deflection enters next tick's `told()`.
- The free arm is kept off the sword arm and blade as they were before `solid` (M:1220, 1333).
- All three swords are one-handed (`off`=0, weapon.cpp:9-14), so the two-handed branch M:1300-1322 is unused by them.

## 2. Limits
**Told pose**
- ArmFlow: point 24 m/s, hand 6.5 m/s, blade 27 rad/s, ×1.6 hurried (MH:38-40). These set only the duration (M:614-615); they are not caps. Starting speed is clamped to ±14 (begin), ±9 (thrown), ±25 rad/s for joints and ±6 for turn/tip/roll (goes_on).
- `wards`: joint 24 rad/s and 800 rad/s² (C:12, 218-219); chest 16 rad/s, 1600 rad/s² (C:230-232); tip/roll 10 rad/s (C:234).
- `reaches`: 11 rad/s (M:682). `drags`: joint speed changes at most 4, later 1.2 rad/s per tick (K:186-189), i.e. 960 and 288 rad/s².
- Guard point 6.5 m/s (D:769).

**`Performer::step`**
- Chest 16 rad/s (M:857), no acceleration limit.
- `aside_`: 12 rad/s plus however fast the told pose moves (M:1264-1266); hand offset 0.6 m/s and 4 rad/s (M:1271).
- Free arm: 9 rad/s (M:1152); sent hand `left_quick`, default 20, wound 8, wrist 7, fouls up to 28; fingers 14 (M:1156); self-avoidance 12 (M:1245); stooping 11 (M:1353).
- `bridles`: joints 19, hips 13 rad/s, 5 m/s (R:193-198). Crawling arms 13 rad/s (R:367).

**`solid`**
- Coming back when held off: 26 rad/s, 1400 rad/s² (S:26, 376-377); point 30/24/16 m/s (S:396); point speed change 5 m/s per tick (S:27, 406).
- Final: 42 rad/s, and 11 rad/s change per tick (2640 rad/s²), ×3 on leaving a thrust's line (S:24, 585-590).
- Line correction up to 0.60/0.40 rad in one tick (S:288), before that final cap.

**Gaps and overrides**
- Raising, Striking, Recovering, Guarding, Hurt and Skipping have no joint speed or acceleration limit. `p.step` does `arm_[0][k] = in.arm.a[k]` (M:1261). `solid` leaves without its final cap if nothing was touched: `if (!M.held_off && !F.pushed && !draws_out && !F.leads) { M.lets_be(); continue; }` (S:579). Thrusts on their line do get the cap; free cuts do not.
- `wards`' limits can be exceeded later by `sword_for_foul`, `aside_`, and `solid`.
- `solid`'s final cap can be exceeded by `bends`, which then adds up to 0.04 rad of self-avoidance (M:782; 9.6 rad/s). `held_v` was stored before that (S:592).
- Chest limiting (M:857) is not compensated in the arm, so the hand shifts when it bites.

## 3. State kept between ticks
- **Performer** (MH:238-271): `arm_[2][4]`, `fingers_`, `aside_`, `told_`, `hand_off_`, `hand_round_`, `turn_`, `tip_`, `roll_`, `twist_`/`twist_v_`, `seized_`, `loose_x_`, `loose_q_`, `lay_`, `melds_`, `was_`, `blade_was_`, `blade_off_`, `bridled_`, `blade_low_`, `prop_arm_`, `grabs_`.
- **ArmFlow** (MH:54-58): `at_`, `v_`, `left_`, `was_`, `goes_`, `known_`.
- **Combatant, for `solid`** (H:276-289): `held_off`, `held_v`, `barred`, `drawn_back`, `leans`, `thrusts_along`, `tip_was`, `tip_goes`, `asked`, `asks`, `off_line`, `off_goes`, `led`, `in_him`, `in_him_for`.
- **Combatant, other**: `from`, `via`, `swing` (H:302-303), `caught` (H:381), `close` (H:394), `rest_`, `point_`, `point_v_`, `stray_`, `astray_`, `parry_drift_`, `lets_`, `carries_on_`, `finds_`, `found_`, `founds_`, `up_`, `give_`, `give_v_`, `flow_` (H:469-518).
- The digest (D:1769-1792) omits `flow_`, `lets_`, `from`, `rest_`, `up_`, `off_line`, `off_goes`, `asked`, `tip_was`. A difference there shows only once it reaches a body.

## 4. Changes of source
`go()` sets `from = p.told()` (D:196): position is continuous, speed is not kept unless stated.

| Moment | Blend |
|---|---|
| Parry begins | `flow_.begin` D:374, keeps joint speed (±14); then `wards` limits |
| Finding the blade | `finds_` in over 0.06 s, out over 0.16 s (C:191) |
| Parry ends | `flow_.begin` to `rest` D:877, keeps speed |
| Parry to answer | `lets_`, at most 5 rad/s, fades in 0.10 s (D:195, 933) |
| Guard to raising | `mix(from, ready, up)`; speed dropped. A plain raise starts at non-zero speed (D:803) |
| Raising cancelled | `in.arm = from` (D:811, 824): arm stands one tick, then smoothstep |
| Raised to stroke | `swing.at(progress)`; an answer blends over the first 32 % (D:852) |
| Stroke ends, or breaks through | `mix(from, rest, smoothstep)` D:899; speed dropped |
| Stroke stopped | `flow_.thrown` D:215 (−0.26 to −0.38 of speed) plus `lets_` over 0.05 s (D:936). Its `goes_` was measured at that tick's start, so it is a tick old |
| Beaten down | via `low`, flow stopped (D:224, 882), plus `lets_` |
| Hurt | 80 % toward rest, plus `lets_`; then Guarding's first-order `mix(now, rest, k)` (D:889, 915): speed step |
| Skipping | smoothstep from `from` (D:894) |
| Held off, then free | `held_v` with the return limits (S:370-378), until within 0.002 rad (S:597). `flow_` meanwhile runs on from its own `at_`, not the real arm |
| On/off a thrust's line | On: critically damped offset, 38/s (S:233-240). Off: one tick at `held_v` (S:369), then held-off return; if Beaten/Hurt, straight to the wanted pose |
| Edge caught | `caught.joint` starts from the arm's speed (K:188) |
| Point caught | stroke dies away, then smoothstep to `swing.ready()` (K:87-96) |
| Comes out | `flow_.goes_on` (K:111); if edge and still in the stroke, `eases` over 0.16 s (D:967) |
| Hand to a wound | free arm only, rate-limited from where it is; `twist_` turns the chest, hence the sword shoulder too. Release: `ease_arm` |
| Sword taken up | sword glides from where it lay in 0.20 s, 0.36 s kneeling (M:1289); `solid` skips him meanwhile (MH:200, S:312). On the floor: `sets_out` 0.22 s (R:587) |
| Sword lost | body freed with a set velocity (D:257-271); arm eases to `bare_arm`, `aside_` zeroed (M:1339) |
| Falls | `let_go` frees all; body speeds ×0.4 plus push (R:497-505) |
| Lands, gets off hands | `sets_out` 0.30 s each (R:555, 435), smoothstep from rest, then `bridles`; flow stopped (R:604) |
| Dies | `let_go` D:983 |
| New bout | placed, not moved (`fresh_`, M:1369) |
| Halt | exponential to `lowered`, at most 7/s (D:1626); `clear_blades` up to 3° a tick at first, later 90° (D:1797-1805) |

## 6. What the rules read back
- **Hits**: `w.touches` from the swept bodies give segment, place, direction, blade line and speed (D:1363-1382), passed to `flesh.blow` (D:1527). So body `v`,`w` must truly describe the tick's path.
- **Timing is not read from the arm**: `through()` is `progress = t/run_` (H:412, D:792); `should()` is `lands*run_/runs()` (H:420). `lands` uses a measured table (`sooner`, core/meets.inc; D:490-498). A layer that lags the stroke makes `tells`, `swings`, perfect parries and that table wrong. **This is the main risk.**
- **Prediction**: `comes()` assumes the arm follows `swing.at(u)` exactly (C:38-47).
- **Parry**: steel met by touch, or blades within 0.020 m, 0.040 m if he was looking for it (D:15, 1394-1396), or `bars_arm`. Also needs `B.t > parry_sets` (0.03 s), right side, facing (D:1392-1408). Blocks use where on the blade, `on < 0.55` (D:1411).
- **Perfect**: parry age and aim only (D:1436-1437).
- **Disarm**: `wrenched` uses how far along each blade they cross (D:1347-1351). Other disarms: broken guard (1473), strong hit on the arm (1580), grab (foul.cpp:354; distance only).
- **Point**: `mark` within 0.11 m of the line counts as struck (D:1491).
- **Caught**: starts from the sword's real pose and speed (K:42-45).
- **Feedback into control**: `p.tip` to `astray_` (D:774), `way_to` and real point to `stray_` (D:473-481), `reaches_into` to `close` (D:788).
- **Hands**: palm within 0.16 m takes the sword (D:742, R:584); free palm within 0.10 m of the wound stems it (`on_it`, hurt.cpp:225).
- **Openings**: hilt and point as seen (D:1713-1719).
- **Tests** read `p.now()` and `held_off` and bound speeds, e.g. parry point <36 m/s, hand <11 m/s (tests/duel.cpp:1632); parry into answer <22 m/s a tick (913).

## Not determined
- Which hand-over jumps most in play: needs runs. By reading, the likeliest are free cuts and raises (no limit at all), Hurt to Guarding, cancelled raises, and stroke end.
- How often `bends` exceeds the cap, or `flow_` and the real arm part.
- I did not read the unled muscle code in core/control.cpp and core/weapon.cpp that drives a fallen man's arms.
