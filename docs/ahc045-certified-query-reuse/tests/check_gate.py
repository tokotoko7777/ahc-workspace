#!/usr/bin/env python3
"""Run only after candidate/control freeze. Predetermined in GATE_DRAFT.md."""
from argparse import ArgumentParser
from collections import defaultdict
from pathlib import Path
import csv,json
P=ArgumentParser()
P.add_argument("root",type=Path)
P.add_argument("--candidate",default="candidate")
P.add_argument("--controls",nargs="+",default=["old","single_budget","stronger_single","shadow"])
a=P.parse_args()
N=(("nat",60),("mid",14),("dense",16),("narrow",12))
rows={}
for split,expected in N:
    arm={k:{} for k in [a.candidate]+a.controls}
    manifest=json.loads((a.root/f"dev/hold_{split}/manifest.json").read_text())
    known={r["seed"]:r["sha256"] for r in manifest["rows"]}
    with (a.root/f"results/hold_{split}.csv").open() as f:
        f=csv.DictReader(f)
        for r in f:
            key=r['seed'];assert key not in arm[r["arm"]]
            assert r['input_sha']==known[key]
            assert int(r['queries'])<=int(r['q'])==400 and int(r['score'])>0
            assert int(r['exact_small'])+int(r['subset_small'])==int(r['eligible_small'])
            if split=="narrow" and r['arm']==a.candidate:
                assert int(r["cut_actions"])==0 and int(r["l"])==3
            arm[r['arm']][key]=r
    assert len(known)==expected and all(set(z)==set(known) for z in arm.values())
    rows[split]=arm
assert sum(len(rows[k][a.candidate]) for k,s in N)==len(set.union(*(set(rows[k][a.candidate]) for k,s in N)))
output={};gate=True
for ref in a.controls:
    data=defaultdict(list)
    for split,X in rows.items():
        for key,x in X[a.candidate].items():
            y=X[ref][key];v,u=int(x["score"]),int(y["score"])
            data[split].append(dict(d=v-u,b=u,wall=float(x['wall']),s=key))
    report={}
    for s,D in data.items():
        ds=[x['d'] for x in D];T=sum(x['b'] for x in D)
        state=dict(total=T+sum(ds),against=T,delta=sum(ds),pct=100*sum(ds)/T,trim=sum(ds)-min(ds),
                 wins=sum(d<0 for d in ds),ties=ds.count(0),losses=sum(d>0 for d in ds),
                 worst_pct=100*max(x['d']/x['b'] for x in D),max_wall=max(x['wall'] for x in D))
        report[s]=state
        if s=="nat":
            if ref=="shadow":
                state["pass"]=state['delta']<0
            else:
                state["pass"]=10000*sum(ds)<=-15*T and state["trim"]<0 and state["wins"]>state["losses"]
            state["pass"]&=all(100*x['d']<=3*x['b'] for x in D)
        else:
            state["pass"]=(ref!="old" or 10000*sum(ds)<=25*T)
        state["pass"]&=state["max_wall"]<=1.85
        gate&=state["pass"]
    report['hard_pooled_delta']=sum(q['delta'] for s,q in report.items() if s!='nat')
    report['hard_pass']=report['hard_pooled_delta']<0
    gate&=report['hard_pass']
    output[ref]=report
print(json.dumps(dict(adopted=gate,rows=output),ensure_ascii=False,indent=2))
raise SystemExit(0 if gate else 1)
