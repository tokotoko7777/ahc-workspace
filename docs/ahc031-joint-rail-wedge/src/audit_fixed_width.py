#!/usr/bin/env python3
"""Break out fixed-width versus frozen incumbent; no tuning or new scoring."""
import csv
from pathlib import Path

root = Path(__file__).resolve().parent.parent / "results"
rows = []
for cohort in ("natural", "tight", "dense"):
    with (root / f"wedge-{cohort}-measure.csv").open() as f:
        for r in csv.DictReader(f):
            if r["policy"] != "0":
                continue
            pad = 31 * int(r["N"])  # W=H=1000; same frozen C++ formula.
            slack = int(r["min_slack"])
            rail = 0 if slack <= pad else 53 if slack <= max(8 * pad, 20000) else 215
            rows.append((cohort, r["file"], rail, *map(int, (r["score"], r["new"],
                         r["area"], r["new_area"], r["cpu_us"]))))
print("cohort case reserve_ms old new gain shortage_gain cpu_us")
for c, key, reserve, a, b, area0, area1, us in rows:
    print(c, key, reserve, a, b, a-b, area0-area1, us)
print("stratum n W T L old new gain area_gain max_gain excluded_old excluded_new excluded_gain")
for tag, items in (("all", rows), *((f"reserve_{i}", [r for r in rows if r[2] == i])
                                     for i in (0, 53, 215))):
    if not items:
        continue
    a = sum(r[3] for r in items)
    b = sum(r[4] for r in items)
    g = max(items, key=lambda r: r[3] - r[4])
    print(tag, len(items), sum(r[3] > r[4] for r in items), sum(r[3] == r[4] for r in items),
          sum(r[3] < r[4] for r in items), a, b, a-b, sum(r[5] - r[6] for r in items),
          g[3]-g[4], a-g[3], b-g[4], a-g[3]-b+g[4])
