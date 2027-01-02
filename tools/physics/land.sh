#!/bin/bash
# The gate. Whatever is to go on the shared branch goes through here:
#
#   AREA=steel tools/physics/land.sh "What was wrong, and what was done about it"
#
# It takes what is in core/ and log/ (committed or not), holds it against the shared branch on three seeds nobody has seen, runs every
# test, and only if it is better, and nothing is worse, commits it and puts it on misura-physics. Otherwise it says why, and changes nothing.
# AREA is yours (areas.txt): files of another area are refused; the shared ones pass.
# Two of these never run at once: the second waits. The shared branch is the one on GitHub (origin); REMOTE=. for the local one.
set -euo pipefail
cd "$(dirname "$0")/../.."
shared=misura-physics
from=${REMOTE:-origin}
msg=${1:-}
no() { echo "NOT LANDED: $*"; exit 1; }
area=${AREA:-}
[ "$area" = body ] || [ "$area" = steel ] || no "say which area is yours: AREA=body or AREA=steel (tools/physics/areas.txt)"
[ -n "$msg" ] || no "say what you did: tools/physics/land.sh \"...\""
if [ -z "${HAS_LOCK:-}" ]; then
  lock="$(git rev-parse --git-common-dir)/misura-physics.lock"
  if command -v lockf >/dev/null; then exec env HAS_LOCK=1 lockf -k "$lock" "$0" "$@"
  elif command -v flock >/dev/null; then exec env HAS_LOCK=1 flock "$lock" "$0" "$@"; fi
fi
[ "$(git branch --show-current)" != "$shared" ] || no "you are on $shared itself. Work on a branch of your own"
git fetch -q "$from" "$shared"
base=$(git rev-parse FETCH_HEAD)
git merge-base --is-ancestor "$base" HEAD || no "somebody has landed since. Commit what you have, git rebase origin/$shared, and come again"
# The tests, the score and the interface are the rules, and only the player changes those, in a commit that begins with "Rules:".
rules=$(git log --grep='^Rules:' -1 --format=%H "$base")
git add -A
other=$(git diff --cached --name-only "$rules" | grep -v '^core/\|^log/' || true)
[ -z "$other" ] || no "only core/ and log/ may change. Put these back as they were: $other"
theirs=$([ "$area" = body ] && echo steel || echo body)
names=$(grep "^$theirs" tools/physics/areas.txt | cut -d'|' -f2)
for f in $(git diff --cached --name-only "$base" -- core); do
  stem=$(basename "$f"); stem=${stem%.*}
  case " $names " in *" $stem "*) no "$f belongs to $theirs. Tell them in your log what you found (a line beginning FOR $theirs:), and leave it" ;; esac
done
git diff --cached --quiet "$base" -- core && no "core/ is as it was"

n=$(git rev-list --count "$base")
seeds="$((100 + 3 * n)) $((101 + 3 * n)) $((102 + 3 * n))"
old=build/base
if [ "$(cat $old/is 2>/dev/null)" != "$base" ]; then
  rm -rf "$old"; mkdir -p "$old"
  git archive "$base" core tools | tar -x -C "$old"
  echo "$base" > "$old/is"
fi
echo "Held against ${base:0:7} on seeds $seeds ..."
here=$PWD
for s in $seeds; do
  "$old/tools/physics/score.sh" --seed "$s" --out "$here/build/was.$s" >/dev/null
  tools/physics/score.sh --seed "$s" --out "build/now.$s" >/dev/null
done
python3 - $seeds <<'P' || no "see above"
import sys
seeds = sys.argv[1:]
def read(w): return [{l.split()[0]: [float(x) for x in l.split()[1:]] for l in open(f"build/{w}.{s}")} for s in seeds]
was, now = read("was"), read("now")
mean = lambda r, k, i: sum(x[k][i] for x in r) / len(r)
# What has a band is the game's balance: one seed is too few duels to tell it by, so it is judged by the average of them all.
def badness(r, k):
    if len(now[0][k]) < 5: return mean(r, k, 1)
    x, (low, high, unit) = mean(r, k, 0), now[0][k][2:]
    return 3 + (low - x) / unit if x < low else 3 + (x - high) / unit if x > high else 0
rows = [k for k in now[0] if k != "SCORE"]
free = [k for k in rows if len(now[0][k]) < 5]
worse, same = [], True
print(f"{'':22s} {'was':>9s} {'now':>9s}   badness")
for k in rows:
    a, b, p, q = mean(was, k, 0), mean(now, k, 0), badness(was, k), badness(now, k)
    if k != "a_tick": same = same and all(x[k][0] == y[k][0] for x, y in zip(was, now))
    bad = q > p + max(0.5, 0.08 * p)
    if bad: worse.append(k)
    print(f"{k:22s} {a:9.3f} {b:9.3f}   {p:.2f} -> {q:.2f}{'   WORSE' if bad else ''}")
p, q = sum(badness(was, k) for k in rows), sum(badness(now, k) for k in rows)
better = sum(sum(y[k][1] for k in free) < sum(x[k][1] for k in free) for x, y in zip(was, now))
print(f"{'SCORE':22s} {p:9.2f} {q:9.2f}   better on {better} of {len(seeds)} seeds, the bands aside")
if same: print("Every number the same: a tidying."); sys.exit(0)
if worse: print("Worse: " + ", ".join(worse)); sys.exit(1)
back = any(badness(was, k) > 0 and badness(now, k) == 0 for k in rows if k not in free)      # (The balance brought back where it belongs.)
if q > p - 0.3 or better < 2 and not back: print("Not enough better to be more than chance (0.3, on two seeds of three)."); sys.exit(1)
P

echo "Better. Now every test (some minutes) ..."
nice -n 10 tools/test.sh > build/all.txt 2>&1 || { grep "FAIL" build/all.txt || tail -20 build/all.txt; no "tests fail (all of it: build/all.txt)"; }
git add -A core log
git commit -q -m "$msg"
git push -q "$from" "HEAD:$shared" || no "committed here, but somebody has landed meanwhile. git rebase origin/$shared, and come again"
echo "LANDED $(git log --oneline -1)"
