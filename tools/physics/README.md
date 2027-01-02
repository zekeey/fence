# Making the physics better, by whoever comes

Misura is a fencing game: two men, a sabre, an épée and a rapier, real bodies and real steel. This branch, `misura-physics`, is only what moves them: no window, no pictures, no sound. Nothing to install: a C++20 compiler, `bash`, `git` and `python3`.

It is never finished by opinion. There is a score, and **0 is perfect**.

```
tools/physics/score.sh                                  the table, in half a minute
tools/physics/score.sh --out build/a                    ... and keep it; then, after a change:
tools/physics/score.sh --against build/a                ... beside what it was
tools/physics/score.sh --where | grep "^shake" | head   each fault: which duel, which tick, who, doing what
tools/physics/look.sh --seed 1 --duel 4 --tick 2065     that moment as a picture, build/look.png. Look at it
tools/test.sh body steel                                some of the tests (all of them take some minutes)
AREA=body tools/physics/land.sh "what was wrong, and..."  the gate, and the only way onto misura-physics
```

## The round

1. `git fetch origin`, `git rebase origin/misura-physics`. (That branch on GitHub is the shared one; work on a branch of your own.) Read `log/`: what has been tried, and what failed and why.
2. Score. Take the number with the most `badness` **of your own area**. If it has just been tried in vain, take another, or a wholly different way.
3. Find the **cause**. `--where`, then `look.sh`, then print what the code does in that very tick. Do not guess at constants.
4. Make **one** change, as small as it can be. Taking something away is better than adding something.
5. Score against what it was. Worse or the same: put it back, and write one line in your log of what you tried and why it failed. That line is worth as much as a success.
6. Better: a line in your log, then `land.sh`. It judges on three seeds nobody has seen, runs every test, and lands it or says why not.
7. Again. There is no number of rounds. Stop when the score is under 0.5 on three seeds you have not used, or when the player says so. Stuck on one number is not the end: go to the next, and come back with another idea.

## Two areas, one picture

`tools/physics/areas.txt` says who has which files and which numbers. The gate refuses a file of the other area.

| Area | Answers for |
|---|---|
| **body** | how he moves: shaking hands, arms in his own trunk, feet, falling, getting up, hands on the floor |
| **steel** | what swords do: blades through blades, bodies and floor, knocks, thrusts going in and coming out |
| shared (`duel`, `physics`, `solve`, `hurt`, ...) | both may, seldom: the smallest change that will do, in a landing of its own |

Your number may have its cause in the other's files. Then write a line in your log that begins `FOR steel:` or `FOR body:`, with the seed, the duel, the tick and the cause; they read it at the start of each round. So do not mend it on your side with a patch.

What each lands, the other builds on: you rebase before every round, and the gate measures your change on top of theirs, so what is good alone and bad together does not get in.

## The rules

- Only `core/` and `log/` may change. `tests/`, `tools/` and `bridge/` are the rules, and only the player changes them. If you think one is wrong, write it in `log/ASK.md` with the proof, and go on with something else.
- **Mend the thing, not its number.** The score trusts what the core says of itself (`in_him`, `planted`, `rise`, `carries_sword`, `events`). Setting those so that a fault is not counted is cheating, and so is making the men fight less, smoothing what is shown while the sums stay wrong, or a case for one seed.
- The bands (`50..69`) are the game as the player wants it. Stay inside them. (The gate judges them by the average of its three seeds: one seed is only 144 duels, and strays by itself.)
- The same from both ends, and the same each time: no chance, no clock, nothing that depends on which man is first in the array. `dsin`, `dcos`, `dsqrt` of `math.hpp`, never those of the system.
- Names used by `bridge/*.hpp` and the tests must go on working: the game's window hangs on them.
- No window, no sound, never the mouse. The player may be playing on this computer: one heavy thing at a time.
- Never merge into, or touch, `main`, `misura-contact` or anybody else's branch. `land.sh` pushes to `misura-physics`; push nothing else unless the player says so.

## What the player wants, which no number says

- Competitive and quick. It answers at once; movements are authored and polished, and the physics serves them.
- Only steel stops steel. A sword never goes through a sword.
- The sword has priority over bodies: a stroke goes clean in, and clean out on the same line. Nothing teleports, nothing jerks.
- Weight in the blades, exchanges like a dance. A beaten sword goes where it was beaten to.
- Nobody loses his sword by falling or slipping. A disarm is rare, and a skill.
- Arms do not flail to reach where a sword has been put: the arm carries the sword.
- Each hit leaves a man lower, till he is down and struggles there.

## What the numbers are

| | |
|---|---|
| `limb_shakes` | a hand, the head or the hips thrown one way and straight back in the next tick, over 1 m/s. What looks "glitchy" |
| `limb_jumps`, `point_jumps` | too great a change of speed in one tick, of a part; of the point during a thrust and 0.3 s after |
| `blade_through_blade` | the blades changed sides without going round |
| `blade_in_other`, `_himself`, `_floor` | 2 cm deep, clothes and all, and not a stroke going home |
| `arms_in_body` | his forearm or hand inside his own trunk or head |
| `thrust_off_line`, `thrust_jolt_in_him` | one thrust by itself: off its line; jerks while it is in him |
| `hands_slide`, `rising_jolt`, `in_the_floor` | a man on all fours, and getting up, whole and hurt |
| `looks_away`, `foot_on_floor`, `thrusts_a_minute`, `duel_length` | that nobody betters the rest by not fighting |

## Where things are

`physics` and `solve` the solver; `solid` and `touch` blades against blades and bodies; `caught` a blade in a body; `weapon` the swords; `motion` how every posture is drawn; `control` and `wholebody` how the muscles follow it; `footing`, `rise` standing, falling, getting up; `hurt`, `trauma`, `flesh` what wounds do; `duel` all of it together, 240 times a second, and the fencer who plays against you.

## For the player: into the game

On the game's branch: `git fetch origin`, `git checkout origin/misura-physics -- core`, then `tools/test.sh`, `tools/bridge.sh`, and play it. What the numbers cannot say is yours to say.
