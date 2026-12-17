from pathlib import Path
import csv, statistics

folder = Path(__file__).resolve().parents[1] / "docs" / "checks"
with (folder / "matches.csv").open() as handle:
    rows = list(csv.DictReader(handle))
out = []
for mode, name in enumerate(("Rival vs Rival", "Advance as Luca", "Advance as Matteo",
                             "Weighted and reinforced", "Rival without contact preference")):
    group = [r for r in rows if int(r["mode"]) == mode]
    assert len(group) == 100
    ends = [int(r["ticks"]) / 240 for r in group if int(r["ticks"]) > 0]
    direct = sum(int(r["reason"]) == 4 for r in group)
    loss = sum(int(r["reason"]) == 6 for r in group)
    mutual = sum(int(r["reason"]) == 5 for r in group)
    out.append(f"{name}    {len(ends)} / 100 finished    median {statistics.median(ends):.2f} s    longest {max(ends):.2f} s")
    out.append(f"    Direct {direct}    blood loss {loss}    mutual {mutual}")
    assert len(ends) == direct + loss + mutual == 100
for key in ("ticks", "hits", "falls", "recoveries", "cuts", "scratches", "points", "critical", "arm_losses", "leg_losses", "withdrawals", "embedded_ticks"):
    out.append(f"{key.replace('_', ' ').capitalize()}    {sum(int(r[key]) for r in rows):,}")
out.append(f"Duels with no unsupported upright ticks    {sum(int(r['air_ticks']) == 0 for r in rows)} / {len(rows)}")
for key in ("highest", "air_ticks", "sole_gap", "body_air_ticks", "body_gap", "rising_ticks", "rising_gap",
            "grip_gap", "overlap", "settling_overlap", "self_overlap", "settled_chest", "max_hold_age", "max_entry"):
    name = key[4:] if key.startswith("max_") else key
    out.append(f"Max {name.replace('_', ' ')}    {max(float(r[key]) for r in rows):g}")
assert max(float(r["overlap"]) for r in rows) < .00001
assert max(float(r["settling_overlap"]) for r in rows) < .00001
assert max(float(r["self_overlap"]) for r in rows) < .00001
assert max(float(r["settled_chest"]) for r in rows) < .60
text = "\n".join(out) + "\n"
print(text, end="")
(folder / "summary.txt").write_text(text)
