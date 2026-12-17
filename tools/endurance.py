"""Optional long run after tools/test.sh. Recheck the first 500 rows as well."""
import csv
import os
import subprocess
from concurrent.futures import ThreadPoolExecutor
from itertools import product
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CHECKS = ROOT / "docs" / "checks"


def run(name, *args):
    command = [str(ROOT / "build" / name), *map(str, args)]
    return subprocess.check_output(command, cwd=ROOT, text=True)


def duels(start):
    output = run("matches", start, start + 20)
    return list(csv.DictReader(output.splitlines()))


def setups(start):
    output = run("matches", start, start + 11, "--setups")
    return list(csv.DictReader(output.splitlines()))


def save_rows(name, rows):
    with (ROOT / "build" / name).open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=rows[0].keys(), lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


def injuries(rows):
    for r in rows:
        if sum(int(r[k]) for k in ("cuts", "scratches", "points", "critical")) != int(r["hits"]):
            raise ValueError(f"Impact count at seed {r['seed']}")
    return [f"Total {name.replace('_',' ')}    {sum(int(r[name]) for r in rows):,}"
            for name in ("cuts", "scratches", "points", "critical", "arm_losses", "leg_losses",
                         "withdrawals", "embedded_ticks")]


def setup_report(rows):
    gaps = [f"{1.75 + .5 * i:.2f}" for i in range(10)] + ["5.85"]
    options = ("0", "1")
    expected = set(product(gaps, "123", options, options, options, options,
                           map(str, range(36000, 36004))))
    keys = ("gap", "level", "reinforced", "weighted", "slot", "advance", "seed")
    if len(rows) != len(expected) or {tuple(r[k] for k in keys) for r in rows} != expected:
        raise ValueError("Incomplete opening or loadout coverage")
    lines = [
        "Misura opening and equipment checks at 240 Hz",
        "Seeds 36000-36003. Both slots, standing still and holding Advance.",
        "All four handling/protection combinations, all ten Practice distances and 5.85 m.",
        f"Completed duels    {len(rows):,}    with 840 further ticks each",
        f"Ticks through death    {sum(int(r['ticks']) for r in rows):,}",
    ]
    for level, name in enumerate(("Apprentice", "Rival", "Master"), 1):
        group = [r for r in rows if int(r["level"]) == level]
        grounded = sum(int(r["air_ticks"]) == 0 for r in group)
        lines.append(f"{name}    {len(group)} finished    {grounded} with no unsupported upright ticks")
    lines.extend(injuries(rows))
    lines.append("Largest values (distances in metres, durations in ticks)")
    for field in ("ticks", "air_ticks", "sole_gap", "body_air_ticks", "body_gap", "rising_ticks",
                  "rising_gap", "grip_gap", "overlap", "settling_overlap", "self_overlap", "settled_chest", "max_hold_age", "max_entry"):
        row = max(rows, key=lambda r: float(r[field]))
        detail = " ".join(f"{k}={row[k]}" for k in keys)
        lines.append(f"{field:20} {row[field]:>12}    {detail}")
    return "\n".join(lines) + "\n"


def report(rows):
    lines = [
        "Misura extended simulation checks at 240 Hz",
        "Seeds 34000-35999, all five modes. Includes the standard 500 duels.",
        "First 500 rows match matches.csv. Every run continues 840 ticks after death.",
        f"Completed duels    {len(rows):,}",
    ]
    for field in ("ticks", "hits", "falls", "recoveries"):
        lines.append(f"Total {field}    {sum(int(row[field]) for row in rows):,}")
    for reason, label in [(4, "impact"), (5, "mutual"), (6, "blood loss")]:
        lines.append(f"Deaths by {label}    {sum(int(r['reason']) == reason for r in rows):,} duels")
    grounded = sum(int(row["air_ticks"]) == 0 for row in rows)
    lines.append(f"Duels with no unsupported upright ticks    {grounded:,}")
    for key, label in (("body_air_ticks", "any whole-body flight"),
                       ("rising_ticks", "whole-body flight during a powered rise")):
        lines.append(f"Duels with {label}    {sum(int(r[key]) > 0 for r in rows):,}")
    lines.extend(injuries(rows))
    lines.append("Largest values (distances in metres, durations in ticks)")
    for field in ("ticks", "air_ticks", "sole_gap", "body_air_ticks", "body_gap", "rising_ticks",
                  "rising_gap", "highest", "grip_gap", "overlap",
                  "settling_overlap", "self_overlap", "settled_chest", "max_hold_age", "max_entry"):
        row = max(rows, key=lambda r: float(r[field]))
        lines.append(f"{field:20} {row[field]:>12}    seed {row['seed']} mode {row['mode']}")
    return lines


def main():
    # Keep the number of concurrent native processes modest on laptops.
    with ThreadPoolExecutor(max_workers=min(4, os.cpu_count() or 1)) as pool:
        bursts = pool.submit(run, "input_stress", 2400)
        rows = [r for batch in pool.map(duels, range(0, 2000, 20)) for r in batch]
        expected = [(str(seed), str(mode)) for seed in range(34000, 36000) for mode in range(5)]
        if [(r["seed"], r["mode"]) for r in rows] != expected:
            raise ValueError("Missing or duplicate duel")
        with (CHECKS / "matches.csv").open() as f:
            if rows[:500] != list(csv.DictReader(f)):
                raise ValueError("Standard run differs. Rebuild with tools/test.sh before comparing.")
        lines = report(rows) + ["", bursts.result().strip()]
        save_rows("endurance.csv", rows)
        openings = [r for batch in pool.map(setups, range(0, 528, 11)) for r in batch]
        coverage = setup_report(openings)
        save_rows("setups.csv", openings)
    result = "\n".join(lines) + "\n"
    print(result + "\n" + coverage, end="")
    (CHECKS / "endurance.txt").write_text(result)
    (CHECKS / "setups.txt").write_text(coverage)


if __name__ == "__main__":
    main()
