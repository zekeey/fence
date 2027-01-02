<!-- What the code did at commit 9c93dc4, read on 2027-01-01 before the rewrite of the movement. Line numbers are of that commit: some have moved a little. Where it speaks of the areas `body` and `steel`, those are the old ones. -->

Read only; nothing was built or run, so numbers are the tests' limits, not present values. D = core/duel.cpp, H = core/duel.hpp, M = core/motion.{hpp,cpp}, T = tests/duel.cpp, S = tools/physics/score.cpp, B = bridge/session.hpp.

## 1. What is used from outside

**Performer**
- duel.cpp:
  - State: `root vel yaw steps footing`.
  - Posing: `told()` (9 calls; `go` begins each act with `from = p.told()`, D:196), `now()` (D:1847), `step` (D:751, 757, 949, 1635, 1703), `bends` (D:190), `tip` (D:774), `way_to` (D:473, 479).
  - Life cycle: `place` (D:189, 1697), `seize` (D:744), `let_go` (D:983), `clear_blade` (D:1805).
  - Blows: `jolt snaps buckles`. Also `digest`, `on`.
- Other core files:
  - solid: `now on carries_sword bends`.
  - caught: `holds reaches told jolt snaps`. crossed: `holds told`. foul: `told root yaw`.
  - rise: `lands sets_out crawls gets_off lies_at let_go told`.
- Bridge: `root yaw steps footing`. It writes `root` (B:362).
- Tests and score: `root yaw vel tip now planted carries_sword footing fours place`. They write `root` often and `yaw` once (T:1532).

**ArmPose / ArmFlow**
- Bridge: neither.
- Tests read `ArmPose.a[]` (T:1626, 1872) and `Drawn`/`Swing` (T:1034-1046, 1869). None touches ArmFlow.
- ArmFlow is private in Combatant (`flow_`, H:518). Only `flow_goes(joint)` is public (H:390), used by solid.cpp:322.

**Combatant**
- Bridge: rules state only (doing, t, takes, act, cut, way, charge, coil, wind, `should()`, `limbs()`, caught.on/depth, wounds), plus `disarm fells mend`.
- Tests and score also read `through() strikes() progress lands held_off in_him caught.on caught.eases lies() rise`.

**Human**
- Core: `b plan world first_body vigor limb_strength limp clings set_limp update_muscles spawn`.
- Bridge: `b plan vigor`. Tests and score: `b plan first_body joint_world world`.

The bridge draws between ticks by going back along velocity: `b.x -= b.v * back` (B:186). So the final step must leave `v` and `w` equal to the real movement of the tick.

## 2. Tests that fix time, place, speed or path

**How quickly he answers**

| Where | Limit |
|---|---|
| `strokes` T:71-72 | quick thrust lands 0.20-0.33 s; all others 0.50-0.90 s |
| S:328-329 | cut 0.69-0.77 s, thrust 0.24-0.29 s ("not to be touched") |
| S:362 | at least 90 % of right parries begun 0.18 s before stop it |
| `parries` T:111 | at least 93 % stopped |
| `reactions` T:181-183 | answered at 0.45 s: 23 of 24; strong at 0.58 s: 18 of 18; feint leaves 0.3 s |
| `pointing` T:214-216 | error <0.05 m; <35 % of the way at 0.05 s, >80 % at 0.3 s; leap <0.03 m a tick |
| `exchanges` T:728, 777 | landing spread <0.03 s; heated raise <0.90 of cold |
| `hands` T:319 | walking up to speed and stopped in <40 ticks each |
| `wounds` T:1148-1149; `what_kills` T:2363, 2389 | worst sword arm raise <1.37×; parry <0.06 s later; lateness ≤0.12 s; quick thrust <0.42 s |
| `to_and_fro` T:823-862; `out_of_his_hand` T:2916-2918 | windows of parry and disarm |
| `taking_up` T:2048 | sword again in <3 s |
| tests/cursor.cpp:33, 51 | parry 0.09 s before the blow is perfect |

**Path and smoothness of arm and sword**

| Where | Limit |
|---|---|
| `like_a_man` T:1632-1633 | point <36 m/s, hand <11 m/s, blade <42 rad/s; hand's change <0.02 m a tick; 0.42 s into a parry, joints within 0.02 rad (summed) of the drawn one |
| `dances` T:913 | point still <0.24 s; change <22 m/s a tick |
| `smooth` T:2030 | change a tick: point <0.30 m, head <0.05, hand <0.10 |
| `telling` T:1938 | blade within 30° of its side; ≥0.35 m out |
| `changing_sides` T:1997-1999 | >0.17 m from the head; forearm <6 rad/s |
| `what_kills` T:2450-2452 | in him 0.05-0.56 s; hand <6 m/s a tick |
| `goes_straight` T:2627-2631 | <0.03 m off line; in him <0.13 m; <5 m/s a tick; out in <0.5 s |
| `pointing` T:242 | hit within 0.13 m of the mark |
| `solid_blades` T:2749-2773 | passes per minute; on guard the point stays within 0.10 m |
| `whole_duels` T:2185 | joints and grip <0.004 m |
| tests/round_end.cpp:37, 124-125 | grip <1e-5 m; blades clear within 30 ticks of coming out |
| `thrown_down` T:2848-2850 | up in 1.8-3.2 s; no part over 30 m/s |
| `like_a_man` T:1675-1676 (kick) | <0.08 m off; standing foot slides <0.012 m |

Score rows on the same (aims): `point_jumps` 5, `limb_jumps` 0, `limb_shakes` 0, `joint_snaps` 0 (14 rad/s a tick), `joints_past` 0, `thrust_off_line` 0.5 cm, `thrust_jolt_in_him` 1.5 m/s (S:236-294). `a_tick` allows a median of 0.08 ms (S:312), which bounds the cost of a new step.

Landing is not on a clock. Phases run on `t/takes`, but a hit needs the blade to touch (`w.touches`, D:1363). The forecast `lands` adds a table of measured corrections, `meets.inc` (D:486-498). If the real arm lags the drawn one, hits come later and `should()` is wrong, and with it the perfect parry (D:1437) and the disarm (D:1346). That table is measured by tools/reach.sh and would need measuring again.

The sword, hands, keeping, taking, reach, strokes, walk, body, robust and score tests use the old Controller/Swordsman, not Performer. Solver, honest and steel test physics alone. They change only if `weapon`, `control`, `human`, `physics` or `touch` change.

## 3. Tests that reach into state

None opens private members. But:
- T:1626 compares `p.now().a[]` with the drawn parry: only true if `now()` is the real arm and it fully arrives.
- T:897, 1932 excuse ticks by `held_off`. T:2618, 2733 and S:205 excuse by `in_him`; S:172, 200 and T:2021, 2728 by `carries_sword()`. New insides must still set these truthfully. The band `looks_away` ≤36 % (S:248) guards against hiding behind some of them (not `held_off`).
- Tests teleport by writing `p.root` (T:17-19, 2792; S:267, 320; tests/cursor.cpp:11). solid copes: `if (len(T.v) * dt > 0.25) { M.lets_be(); continue; }` (solid.cpp:314). A stateful layer needs the same.
- tests/round_end.cpp:46 calls `p.place` in mid-duel. It wipes the Performer but not `flow_`.
- T:2817 and S:380 call `fells` directly.
- T:3036-3044 and S:391 read `fours.prop[].air` and `fours.roll`.

## 4. Determinism and both ends

**The same each time.** Flags are `-ffp-contract=off -fno-fast-math` (tools/build.sh:8). Going back 32 ticks must match to the last bit (T:2296). A copied duel only repairs `h.world` (H:678), so new state must be plain values: no pointers, no caches outside the duel.

**The same from both ends.** ≥70 % of 32 duels (T:2242) and ≥65 % of 24 (S:438).
- Order of the men: `Sight` and `was[2]` are taken before either thinks (D:1847-1852). Man 0 then moves first. His bodies' `x`,`q` stay put until `World::step`, but his `p.root` and body `v` are already new when man 1 thinks. The code avoids those: "what he is told for this one depends on who is asked first" (caught.cpp:126; also D:960).
- In solid both blades' shares are computed before either gives (solid.cpp:495-503).
- Rounding stops growth of the last digit: joints to 1e-6 (solid.cpp:590, crossed.cpp:226, caught.cpp:192), searches to 1e-5 (M.cpp:674), a fallen body to 1e-4 (rise.cpp:39).

**To watch:**
- Hold state as joint angles and speeds relative to the chest; round whatever is carried over.
- Use a fixed number of passes (reason given at solid.cpp:246).
- Solve both men from one snapshot.
- Never read the other man's `p.root` or body `v` during `think`.

## 5. Resets

- `go()` (D:193-206): sets `from`, `t`, `takes`, maybe `lets_`; clears `finds_ founds_ exposed_`; stops `flow_` unless parrying, recovering or guarding.
- `stop()` (D:208): `go`, then `flow_.thrown`. `beaten_down()` stops `flow_`. `wounded()` only calls `go`.
- `mend()` (D:277): wounds and breath only, no movement state.
- `again()` (D:1677-1704), each first-blood bout: builds a fresh `Combatant n`, copies a **named list**, then `p.place` (`*this = Performer{}`, M.cpp:699) and one `p.step`. New state is zeroed silently; anything to be kept, a switch included, must be added to the list.
- `lets_be()` (H:289): clears contact state, but not `off_line`, `off_goes`, `in_him`, `tip_was`.
- `fells()` (rise.cpp:480), `gets_up()` (rise.cpp:598-606), `after()` at death (D:977-990), `disarm()` (D:250), `seize()`.
- **Past `go()`:** `doing` is set directly in `withdraw` (D:1606), `gets_up` (rise.cpp:600), the guard default (D:912) and at death (D:987). A hook in `go()` alone misses these.
- `clear_blade` moves bodies and `arm_[0][1]` directly (M.cpp:745-751), also after `World::step` (D:1919-1920).

## 6. Hashed

- `World::hash` (physics.cpp:513): all bodies' x, q, v, w; grips, lodged blades, near pairs, contacts. Not `params`.
- `Combatant::digest` (D:1769-1791): most rule state; `Performer::digest` (M.hpp:256): `aside_ hand_off_ hand_round_ melds_`, footing, fours.
- **Not hashed though carried over:** `flow_`, `lets_`, `from`, `via`, `rest_`, `swing`, `up_`, `asked/asks`, `off_line/off_goes`, `tip_was/tip_goes`, `caught.v/w/q/joint`, and Performer's `arm_ told_ foot_` and springs. `held_v` only while `held_off`.
- So two duels can hash alike and part later. New joint speeds should be mixed in.

## 7. Seam for arms only

**Smallest seam: one line, `solid(was);` (D:1870).** By then both men are posed, and there are at hand: the arm at the start of the tick (`was`), the pose asked (`p.now()`, `p.told()`), joint speeds (`flow_goes`), both chests' motion and both swords. The result leaves through one door, `M.p.bends(...)` (solid.cpp:598), before `World::step`. A branch there runs old or new per duel.

**What this seam does not cover:**
- Smoothing already done upstream: `flow_`, the limiter in `wards` (crossed.cpp:211-235), `lets_` (D:933-945), `keeps` (M.cpp:1262-1280).
- The left arm: `bends` moves only the right.
- Men solid skips: floored, out, unarmed, sword still coming to hand (solid.cpp:312).
- `clear_blades`.

**Where the switch can live.** Not in Performer (`place` wipes it), nor in Combatant unless `again()` copies it. `start()` begins `*this = Duel{}` (D:1314) and poses both men, so it must be an argument of `start` or be set after it, as `dwells` is (B:344). `World::params` (physics.hpp:221) is per duel, copied with it, and reachable in every posing function without changing a signature. It is not hashed.

**Files**
- Needed: a new core/*.cpp (+ .hpp), picked up by both build scripts; duel.cpp/.hpp (branch, `again`, digest, events); physics.hpp if the switch is in params.
- Likely: motion.cpp/.hpp (left arm, `bends`, digest).
- To choose it from the game: B. To measure both: score.cpp and tests, which call `start` without any switch.
- Perhaps: meets.inc.

**The gate (land.sh)**
- Only `core/` and `log/` may change; bridge, tests and score need a commit beginning "Rules:". I found none in this branch's history.
- `motion`, `arms` belong to body; `solid`, `caught`, `crossed` to steel: one landing cannot touch both (areas.txt). `duel`, `physics` are shared; a new file name is refused to nobody.
- With the switch off every number should be equal, which passes as "a tidying"; the tests still run.

**Not determined:** how near today's values are to these limits, and how much lag `meets.inc` already hides.

