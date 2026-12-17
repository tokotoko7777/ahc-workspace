#!/usr/bin/env python3
"""Convert the saved AHC056 structure-only audit into rejection accounting. Launches no solver."""
import argparse
from collections import Counter
import csv
from hashlib import sha256
import json
from pathlib import Path

KEYS=("total_pairs","visited_pairs","e0_pairs","rejected_L48","rejected_support","full_1win_true",
      "full_2win_true","exact_geometry_no","geometry_unknown","geometry_capped","dag_capped",
      "work_pair_colour","work_geo_start","work_occurrence_touches","work_witness_reads",
      "work_dag_edges","negative_reverified","negative_reference_unknown")


def output(raw,stage):
    rows=json.loads((raw/"CASE_ROWS.json").read_text())
    assert len(rows)==24 and [r["cohort_index"] for r in rows]==list(range(24))
    entries=[json.loads(x) for x in (raw/"JOBS.jsonl").read_text().splitlines()]
    assert [k["kind"] for k in entries]==["build_incumbent","build_structure"]+["capture_incumbent"]*24+["structure","verify"]*24
    assert all(k["return_code"]==0 for k in entries)
    summ=json.loads((raw/"SUMMARY.json").read_text())
    assert summ["stop_reason"] is None and not summ["advance_to_fixed_only"]
    assert summ["verified_shortest"]==24 and summ["pair_screen_complete"]==24
    assert all(not summ[k] for k in ("G_case","F_case","L_case"))
    totals={key:sum(r[key] for r in rows) for key in KEYS}
    leftovers=[]
    for r in rows:
        key=f"{r['cohort_index']:04d}"
        leaf=raw/"captures"/key
        s=json.loads((leaf/"structure.json").read_text())
        v=json.loads((leaf/"verification.json").read_text())
        assert r["case_status"]=="verified_shortest" and v["status"]=="all_positives_match"
        assert r["screen_reference"]==v["screen_reference"]=="match"
        assert r["negative_reference_unknown"]==v["negative_reference_unknown"]==0
        assert r["verified_shortest"] if "verified_shortest" in r else r["replay_status"]=="shortest"
        candidate_pool=r["visited_pairs"]-r["e0_pairs"]-r["rejected_L48"]-r["rejected_support"]
        assert candidate_pool==s["eligible_pairs"]==len(s["attempted_pairs"])
        assert r["geometry_unknown"]==r["geometry_capped"]==r["dag_capped"]==0
        assert r["full_1win_true"]==r["full_2win_true"]==0
        assert len(s["attempted_pairs"])*2==v["negative_reverified"]==r["negative_reverified"]
        for p in s["attempted_pairs"]:
            assert p["geometry_completed"]==1 and p["one"]==p["two"]=="no"
            assert p["one_certificate"] is None and p["two_certificate"] is None and not p["witnesses"]
            leftovers.append(dict(case=r["cohort_index"],X=r["X"],state_i=p["i"],state_j=p["j"],
                lower_bound=p["lb"],conflict_colors=p["conflicts"],exact_1_window="no",exact_2_windows="no",
                independent_1_and_2_window_negative="yes"))
    assert totals["total_pairs"]==totals["visited_pairs"]
    assert totals["visited_pairs"]==sum(totals[k] for k in ("rejected_L48","rejected_support","exact_geometry_no"))
    with (stage/"EXACT_WINDOW_NEGATIVES.csv").open("w",newline="") as fp:
        w=csv.DictWriter(fp,fieldnames=list(leftovers[0]),lineterminator="\n")
        w.writeheader();w.writerows(leftovers)
    layers=[]
    for lo,hi in ((0,256),(257,1024),(1025,10**9)):
        xs=[r for r in rows if lo<=r["X"]<=hi]
        layers.append(dict(min_X=lo,max_X=None if hi>1000000 else hi,cases=len(xs),
                           **{k:sum(r[k] for r in xs) for k in ("visited_pairs","rejected_L48","rejected_support","exact_geometry_no","geometry_unknown")}))
    aggregate={
        "fixed_cases":24,"G":0,"F":0,"L":0,"advance":False,"independent_state_scope_matches":24,
        "all_old_legal_shortest":24,"exact_window_candidates":len(leftovers),
        "cases_reaching_exact_geometry":sum(r["work_geo_start"]>0 for r in rows),
        "totals":totals,"fixed_strata":layers,
        "case_min_edit_lb_range":[min(r["edit_lb_min"] for r in rows),max(r["edit_lb_min"] for r in rows)],
        "X_range":[min(r["X"] for r in rows),max(r["X"] for r in rows)],
        "Q_range":[min(r["Q"] for r in rows),max(r["Q"] for r in rows)],
        "job_counts":dict(Counter(k["kind"] for k in entries)),
        "raw_internal_manifest_sha256":sha256((raw/"RESULTS_SHA256.json").read_bytes()).hexdigest(),
        "summary_sha256":sha256((raw/"SUMMARY.json").read_bytes()).hexdigest(),
    }
    (stage/"STRUCTURAL_BREAKDOWN.json").write_text(json.dumps(aggregate,indent=2,sort_keys=True)+"\n")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("raw",type=Path);p.add_argument("out",type=Path)
    a=p.parse_args();output(a.raw,a.out)
