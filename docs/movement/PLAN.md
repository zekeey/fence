# The new movement

**State (2027-01-02): step 1 is written, here. Nothing of the new code exists. The next thing to do is step 2, by one session, alone.** Whoever finishes a step changes this line.

## What is wrong

A man is posed 240 times a second by several systems in turn. The animation sets a pose; others put it right (arms off his own body, a parry to where the blade comes, steel out of steel); in a fall another system altogether takes him over. Nearly all of them say **where** a limb is; the few that remember how fast it was going (`ArmFlow`, `held_v`, `caught.joint`) keep that to themselves. Where one hands over to the next, and they do not agree, the limb jumps.

Nearly every fault mended in the loop before this was such a hand-over: a parry beginning, a stroke stopped, held off and let free, onto and off a thrust's line, kneeling, let go to fall. They can be mended one by one without end.

| Measured, seed 7, at 191f7a5 | now | aim |
|---|---|---|
| `joint_snaps`: ticks a minute in which a joint's speed leaps by 14 rad/s | 200 | 0 |
| `arm_snaps`: of these, in an arm, a hand or the trunk | 62 | 0 |
| `joints_past`: % of the time a joint is 8° or more past its range | 9.0 | 0 |
| `falls_flung`: of 100 falls, a part over 15 m/s | 0.9 | 0 |
| `point_jumps`: in 100 thrusts | 48 | 5 |
| `limb_shakes`: ticks a minute | 74 | 0 |

## The idea

**Everybody asks, one answers.** All systems go on as they are, but what they make is only a pose *asked for*, with the speed it has where that is known. One last step, the mover, holds the truth: every joint's angle **and its speed**, the turn of the chest, the turn of the sword in the hand. It alone writes bodies.

1. **Where nothing leaps, nothing lags.** A drawn stroke is followed exactly, angle and speed. This is not a spring that runs after the pose: that would make every attack late, and is the one way this can fail.
2. **Where the asked pose leaps, the difference is kept as an offset and dies away.** At a change of source: `offset = where he is - what is asked now`, and the same for the speed; both go to nothing in 0.05 to 0.12 s, without overshoot. What comes out is asked plus offset, so it is continuous in place and in speed whatever asks. (In games this is known as inertialization.) No list of hand-overs is needed: a leap is seen by comparing what is asked with where the last asking was going.
3. **Joints know their ends.** No pose leaves the mover beyond the ranges in `anatomy.cpp`.
4. **Contact is solved in the joints, in the same step** (as `solid.cpp` does now for one arm), and what it does to a joint's speed stays in that speed. So a blow carries on by itself into what comes after.
5. **A fall goes on from there.** Let go, each part keeps the speed it has; taken up again, the mover begins with the speed it finds.

## The contract

A new file, `core/mover.hpp` and `.cpp`. Names may change; what they mean may not. `Pose` is what `Asked` is, with every joint's true angle and speed; `Contacts` is what `solid.cpp` gathers now for one arm (which blade, which shape, how near, which way out): both are yours to define.

```cpp
struct Asked {                    // What the rest wants of him in this tick.
    V3 at[seg_count];             // Joint angles, as in joint_rotation(), each part to the one before it.
    V3 goes[seg_count];           // How fast they are meant to go, rad/s, where known[] says so.
    bool known[seg_count];
    double turn, tip, roll;       // The chest; the sword in the hand.
};
class Mover {                     // One to a man. Plain values only: a duel is copied as it is.
public:
    void begins(const Asked& now);                                   // Placed, not moved.
    Pose step(const Asked& wants, const Contacts& near, double dt);  // The only writer.
    void taken_over(const Human& h);                                 // From a body that was free.
};
```

- **The seam is one line**, `solid(was);` in `Duel::step`. By then both men are posed and no body has moved; the result leaves through one door, `Performer::bends`. A branch there runs the old or the new. `bends` is too narrow as it stands: it writes the right arm and the sword from a chest already posed. It has to take the chest and the left arm too.
- **The switch** is there: `World::params.mover`, set for every duel begun after `mover_from_now` was (`physics.hpp`). Nothing looks at it yet. `score.sh --mover`, `look.sh --mover 1` and `MOVER=1 tools/test.sh` put it on. Off, every number must be the same to the last bit, and the gate sees to that.
- `b.v` and `b.w` must stay equal to what the body really moves in the tick: hits are swept with them, and the window draws in between with them.
- Both men are solved from one picture of the two. Never read the other man's `p.root` or body `v` while thinking. Round what is carried over, as now (1e-6).
- New state goes into `digest`, and, if it is to outlive a bout, into the list in `Combatant::again`.

Read [map-contracts.md](map-contracts.md) whole before you begin, and [map-arms.md](map-arms.md) sections 2, 4 and 6.

## Steps

| | Who | What | Done when |
|---|---|---|---|
| 1 | main | this page, the missing numbers, the switch, the gate | done |
| **2** | **one session** (`AREA=trial`) | the mover for the **arms, chest and sword** of a standing man, behind the switch | the list below |
| 3 | **the player** | plays old against new, without being told which | they say go on, or stop. If stop, the switch goes and nothing is lost |
| 4 | up to three sessions | legs; floor; contact (table below) | each at the gate by itself |
| 5 | main | merges, reviews, settles what is between them | after every landing |
| 6 | main | balance toward 60 %, the old code taken out, the player plays | all tests, no switch left |

**Step 2 is done when**, with the switch on:

- `cut_lands` and `thrust_lands` are what they are now (0.729 s, 0.263 s), and `parry_in_time` is 90 or more;
- `arm_snaps` is under a tenth of what it is now (see above), `point_jumps` under 15, and no other number is worse;
- every test passes, and with the switch off every number is the same as before;
- a tick costs no more than 0.08 ms (`a_tick`).

The main session then puts the switch into the menu (that is `game/` and `bridge/`, which are not yours) and packs an app in which the player can change between the two.

**Step 4, side by side:**

| Area | Files | Its work |
|---|---|---|
| `legs` | `motion` (but the arms), `footing`, `anatomy` | trunk, legs and feet through the mover; joints inside their ranges. The rear foot's roll is most of `joints_past` |
| `floor` | `rise`, `trauma` | falling, struggling, getting up: no speed lost or made where he is let go and taken up |
| `contact` | `solid`, `caught`, `crossed`, `arms`, `touch`, `weapon` | steel on steel, a blade in a man, held off: one solve in the joints, in place of four |

Before step 4 begins, main puts the switch on for good. `mover` itself is then changed by the main session only. Who needs something of it writes `FOR main:` in his log.

## How a session is begun

Each in its own context and its own worktree, cut from `movement`. That branch is on this computer; till the player has said that it may go to GitHub, land with `REMOTE=.` and rebase on `movement`. The brief is short, for all it needs is in these pages:

> You work on Misura's movement, area **trial**. Read `CLAUDE.md`, then `docs/movement/PLAN.md` and what it tells you to read, and do step 2. Work as `docs/movement/ROUND.md` says. Land with `AREA=trial tools/physics/land.sh "..."`. Report when step 2 is done by its own list, or as soon as you find that the idea does not hold, with the proof.

For step 4 the same, with `legs`, `floor` or `contact` in place of `trial`, and its row of the table. The **main** session writes none of the parts. It reads each landing against this page, runs the whole, and keeps this page true.

No more than three at once: the tests use every core of this computer.
