from pathlib import Path
import csv, statistics
folder=Path(__file__).resolve().parents[1]/"docs"/"checks"
rows=list(csv.reader((folder/"matches.csv").open()))
out=[]
for mode in ("1","0"):
    def read(kind):
        return [list(map(int,r[1:])) for r in rows if r[0]==kind and r[2]==mode]
    matches=read("match")
    rounds=read("round")
    assert len(matches)==100
    completed=[r for r in matches if r[10]]
    out.append("Contact behaviour "+("on" if mode=="1" else "off"))
    out.append(f"Completed {len(completed)} / 100. Censored at 150 s {100-len(completed)}.")
    out.append(f"Live rounds {len(rounds)}. Median {statistics.median([r[3]/240 for r in rounds]):.3f} s.")
    out.append(f"Completed matches including resets. Median {statistics.median([r[-1]/240 for r in completed]):.3f} s.")
    out.append(f"Rounds with moving contact {sum(r[4] for r in rounds)}. Recontacts {sum(max(0,r[5]-1) for r in rounds)}.")
    out.append(f"Death finishes {sum(r[10]==4 for r in matches)}. Doubles {sum(r[10]==2 for r in rounds)}. Solver holds {sum(r[-2] for r in matches)}.")
    out.append("Launch totals (swipe, quick, lunge, prepared) "+", ".join(str(sum(r[i] for r in matches)) for i in range(6,10))+".")
    out.append("")
text="\n".join(out)
print(text)
(folder/"summary.txt").write_text(text)
