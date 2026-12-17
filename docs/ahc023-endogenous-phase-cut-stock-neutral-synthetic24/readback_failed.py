"""Audit failed v1 receipts without re-executing any solver, fixture or scoring code."""
from collections import Counter
import csv
import hashlib
import itertools
import json
from pathlib import Path

def checked(ok, why):
    if not ok:
        raise ValueError(why)

def raw(p):
    return list(csv.reader(Path(p).open(), delimiter="\t"))

def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()

hand = {a[0]:a for a in raw("hand_truth.tsv")[1:]}
truth = raw("raw-v1/truth.tsv")
compare = raw("raw-v1/comparison.tsv")
checked(truth[-1] == ["truth_end","24","1"],"independent truth footer")
truths = {f[1]:f for f in truth[:-1]}
checked(len(truths)==len(hand)==24 and set(truths)==set(hand),"truth roster mismatch")
counts = Counter(f[0] for f in compare)
checked(counts == {"sweep_error":576,"case":24,"summary":1}, "different retained row types")
checked(Path("raw-v1/comparison.exitcode").read_text().strip()=="4", "unexpected comparison exit")
errs = {tuple(f[1:4]):f[-1] for f in compare if f[0]=="sweep_error"}
checked(len(errs)==576, "sweep errors repeated")
checked(set(errs)==set(itertools.product(hand, map(str,range(8)), ["S","J","L0"])), "expected arms missing")
checked(set(errs.values())=={"logical scans incomplete"}, "non-counter faults are present")
tkn = iter(Path("fixtures24.txt").read_text().split())
checked(next(tkn)=="AHC023_PHASE_CUT_TOYS_V1" and next(tkn)=="24","fixtures signature")
pile={}
for _ in range(24):
    checked(next(tkn)=="CASE","missing fixture");
    name=next(tkn)
    for _ in range(3): next(tkn)
    checked(next(tkn)=="EDGES","missing edges")
    for _ in range(2*int(next(tkn))): next(tkn)
    checked(next(tkn)=="TYPES","missing types")
    type_data=[tuple(int(next(tkn)) for _ in range(3)) for _ in range(int(next(tkn)))]
    value=dict()
    k=0
    for s,d,c in type_data:
        for _ in range(c):
            value[k]=d-s+1
            k+=1
    checked(next(tkn)=="SCOPE","missing scope");next(tkn)
    checked(next(tkn)=="PARENT","missing parent")
    z=[]
    for _ in range(int(next(tkn))):
        q,v,p=map(int,(next(tkn),next(tkn),next(tkn)))
        checked(next(tkn)=="A","fixture carries non-pinned parent")
        z.append((q,v,p))
    checked(next(tkn)=="END","missing fixture terminator")
    pile[name] = (sum(value[q] for q,_,_ in z),
                  "".join(f"{q}:{v}:{p};" for q,v,p in sorted(z)))
cases={f[1]:f for f in compare if f[0]=="case"}
tot_actual_truth=tot_bound=closed=opened=0
fo=[]
for name,f in truths.items():
    m=hand[name]
    checked(f[0]=="truth" and f[2:6]==m[1:5] and f[6]==f[7]==m[7] and f[-2]=="1","truth value or fixture identity")
    tot_actual_truth += int(f[8])
    tot_bound += int(f[9])
    closed += int(f[5])==0
    opened += int(f[5])==1
    c=cases[name]
    parent,serial=pile[name]
    checked(c[2:6]==f[2:6] and int(c[6])==parent and c[7]==f[7],"fallback case identity")
    checked(list(map(int,c[8:13]))==[parent,parent,parent,0,24] and c[13:]==[serial,serial,serial],"non-parent row still present")
    fo.append(dict(case=name,truth=int(f[7]),recorded_status="only immutable parent fallback",
                   parent=parent, score_S=None, score_J=None, score_L0=None,
                   missing_sweeps=24,
                   late_fill_pad=int(f[14]), slot_candidates=int(f[12])))
checked((closed,opened)==(12,12),"not paired")
sf=next(f[1:] for f in compare if f[0]=="summary")
sm=dict(zip(sf[::2],map(int,sf[1::2])))
checked(sm["case_integrity"]==0 and sm["errors"]==576 and sm["integrity"]==0 and sm["gate"]==0,"unexpected v1 summary")
old=Path("phase_cut_24.cpp").read_bytes()
new=Path("phase_cut_24_counterfix.cpp").read_bytes()
before=b"return n.raw_scan+n.repair_pass+n.repair_slot+n.fill_pass+n.fill_slot;"
after=b"return n.raw_scan+n.repair_pass+n.repair_slot+n.fill_slot;"
checked(old.count(before)==1 and old.replace(before,after)==new, "correction touches more than scan counter")
spec_scans=sum(24*(2+q["late_fill_pad"]*(1+2*q["slot_candidates"])) for q in fo)
spec_err=sum(24*q["late_fill_pad"] for q in fo)
print(json.dumps(dict(status="inconclusive_no_arm_scores_archived",closed=closed,opened=opened,
        verified_truth_cases=24,enumerated_truth_leaves=tot_actual_truth,
        legal_truth_leaves=tot_bound,
        source_sha256=sha("phase_cut_24.cpp"),truth_sha256=sha("raw-v1/truth.tsv"),
        comparison_sha256=sha("raw-v1/comparison.tsv"),
        tried_sweeps=len(errs), archived_valid_arm_sweeps=0, fallback_parent_rows=24,
        bad_counter_difference="v1 adds one non-BFS fill_pass counter per fill pass",
        diagnostic_spec_only_counts=[spec_scans,spec_err], proposed_source_sha256=sha("phase_cut_24_counterfix.cpp"),
        proposed_source_executed=False, cases=fo),ensure_ascii=False,indent=2))

