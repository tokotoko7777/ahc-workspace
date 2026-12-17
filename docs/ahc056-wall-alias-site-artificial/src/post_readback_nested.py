"""Post-hoc robustness check. Read frozen artificial traces only, never compile or generate."""
import json,sys,collections
from pathlib import Path
from audit import make,replay

def main(cases,programs,counts,out):
    cs=json.loads(Path(cases).read_text())
    desc=json.loads(Path(counts).read_text())
    rs=[json.loads(x)for x in Path(programs).read_text().splitlines()]
    assert len(cs)==len(desc)==len(rs)==96
    c0={x["name"]:x for x in cs}; r0={x["name"]:x for x in rs}
    result=[]
    for x,a in zip(desc,rs):
        nm=x["name"];f=c0[nm]
        assert a["name"]==nm and nm==f["name"]
        mate=nm[:-1]+("2" if nm[-1]=="1" else "1")
        ff=c0[mate];b=r0[mate]
        assert all(f[k]==ff[k]for k in ("goals","edges","classic","X"))
        prev=min(x["old"],x["best"]["R"],x["best"]["S"])
        best=prev
        copied=None
        for i,row in enumerate(b["slots"]):
            for arm in ("R","S"):
                o=row[arm]["program"];p=row[arm]["path"]
                if o is None or len(p)-1>f["T"] or len(o[-1])>f["T"]:continue
                v=sum(o[:2])
                if v<best:
                    replay(f,make(f),p,o)
                    best=v;copied={"from":mate,"slot":i,"arm":arm,"T":f["T"],"path":p,"program":o}
        result.append({"name":nm,"prior_verdict":x["verdict"],"D":x["best"]["D"],
                       "original_old_union":prev,"strong_old_union_with_other_slack":best,
                       "copied_legal_program":copied})
    original=sum(x["original_old_union"]for x in result)
    nested=sum(x["strong_old_union_with_other_slack"]for x in result)
    candidate=sum(x["D"]for x in result)
    strict=[u["name"] for u in result if u["prior_verdict"]=="strict"
                         and u["D"]<u["strong_old_union_with_other_slack"]]
    report={"readback_only":True,"old_awarded_original":original,"old_awarded_cross_budget":nested,
            "candidate":candidate,"after_excluding_one_max_gain":
             candidate-nested-min(0,min(x["D"]-x["strong_old_union_with_other_slack"] for x in result)),
            "unchanged_gate":True,"strict_still_beats_copied_program":strict,
            "old_improved_from_stored_other_budget":sum(x["copied_legal_program"] is not None for x in result),
            "distribution_candidate_minus_cross_budget":dict(collections.Counter(x["D"]-x["strong_old_union_with_other_slack"]for x in result)),
            "details":result}
    Path(out).write_text(json.dumps(report,sort_keys=True,indent=2)+"\n")
    print(json.dumps({k:v for k,v in report.items() if k!="details"},sort_keys=True))
if __name__=="__main__":
    assert len(sys.argv)==5
    main(*sys.argv[1:])
