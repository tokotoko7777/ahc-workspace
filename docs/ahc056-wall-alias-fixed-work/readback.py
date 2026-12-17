"""Re-aggregate the saved fixed-work evidence without reading raw archives or executing solvers."""
import csv
import hashlib
import json
from collections import Counter
from pathlib import Path

root=Path(__file__).resolve().parent
r=root/"result"
roles=["OLD","WALL","S","RPLUS"]
with (root/"ROSTER.csv").open(newline="") as f:
    rr=list(csv.DictReader(f))
actual=[json.loads(s) for s in (r/"per_case.jsonl").read_text().splitlines()]
summary=json.loads((r/"summary.json").read_text())
art=json.loads((r/"artificial_QA.json").read_text())
proof=json.loads((r/"archive_proof.json").read_text())
opened=json.loads((r/"OPEN.json").read_text())
locks=json.loads((r/"LOCK_EVENTS.json").read_text())
assert locks["lock"]==opened["lock"]==[65040,1222241]
assert locks["cpu"]==opened["cpu"]==8 and locks["acquired"]==opened["acquired"]<=locks["released"]
assert hashlib.sha256((root/"ROSTER.csv").read_bytes()).hexdigest()==opened["sealed"]["ROSTER.csv"]
assert len(rr)==len(actual)==20
assert art["positive"]["arms"]["WALL"]["best_score"]==6
assert art["positive"]["index_and_independent_bruteforce"]==[[[1,1],6]]
assert not art["next_read_negative"]["index_and_independent_bruteforce"]
assert art["next_read_negative"]["forced_counterexample_independent_rejection"]=="missing_rule"
for source, count in (("stationary-probe/probe",24),("slack-route/probe",16)):
    s=proof[source]
    assert s["permitted_members"]==count
    assert s["members_read"]+s["missing_or_unusable_members"]==count
    if s["status"]=="SIGNED_ARCHIVE_MATCH":
        assert s["expected_sha256"]==s["observed_sha256"] and s["expected_bytes"]==s["observed_bytes"]
good=[]
for x,y in zip(rr,actual):
    assert all(x[k]==y[k] for k in ("cohort","file","seed","X","T","free_T_minus_base"))
    if y["status"]=="UNKNOWN":
        assert y["reason"]
        continue
    good.append(y)
    assert y["status"]=="VERIFIED"
    assert all(x[k]==y[k] for k in ("input_sha256","stdout_sha256","old_motion_sha256"))
    assert y["compact_score"]<=y["raw_score"] and y["compact_score"]==y["compact_C"]+y["compact_Q"]
    assert set(y["arms"])==set(roles)
    for arm in roles:
        packet=y["arms"][arm]
        z=packet["summary"]
        assert z["arm"]==arm and z["base_score"]==y["compact_score"]
        assert z["best_score"]==z["best_C"]+z["best_Q"]<=z["base_score"]
        assert z["best_C"]>=y["compact_C"] and z["best_Q"]>=y["compact_Q"]-1
        assert z["allocated"]<=32 and z["readouts"]<=256
        assert z["allocated"]==z["legal"]+z["failed"]==len(packet["candidates"])
        assert bool(z["candidate_cap_hit"])==(z["allocated"]==32)
        assert bool(z["readout_cap_hit"])==(z["readouts"]==256)
        assert sum(z["proposals_by_kind"].values())==z["readouts"]
        assert sum(z["legal_by_kind"].values())==z["legal"]
        assert int(y["X"])<=z["best_steps"]<=int(y["T"])
        if z["best_kind"]=="BASE":
            assert z["best_sha256"]==y["compact_sha256"] and z["best_score"]==z["base_score"]
        else:
            assert z["best_score"]<z["base_score"]
        legal=[]
        for i,c in enumerate(packet["candidates"],1):
            assert c["index"]==i and i<=c["reads_before"]<=z["readouts"]
            if c["status"]=="LEGAL":
                assert c["score"]==c["C"]+c["Q"]
                assert int(y["X"])+c["inserted"]==c["steps"] and c["steps"]<=int(y["T"])
                legal.append(c)
            else:
                assert c["status"]=="INVALID" and c["invalid_reason"]
        assert len(legal)==z["legal"]
        assert min([y["compact_score"],*[c["score"] for c in legal]])==z["best_score"]
assert summary["roster"]==20 and summary["verified"]==len(good)
assert summary["unknown"]==20-len(good)
assert sum(s["raw_score"] for s in good)==summary["total_absolute_raw_parent"]
assert sum(s["compact_score"] for s in good)==summary["total_absolute_common_compacted_parent"]
for arm in roles:
    xs=[i["arms"][arm]["summary"] for i in good]
    z=summary["arms"][arm]
    for k in ("best_score","readouts","allocated","legal","failed","candidate_cap_hit","readout_cap_hit"):
        assert sum(x[k] for x in xs)==z[k]
    assert z["nominal_cases"]==20 and z["verified_cases"]==len(xs) and z["unknown_cases"]==20-len(xs)
    assert z["best_kinds"]==dict(Counter(x["best_kind"] for x in xs))
for role in ("OLD","S","RPLUS"):
    a=[x["arms"]["WALL"]["summary"]["best_score"]-x["arms"][role]["summary"]["best_score"] for x in good]
    z=summary["WALL_minus_controls"][role]
    assert z=={"difference":sum(a),"W":sum(x<0 for x in a),"T":sum(x==0 for x in a),
               "L":sum(x>0 for x in a),"unknown":20-len(a)}
print("READBACK_OK: fixed used development",len(good),"of 20, preserved 80 arm denominators; no official or timing")
