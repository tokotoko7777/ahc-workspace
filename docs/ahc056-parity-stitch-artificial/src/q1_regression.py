"""One fixed readback of the existing artificial catalogue only."""
import json,sys
from pathlib import Path

DIR=(-5,5,-1,1)
def prior_mapping_conflict(row):
    name,ed,go,ds,_=row
    p=[go[0]]
    for d in ds:p.append(p[-1]+DIR[d])
    p.pop()
    words=["".join("UDLR"[ds[j]] for j in range(i,len(ds)) if p[j]==p[i])
           for i in range(len(ds))]
    # Candidate orders are tied by integer direction (UDLR), not ASCII order.
    ordered=sorted(set(words),key=lambda w:tuple("UDLR".index(x) for x in w))
    reps=[x for x in ordered if not any(y!=x and y.startswith(x) for y in ordered)]
    first={}
    for i,x in enumerate(words):
        c=next((y for y in reps if y.startswith(x)))
        nxt=next((j for j in range(i+1,len(p)) if p[i]==p[j]),None)
        if nxt is None:continue
        succ=next(y for y in reps if y.startswith(words[nxt]))
        if c in first and first[c][1]!=succ:
            a,b=first[c]
            return {"case":name,"X":len(ds),"coords":p,"goals":go,"word":words,
                    "representatives":reps,"conflict_at":[a,i],
                    "shared_current":c,"inconsistent_old_next":[b,succ],
                    "correct_det_next":next(y for y in reps if y.startswith(c[1:]))}
        first[c]=(i,succ)
    return None

def main(cat,abort,completed,output):
    rows=json.loads(Path(cat).read_text())
    conflicts=[x for r in rows if (x:=prior_mapping_conflict(r)) is not None]
    assert conflicts
    lines=Path(abort).read_bytes().splitlines(keepends=True)
    complete=[]
    for e in lines:
        if not e.endswith(b'\n'):
            break
        complete.append(json.loads(e))
    first_failure=next(x for x in conflicts)
    shortest=min(conflicts,key=lambda x:(x["X"],x["case"]))
    controls_equal=0
    full_list=[]
    with open(completed) as fixed:
        for one,l in zip(rows,fixed,strict=True):
            c=json.loads(l)
            assert c["name"]==one[0]
            full_list.append(c)
    for a,b in zip(complete,full_list[:len(complete)],strict=True):
        assert a["name"]==b["name"]
        old=a["arms"].pop("Q1")
        new=b["arms"].pop("Q1")
        assert a==b and old[:2]==new[:2]
        controls_equal+=1
    def witness(x):
        r=next(y for y in full_list if y["name"]==x["case"])
        x["corrected_Q1_CQ"]=r["arms"]["Q1"][:2]
        return x
    result={"frozen_catalogue_size":len(rows),"prior_valid_prefix":len(complete),
            "unchanged_other_arms_in_prefix":controls_equal,
            "predecessor_complete_excluding_partial_bytes":sum(map(len,lines[:len(complete)])),
            "whole_catalogue_fault_count":len(conflicts),
            "first_catalogue_failure":witness(first_failure),
            "shortest_catalogue_repro":witness(shortest)}
    Path(output).write_text(json.dumps(result,sort_keys=True,indent=2)+"\n")
    print(json.dumps(result,sort_keys=True))

if __name__=="__main__":
    assert len(sys.argv)==5
    main(*sys.argv[1:])
