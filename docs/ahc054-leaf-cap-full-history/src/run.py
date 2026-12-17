"""Frozen finite prior, full independent replay, and stage-by-stage causal flags."""
from collections import Counter
from pathlib import Path
import gzip
import json
import sys

from geometry import shapes,orders
from independent import literal, reachable,visible
from kernel import Grid

P,RAY,FRESH,K,COMP,E,WALL,OLD,NEW,WHY,B,AFTER,SKIP,NEXT=range(14)

def jdump(p,x):
    p.write_text(json.dumps(x,sort_keys=True,ensure_ascii=False,indent=2)+"\n")

def mechanical_only(x):
    return (x[P],x[OLD],x[NEW],x[WHY],x[B],x[AFTER],x[NEXT])

def public_only(x):
    return (x[P],tuple(x[RAY]),tuple(x[WALL]),tuple(x[K]),x[NEXT])

def obs_turn(rows,v):
    return next((i for i,x in enumerate(rows) if v in x[FRESH]),None)

def first_public_diff(a,d):
    return next((i for i,(x,y) in enumerate(zip(a,d)) if public_only(x)!=public_only(y)),min(len(a),len(d)))

def guard_local():
    # Post-observation provisional masks from the static proof. No whole-history
    # status is inferred. An old true leaf v can hide only q, a true wall.
    p=(2,3)
    v,q=(1,3),(0,3)
    common={(1,1),(1,2)}
    all_cells={(r,c) for r in range(3) for c in range(5)}
    real={(2,c) for c in range(5)}|{(1,0),v,(0,0),(0,1),(0,2)}
    vx=visible(3,5,p,real)
    vy=visible(3,5,p,real-{v})
    assert q in vx and q not in vy and v in vx and v in vy
    old,new=[reachable(3,5,all_cells-z,p) for z in (common|{q},common|{v})]
    a,b=(1,0),(0,2)
    assert q not in old and new[q]==(4,3)
    assert old[a]==new[a]==(4,2)
    assert old[b]==(7,2) and new[b]==(5,3)
    return {"shape":[3,5],"p":p,"v":v,"q":q,"positive_same_first":[old[a],new[a]],
            "negative_loses_first":[old[b],new[b]],"independent_q_distance":new[q]}

def make_plans(g):
    f=g.g
    v,vc,q,qc=map(g.id,(f.cap,f.safe,f.q,f.safeq))
    assert len({v,vc,q,qc})==4
    for u,w in ((v,q),(vc,qc)):
        a=g.contacts(u)
        assert len(a)==1 and a[0] in g.ib and u in (g.old-set(g.ib))
        dr,dc=f.cap[0]-f.q[0],f.cap[1]-f.q[1]
        r,c=g.point(u)
        assert g.point(a[0])==(r+dr,c+dc) and g.point(w)==(r-dr,c-dc)
        assert w not in g.initial
    assert g.id(f.w_seen) not in {v,vc,q,qc} and g.id(f.w_seen) not in g.initial
    out={"A":g.old,"S":g.old,"C":g.old-{vc},"D":g.old-{v}}
    info={}
    for n,r in out.items():
        a=g.inspect(r)
        assert a["d"]==len(g.b)-1 and a["edges"]==a["size"]-1
        xy={g.point(z) for z in r}
        y=reachable(f.h,f.w,xy,f.b[0])
        assert set(y)==xy and y[f.b[-1]][0]==len(g.b)-1
        assert not any(z in g.ib for z in g.old-r)
        assert r<=g.initial and g.s in r and g.f in r
        assert len(g.initial-r)==int(n in ("D","C"))
        info[n]=a
    return out,info,(v,vc,q,qc)

def orig_reverse(g,row):
    p,z=row[P],row[NEXT]
    return p in g.ib and z in g.ib and g.ib[z]+1==g.ib[p]

def ref_h(g,a,w):
    i=obs_turn(a,w)
    if i is None: return None,"w_never_seen",(None,None)
    if w not in a[i][WALL] or a[i][WHY]!="keep": return None,"w_does_not_hold_target",(i,None)
    stop=next((n for n in range(i+1,len(a)) if a[n][NEW]!=a[i][NEW]
               or a[n][WHY]!="keep"),len(a))
    cur=i
    while cur<stop:
        if not orig_reverse(g,a[cur]):
            cur+=1
            continue
        j=cur
        while j<stop and orig_reverse(g,a[j]):
            j+=1
        if j-cur>=4:
            return (cur,j),"H",(i,stop)
        cur=j
    return None,"no_4_old_reverse_before_redraw",(i,stop)

def cover(g,a,x,n,w,qv,cap):
    if len(x)<n: return False,"terminated"
    for i,(row,other) in enumerate(zip(a[:n],x[:n])):
        if mechanical_only(row)!=mechanical_only(other):
            return False,f"mechanical:{i+1}"
        if set(row[RAY])^set(other[RAY]) not in (set(),{qv}):
            return False,f"other-ray:{i+1}"
        if (set(row[WALL])^set(other[WALL]))-{qv,cap}:
            return False,f"other-wall:{i+1}"
        if (set(row[K])^set(other[K]))-{qv}:
            return False,f"other-known:{i+1}"
        if (w in row[WALL])!=(w in other[WALL]):
            return False,f"trigger:{i+1}"
    return True,"covered"

def exposure(x,y,z):
    if x is None or y is None or x!=y:
        return False
    return z is None or z>x

def eval_one(g,rows,plan_meta,flat):
    v,vc,q,qc=plan_meta
    w=g.id(g.g.w_seen)
    a,c,d=[rows[k] for k in ("A","C","D")]
    assert rows["S"]==a
    assert a[0]==c[0]==d[0]
    th,why,crit=ref_h(g,a,w)
    w_seen,release=crit
    done={"fixture":g.g.name,"T_A":len(a),"T_S":len(a),"T_C":len(c),"T_D":len(d),
          "r_A":sum(orig_reverse(g,x) for x in a),
          "r_C":sum(orig_reverse(g,x) for x in c),
          "r_D":sum(orig_reverse(g,x) for x in d),
          "w":w,"q":q,"q_seen_A_CD":[obs_turn(x,q) for x in (a,c,d)],
          "w_seen_A_CD":[obs_turn(x,w) for x in (a,c,d)],
          "H_reason":why,"H":th,"w_or_release":crit,
          "paired_prefix":first_public_diff(a,d)}
    tos=[done["q_seen_A_CD"][i] for i in range(3)]
    delay=exposure(*tos)
    done["Q"]=delay
    # Causal diagnostic only: undo just this one disclosed wall, not all the
    # turn's changes; the counterfactual next move may be physically blocked.
    done["w_alone_changes_first"]=None
    if w_seen is not None and a[w_seen][WHY]=="keep":
        x=a[w_seen]
        blocked=set(x[K])-g.old-{w}
        dv,_=g.distance([i not in blocked for i in range(g.n)],x[NEW])
        candidate=next(y for y in g.adj[x[P]] if y>=0 and dv[y]==dv[x[P]]-1)
        done["w_alone_changes_first"]=candidate!=x[NEXT]
    done["rank_gate"]="not_R"
    if th:
        okc,cwhy=cover(g,a,c,th[1],w,qc,vc)
        okd,dwhy=cover(g,a,d,th[1],w,q,v)
    else:
        okc=okd=False
        cwhy=dwhy=None
    okay=okc and okd
    done["R"]=okay
    done["cover_why"]=[cwhy,dwhy]
    done["L"]=False
    if okay:
        assert all(orig_reverse(g,x) for seq in (a,c,d) for x in seq[th[0]:th[1]])
        if not delay:
            done["rank_gate"]="Q_missing"
        elif release is None or any(len(x)<=release for x in (a,c,d)) or a[release][WHY]=="flower-visible":
            done["rank_gate"]="no_ordinary_redraw"
        else:
            samec,cwhy=cover(g,a,c,release,w,qc,vc)
            samed,dwhy=cover(g,a,d,release,w,q,v)
            aa,cc,dd=(x[release] for x in (a,c,d))
            rank=flat.index(q)
            done["release"]={"turn":release,"position":[aa[P],cc[P],dd[P]],
                             "active_before":[aa[OLD],cc[OLD],dd[OLD]],
                             "new_targets":[aa[NEW],cc[NEW],dd[NEW]],
                             "cursor_before":[aa[B],cc[B],dd[B]],
                             "cursor_after":[aa[AFTER],cc[AFTER],dd[AFTER]],
                             "q_rank":rank,"q_eligible":q in dd[E]}
            if not (samec and samed and aa[P]==dd[P]==cc[P] and aa[OLD]==dd[OLD]==cc[OLD]
                    and aa[B]==cc[B]==dd[B] and aa[WHY]==cc[WHY]==dd[WHY] in ("known","unreachable")):
                done["rank_gate"]="prefix_or_draw_mismatch"
            elif q not in aa[K] or q not in cc[K]:
                done["rank_gate"]="q_not_old_and_safe_seen_by_release"
            elif not (q in aa[K] and q in cc[K] and q not in dd[K] and q in dd[E]
                      and rank>=dd[B]):
                done["rank_gate"]="q_not_new_unseen_and_reachable"
            elif dd[NEW]!=q:
                done["rank_gate"]="q_rank_not_first"
            else:
                elig=set(dd[E])-{q}
                trg=next((v for v in flat[dd[B]:] if v in elig),None)
                done["release"]["D_without_q"]=trg
                done["rank_gate"]="match" if trg==aa[NEW]==cc[NEW] else "not_single_q"
                done["L"]=done["rank_gate"]=="match"
    overall=done["T_D"]>max(done["T_A"],done["T_C"])
    done["T_wins_both"]=overall
    done["positive"]=okay and delay and done["L"] and overall
    return done

def compare_cases(cases,k):
    d=[x["T_D"]-x[k] for x in cases]
    return {"base":sum(x[k] for x in cases),"D":sum(x["T_D"] for x in cases),
            "wins":sum(i>0 for i in d),"ties":sum(i==0 for i in d),"losses":sum(i<0 for i in d),
            "delta":sum(d),"worst":min(d),"best":max(d),
            "max_gain_excluded":sum(d)-max(0,max(d))}

def count(cases):
    return {"n":len(cases),"H":sum(x["H"] is not None for x in cases),
            "R":sum(x["R"] for x in cases),"Q":sum(x["Q"] for x in cases),
            "L":sum(x["L"] for x in cases),"T_both":sum(x["T_wins_both"] for x in cases),
            "positives":sum(x["positive"] for x in cases),
            "w_alone_changes_first":sum(x["w_alone_changes_first"] is True for x in cases),
            "positive_full_class":sum(x["positive"] and x["class_R_lost"]==0 for x in cases),
            "known_cause":dict(Counter(x["H_reason"] for x in cases)),
            "draw_cause":dict(Counter(x["rank_gate"] for x in cases)),
            "vs_A":compare_cases(cases,"T_A"),"vs_C":compare_cases(cases,"T_C")}

def main(path):
    folder=Path(path)
    assert folder.is_dir() and not (folder/"results.json").exists()
    guard=guard_local()
    initial={}
    summary=[]
    trace={}
    hands=0
    replay_count=0
    geom={}
    with (folder/"traces.jsonl.gz").open("wb") as f:
        with gzip.GzipFile(filename="",fileobj=f,mode="wb",mtime=0,compresslevel=6) as ff:
            for shape in shapes():
                g=Grid(shape)
                plans,info,pm=make_plans(g)
                tapes=tuple(orders(shape.cells))
                assert len(tapes)==48 and len(set(p for _,p in tapes))==48
                geo={"H":shape.h,"W":shape.w,"trunk":g.b,"w":g.id(shape.w_seen),
                     "cap_capprime_q_qprime":pm,
                     "open":{k:sorted(v) for k,v in plans.items()},"proof":info}
                geom[shape.name]=geo
                small=[]
                for name,tape in tapes:
                    flat=tuple(map(g.id,tape))
                    known={}
                    rows={}
                    work={}
                    for arm,plan in plans.items():
                        if plan not in known:
                            x,gwork=g.onewalk(plan,flat)
                            r0=frozenset(g.point(v) for v in plan)
                            y=literal(shape,r0,tape)
                            assert x==y,(shape.name,name,arm)
                            assert y and y[0][P]==g.s and y[-1][NEXT]==g.f
                            hands+=len(y)
                            replay_count+=1
                            known[plan]=(x,gwork)
                        rows[arm],work[arm]=known[plan]
                        if name in initial:
                            assert initial[name]==rows[arm][0], ("initial-mismatch",shape.name,name,arm)
                        else:
                            initial[name]=rows[arm][0]
                    s=eval_one(g,rows,pm,flat)
                    s["tape"]=name
                    tr={"data":s,"priority":flat,"rows":rows,"work":work}
                    small.append(tr)
                # The observation class is derived from old public prefix alone. This
                # contains no hidden cursor, target or rank. No reruns are performed.
                public=[[public_only(z) for z in x["rows"]["A"]] for x in small]
                for i,v in enumerate(small):
                    s=v["data"]
                    k=s["paired_prefix"]
                    ja=[j for j,p in enumerate(public) if p[:k]==public[i][:k] and len(p)>=k]
                    assert i in ja and all(small[j]["data"]["paired_prefix"]>=k for j in ja)
                    active=[small[j]["data"] for j in ja if small[j]["data"]["H"] is not None]
                    s["class_n"]=len(ja)
                    s["class_H"]=len(active)
                    s["class_R_lost"]=sum(not o["R"] for o in active)
                    s["class_T_lost_vs_safe"]=sum(o["T_D"]<o["T_C"] for o in active)
                    s["class_names"]=[small[j]["data"]["tape"] for j in ja]
                    summary.append(s)
                    if s["positive"] or s["L"]:
                        trace[f"{shape.name}/{s['tape']}"]={**s,"witness_moves":{
                            k:[x[P] for x in l]+[l[-1][NEXT]] for k,l in v["rows"].items()}}
                    ff.write((json.dumps(v,sort_keys=True,separators=(",",":"))+"\n").encode())
    assert len(summary)==144 and len(initial)==48 and replay_count==432
    counts={"all":count(summary),"by_shape":{name:count([x for x in summary if x["fixture"]==name])
                                              for name in geom}}
    keep=[name for name,x in counts["by_shape"].items() if x["positive_full_class"]]
    audit={"unique_replays":replay_count,"turn_matches":hands,
           "per_paired_prior":len(initial),"shape_n":len(geom),"full_arm_count":4*len(summary),
           "illegal_or_shortest_failure_zero":True,"local_3_by_5":guard,
           "counts":counts,"has_2_nonmirror_full_class_witnesses":len(keep)>=2,
           "full_class_shapes":keep}
    jdump(folder/"cases.json",summary)
    jdump(folder/"fixtures.json",geom)
    jdump(folder/"results.json",audit)
    jdump(folder/"rank-witnesses.json",trace)
    print(json.dumps(audit,sort_keys=True,ensure_ascii=False))

if __name__=="__main__":
    assert len(sys.argv)==2
    main(sys.argv[1])
