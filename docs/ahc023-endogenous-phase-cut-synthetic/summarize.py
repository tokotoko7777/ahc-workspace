"""Recompute the synthetic comparisons from the existing TSV, without a solver run."""
import collections
import csv
import json
import sys
from pathlib import Path

where = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("raw-run-v1/results.tsv")
group = collections.defaultdict(list)
with where.open() as f:
    for row in csv.reader(f, delimiter="\t"):
        group[row[0]].append(row[1:])
assert {k: len(v) for k, v in group.items()} == dict(
    oracle=9, sweep=288, run=36, stops=36, aggregate=4, quality=1, audit=1,
)
truth = {}
for name, old, F, free, leaf_f, leaf_j, legal_f, legal_j, done_f, done_j, *witness in group["oracle"]:
    assert done_f == done_j == "1" and len(witness) == 2
    assert int(old) <= int(F) <= int(free)
    truth[name] = dict(parent=int(old), F_exact=int(F), free_exact=int(free),
                       brute_f=int(leaf_f), brute_j=int(leaf_j), legal_f=int(legal_f), legal_j=int(legal_j))
data = {name: {} for name in truth}
for name, arm, old, val, opt, steps, commits, rollback, answer in group["run"]:
    t = truth[name]
    assert t["parent"] == int(old)
    assert (t["F_exact"] if arm == "F" else t["free_exact"]) == int(opt)
    assert int(old) <= int(val) <= int(opt)
    assert arm not in data[name]
    data[name][arm] = dict(best=int(val), work_steps=int(steps), improved_commit=int(commits),
                           trial_restore=int(rollback), plan=answer)
for name, arm, stops, full, event_kinds, unwind in group["stops"]:
    d = data[name][arm]
    assert d["work_steps"] == int(full)
    d.update(dict(stops=int(stops), event_kinds=int(event_kinds), trial_stop_restore=int(unwind)))
    if name == "coupled_diamond" and arm == "J":
        assert int(stops) == int(full)
work = collections.defaultdict(list)
fields = ("iteration raw_nominal_not_score raw_excess raw_missed raw_root_missed "
          "post_stock_nominal raw_stock_clean_missed repaired filled incumbent stock_drop access_drop "
          "filled_job_count new_cuts known_cuts eta_mass lambda_mass gap_DPs class_transitions "
          "priced_sum_ticks dual_bound_ticks two_work_at_boundary root_harvest").split()
for name, arm, *columns in group["sweep"]:
    assert len(columns) == len(fields)
    result = dict(zip(fields, map(int, columns)))
    assert result["iteration"] == len(work[name, arm])
    assert result["dual_bound_ticks"] >= 16 * truth[name]["F_exact" if arm == "F" else "free_exact"]
    assert result["repaired"] <= result["filled"] <= result["incumbent"] <= data[name][arm]["best"]
    if arm == "Z":
        assert result["eta_mass"] == 0
    if arm in "ZS":
        assert result["lambda_mass"] == 0
    work[name, arm].append(result)
for name, t in truth.items():
    for arm, a in data[name].items():
        w = work[name, arm]
        assert len(w) == 8 and w[-1]["incumbent"] == a["best"]
        a.update(dict(best_after_repair_before_fill=max(v["repaired"] for v in w),
                      raw_missed_sum=sum(v["raw_missed"] for v in w),
                      raw_excess_sum=sum(v["raw_excess"] for v in w),
                      stock_drop_sum=sum(v["stock_drop"] for v in w),
                      access_drop_sum=sum(v["access_drop"] for v in w),
                      known_cuts=w[-1]["known_cuts"],
                      ever_positive_cut_price=any(v["lambda_mass"] > 0 for v in w)))
fresh = [n for n in truth if n.startswith("fresh_")]
total = {arm: sum(a[arm]["best"] for a in data.values()) for arm in "FZSJ"}
future = {arm: sum(data[n][arm]["best"] for n in fresh) for arm in "FZSJ"}
j_beats = [k for k, a in data.items() if a["J"]["best"] > max(a["Z"]["best"], a["S"]["best"])]
j_beats_fresh = [k for k in j_beats if k in fresh]
fresh_sj_identical = [k for k in fresh if data[k]["S"]["plan"] == data[k]["J"]["plan"]]
for arm, all_, n_, worse in group["aggregate"]:
    assert total[arm] == int(all_) and future[arm] == int(n_)
    assert int(worse) == sum(data[n][arm]["best"] < data[n]["F"]["best"] for n in fresh)
audit = dict(zip(group["audit"][0][::2], map(int, group["audit"][0][1::2])))
assert audit["brute_leaves"] == sum(x["brute_f"]+x["brute_j"] for x in truth.values())
assert audit["brute_legal"] == sum(x["legal_f"]+x["legal_j"] for x in truth.values())
assert audit["stops"] == sum(a["stops"] for d in data.values() for a in d.values())
assert audit["rollback_on_stop"] == sum(a["trial_stop_restore"] for d in data.values() for a in d.values())
assert audit["stock_deleted"] == sum(v["stock_drop"] for w in work.values() for v in w)
assert audit["cut_deleted"] == sum(v["access_drop"] for w in work.values() for v in w)
assert audit["root_work"] == sum(v["root_harvest"] for w in work.values() for v in w)
assert audit["root_failed_raw"] == sum(v["raw_root_missed"] for w in work.values() for v in w)
assert audit["two_work_same_phase"] == sum(v["two_work_at_boundary"] for w in work.values() for v in w)
assert dict(zip(group["quality"][0][::2], map(int, group["quality"][0][1::2]))) == dict(
    witnesses=int(data["move_terminal"]["J"]["best"] == 8 and data["minimal_three_shift"]["J"]["best"] == 14),
    J_beats_Z_and_S_all=len(j_beats), J_beats_Z_and_S_fresh=len(j_beats_fresh),
)
three_j = max(work["minimal_three_shift", "J"], key=lambda w:(w["filled"],w["repaired"],-w["iteration"]))
print(json.dumps(dict(total=total, fresh=future, J_strict_above_Z_and_S=j_beats,
                      fresh_J_strict_above_Z_and_S=j_beats_fresh, fresh_S_J_identical=fresh_sj_identical,
                      minimal_three_shift_J_best_sweep=three_j,
                      oracle=truth, runs=data, audit=audit), ensure_ascii=False, indent=2))

