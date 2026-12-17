"""Independent evidence audit for these new small grids only; no solver import."""
from collections import Counter
import csv
import json
import sys
from pathlib import Path

faults = ["normal","double_count","offset_slots","ticket_collision","cut_repair","cut_fill","torn_guard"]
p = Path(sys.argv[1] if len(sys.argv)>1 else "raw-v2")
def rows(path):
    return list(csv.reader(path.open(),delimiter="\t"))
def require(b,reason):
    if not b: raise ValueError(reason)
def tokens(l,k):
    return tuple(int(next(l)) for _ in range(k))
t = iter(Path("fixtures.txt").read_text().split())
require(next(t)=="METER_NEW_GRID_V1" and next(t)=="4","new roster")
cases={}
for _ in range(4):
    require(next(t)=="CASE","missing fixture")
    n=next(t); h,w,T,root=tokens(t,4)
    require(next(t)=="EDGES","edges")
    edge=[tokens(t,2) for _ in range(int(next(t)))]
    adj=[set() for _ in range(h*w)]
    for a,b in edge:
        adj[a].add(b);adj[b].add(a)
    require(next(t)=="TYPES","types")
    typ=[tokens(t,3) for _ in range(int(next(t)))]
    ids=[k for k,(_,_,cap) in enumerate(typ) for _ in range(cap)]
    def positions(block):
        require(next(t)==block,"plan block")
        return [tokens(t,3) for _ in range(int(next(t)))]
    base,raw=positions("BASE"),positions("RAW")
    require(next(t)=="REPAIR","repair")
    repair=[int(next(t)) for _ in range(int(next(t)))]
    fill=positions("FILL")
    require(next(t)=="END","fixture footer")
    cases[n]=dict(h=h,w=w,T=T,root=root,adj=adj,types=typ,ids=ids,base=base,raw=raw,repair=repair,fill=fill)
require(next(t,None) is None,"extra fixture input")
hand={}
for n,*z in rows(Path("hand_expected.tsv"))[1:]:
    hand[n]=dict(zip(("raw","focus","v","focus_bad","nscan","repair","fill"),[int(v) for v in z[:5]]+z[5:]))
require(set(cases)==set(hand),"frozen roster differs")

def serial(a):
    return "".join(":".join(map(str,s))+";" for s in sorted(a)) or "-"
def parse(s):
    return [] if s=="-" else [tuple(map(int,v.split(":"))) for v in s.rstrip(";").split(";")]
def independent_shape(q,plan):
    ids=q["ids"];N=q["h"]*q["w"];u=[0]*len(q["types"]);busy=[set() for _ in range(N)];seen=set()
    for i,v,P in plan:
        require(0<=i<len(ids) and i not in seen and 0<=v<N,"declared placement identity")
        seen.add(i);s,d,cap=q["types"][ids[i]]
        require(1<=P<=s and not busy[v].intersection(range(P,d+1)),"closed overlap or planting deadline")
        busy[v].update(range(P,d+1));u[ids[i]]+=1
        require(u[ids[i]]<=cap,"stock exceeded")
    spare=",".join(str(z[2]-u[k]) for k,z in enumerate(q["types"]))
    encoded="".join(str(sum(1<<t for t in b))+"," for b in busy)
    return spare,encoded
def independent_shape_bytes(q,text):
    ans,spare,encoded=text.split("|")
    plan=parse(ans)
    require(serial(plan)==ans and independent_shape(q,plan)==(spare,encoded),"transaction has incorrect state")
    return plan
def phase(q,plan,focus,v0):
    # Independent calendar lists: keep planting/harvest separated and use sets.
    a=[(v,P,q["types"][q["ids"][i]][1]) for i,v,P in plan]
    bad=miss=0
    for growing in range(1,q["T"]+1):
        for typ in ("before_plant","to_harvest"):
            def block(P,D):
                return P<growing<=D if typ=="before_plant" else P<=growing<D
            blocked={v for v,P,D in a if block(P,D)}
            todo=[] if q["root"] in blocked else [q["root"]]
            found=set(todo)
            for u in todo:
                for v in q["adj"][u]:
                    if v not in blocked and v not in found:
                        todo.append(v);found.add(v)
            for v,P,D in a:
                when=P if typ=="before_plant" else D
                t=growing-1 if typ=="before_plant" else growing
                if when==growing and v not in found:
                    bad+=1
                    miss+=int(t==focus and v==v0)
    return bad,miss
def fnv64(s):
    h=14695981039346656037
    for c in s.encode():
        h=(h^c)*1099511628211 % (1<<64)
    return f"{h:016x}"
def work_keys(q):
    a=[("raw",-1,-1)]
    for i in range(2):
        a.append(("repair_base",i,-1))
        a.extend(("repair_slot",i,j) for j in range(len(q["repair"])))
    a.append(("post_repair",-1,-1))
    a.extend(("fill_slot",i,j) for i in range(2) for j in range(len(q["fill"])))
    return a
def inspect_log(path):
    tr=False;done=[]
    for line in rows(path):
        if line[-1]!="END":
            require(not tr,"multiple torn rows");tr=True
        else:
            require(not tr,"valid record appended after torn line")
            done.append(line[:-1])
    return done,tr
result=rows(p/"stdout.tsv")
require(result[-1]==["suite","28","4","24"],"fixed suite receipt")
runs={(v[1],v[2]):v[3:] for v in result[:-1] if v[0]=="run"}
require(len(runs)==28 and set(runs)=={(n,f) for n in cases for f in faults},"run rows")
journal_files={m.name for m in (p/"journals").glob("*.tsv")}
require(journal_files=={f"{k}__{f}.tsv" for k,f in runs},"missing or unexpected journal")
audit=Counter()
detail=[]
for (name,mode), rep in runs.items():
    q,h=cases[name],hand[name]
    test,torn=inspect_log(p/"journals"/f"{name}__{mode}.tsv")
    require(test[0][0]=="edition" and test[0][2:]==[name,mode,serial(q["base"])],"journal edition")
    start=[v[1:] for v in test if v[0]=="scan_start"];end=[v[1:] for v in test if v[0]=="scan_finish"]
    keys=[(v[1],int(v[2]),int(v[3])) for v in start]
    tape=work_keys(q)
    require(len(tape)==h["nscan"],"hand BFS count")
    require(len(start)==int(rep[0]) and len(end)==int(rep[1]),"external call count")
    require(not torn or mode=="torn_guard","unexpected damaged output")
    if mode=="offset_slots":
        wanted=tape[:];j=wanted.index(("fill_slot",0,1));wanted[j]=("fill_slot",0,0)
        require(keys==wanted and Counter(keys)!=Counter(tape),"did not detect equal-total offset")
        audit["equal_total_offset"]+=1
    elif mode in {"cut_repair","cut_fill"}:
        part="repair_slot" if mode=="cut_repair" else "fill_slot"
        j=tape.index((part,0,0))
        require(keys==tape[:j+1] and len(start)==len(end)+1,"cut did not preserve start only")
        audit["incomplete_calls"]+=1
    else:
        require(keys==tape,"known normal coordinates changed")
    repeated=len(set(v[0] for v in start))!=len(start)
    require(repeated==(mode=="ticket_collision"),"wrong unique-ID behavior")
    if repeated:audit["duplicate_actual_id"]+=1
    # Direct validation of the saved schedule and its stock; no agreement inferred by label.
    drafts={v[1]:v[2:] for v in test if v[0]=="draft"}
    count=1 if mode=="cut_repair" else 2 if mode=="cut_fill" else 3
    require(list(drafts.keys())==["raw","after_repair","after_fill"][:count],"lost or inferred draft")
    for stage,(basic,spare,digest,missed,label) in drafts.items():
        plan=parse(basic); stk,mask=independent_shape(q,plan)
        require(stk==spare and digest==fnv64(f"{basic}|{stk}|{mask}") and label=="uncommitted","draft integrity")
        fact=phase(q,plan,h["focus"],h["v"])
        expected=(h["raw"],h["focus_bad"]) if stage=="raw" else (0,0)
        roster=serial(q["raw"]) if stage=="raw" else h["repair"] if stage=="after_repair" else h["fill"]
        require(fact==expected and missed==str(fact[0]) and basic==roster,"draft mismatch")
        audit["durable_drafts"]+=1
    returned=serial(q["base"])
    if mode=="normal": returned=h["fill"];audit["commit"]+=1
    require(int(rep[2])==int(mode=="normal") and rep[-1]==returned,"unexpected commit or fallback")
    require(sum(v[0]=="commit" for v in test)==int(mode=="normal"),"commit in error output")
    require(sum(v[0]=="independent_validation" for v in test)==int(count==3),"final independent report absent")
    if mode=="normal":
        require(phase(q,parse(returned),h["focus"],h["v"])==(0,0),"committed an illegal plan")
    else: audit["rejected_but_saved"]+=1

    n_active_cut=0; local_restores=0;final_cut_records=0
    for kind,pr,sl,active,finished,before,during,after in [v[1:] for v in test if v[0]=="rollback"]:
        x,y,z=[independent_shape_bytes(q,r) for r in (before,during,after)]
        require(before==after and x==z,"state changed across rollback")
        require((before!=during)==(active=="active"),"changed-branch flag")
        if active=="active":
            require(abs(len(x)-len(y))==1,"more than one ID changed in a probe")
            # Stock is tracked independent of per-cell occupancy.
            require(independent_shape(q,x)[0]!=independent_shape(q,y)[0],"live count not rolled back")
            audit["active_rollbacks"]+=1
        if finished=="cut":
            final_cut_records+=1
            if active=="active":
                n_active_cut+=1; audit["active_cut_rollbacks"]+=1
        local_restores+=1
    if mode in {"cut_repair","cut_fill"}:
        require(final_cut_records==1 and n_active_cut==int("_closed" in name),"fault missed active edit")
    else:require(final_cut_records==0,"unexpected transaction abort")
    audit["rollbacks"]+=local_restores
    if torn:audit["torn_preserves_drafts"]+=1
    detail.append(dict(case=name,mode=mode,calls=len(start),completed=len(end),saved_drafts=count,
                       returned=returned,successful=mode=="normal",rolled_back=local_restores))
require(audit["active_cut_rollbacks"]==4 and audit["rejected_but_saved"]==24,"suite results absent")
require(audit["equal_total_offset"]==4 and audit["duplicate_actual_id"]==4 and audit["torn_preserves_drafts"]==4,
        "corrupt event coverage")
print(json.dumps(dict(totals=audit,details=detail),ensure_ascii=False,indent=2))

