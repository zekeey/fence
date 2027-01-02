# How to work on the movement

There is a score, and **0 is perfect**. It is no more than what somebody thought of measuring: limbs twisted for weeks and no number saw it. So look at pictures too.

```
tools/physics/score.sh                                  the table, in half a minute
tools/physics/score.sh --out build/a                    ... and keep it; then, after a change:
tools/physics/score.sh --against build/a                ... beside what it was
tools/physics/score.sh --where | grep "^snap" | head    each fault: which duel, which tick, who, doing what
tools/physics/look.sh --seed 1 --duel 4 --tick 2065     that moment as a picture, build/look.png. Look at it
tools/test.sh session spill                             some of the tests (all of them take about 8 minutes)
AREA=trial tools/physics/land.sh "what was wrong, ..."  the gate, and the only way onto `movement`
```

## The round

1. `git fetch origin`, `git rebase origin/movement` (or `git rebase movement`, while that branch is only on this computer). Read `docs/movement/log/`: lines that begin `FOR <your area>:` are for you.
2. Take the next piece of your step, or your worst number.
3. Find the **cause**: `--where`, then `look.sh`, then print what the code does in that very tick. Do not guess at constants.
4. One change at a time, as small as it can be. Taking something away is better than adding something.
5. Score it against what it was. Worse or the same: put it back, and write one line in your log of what you tried and why it failed. That line is worth as much as a success.
6. Better: a line in your log, then `land.sh`. It judges on three seeds nobody has seen, runs every test, and lands it or says why not. Ten minutes and more; run nothing heavy beside it. For `trial` it asks that the game with the switch off be what it was, to the last bit, and shows the numbers with the switch on beside it; you judge those by the list in PLAN.md. For all later areas it judges with the switch on.

Your log is `docs/movement/log/<area>.md`, one line to a try:
`date | number | cause found | what was done | before -> after | landed, or why not`

## The rules

- Only `core/` and `docs/movement/` may change, and there only your log and the state line of PLAN.md. `tests/`, `tools/` and `bridge/` are the rules, and only the player changes them, in a commit that begins `Rules:`. If you think one is wrong, write it in `docs/movement/log/ASK.md` with the proof, and go on with something else.
- Only the files of your area (`tools/physics/areas.txt`). If the cause lies in another's, tell them in your log; do not mend it on your side with a patch.
- **Mend the thing, not its number.** The score trusts what the core says of itself (`in_him`, `planted`, `rise`, `carries_sword`, `held_off`, events). Setting those so that a fault is not counted is cheating. So is making the men fight less, or smoothing what is shown while the sums stay wrong.
- The bands (`50..69`) are the game as the player wants it. The gate judges them by the average of its three seeds.
- The speed of the game is not to be touched: `cut_lands`, `thrust_lands`.
- No window, no sound, never the mouse. Push nothing by hand.

## What the numbers are

| | |
|---|---|
| `joint_snaps`, `arm_snaps` | a joint that turns 14 rad/s faster or slower than in the last tick |
| `joints_past` | a joint 8° or more past its range |
| `falls_flung` | a fall in which a part of him goes over 15 m/s |
| `limb_shakes` | a hand, the head or the hips thrown one way and straight back in the next tick, over 1 m/s |
| `limb_jumps`, `point_jumps` | too great a change of speed in one tick, of a part; of the point during a thrust and 0.3 s after |
| `blade_through_blade` | the blades changed sides without going round |
| `blade_in_other`, `_himself`, `_floor` | 2 cm deep, clothes and all, and not a stroke going home |
| `arms_in_body` | his forearm or hand inside his own trunk or head |
| `thrust_off_line`, `thrust_jolt_in_him` | one thrust by itself: off its line; jerks while it is in him |
| `hands_slide`, `rising_jolt`, `in_the_floor` | a man on all fours, and getting up, whole and hurt |
| `looks_away`, `foot_on_floor`, `thrusts_a_minute`, `duel_length` | that nobody betters the rest by not fighting |

A real blow of steel on steel makes the point jump, and that should stay. Some numbers will not come to 0.
