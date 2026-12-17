"""Execute only the frozen, self-contained artificial work."""
import gzip
import json
import sys
from collections import Counter
from hashlib import sha256
from pathlib import Path
from geom import fixtures,tapes,rejected_geometry
from independent import literal,reachable,literal_edge_totals
from kernel import Grid

def write_json(path,content):
    path.write_text(json.dumps(content,ensure_ascii=False,sort_keys=True,indent=2)+"\n")

def id_coords(z,g):
    return set(g.point(u) for u in z)

def enc(shapes,g):
    return {key:sorted(r) for key,r in shapes.items()}

def ascii(g,r):
    gg=g.g
    return ["".join("S" if g.id((i,j))==g.s else "F" if g.id((i,j))==g.f
                    else "o" if g.id((i,j)) in r else "x" if g.id((i,j)) in g.initial
                    else "#" for j in range(gg.w)) for i in range(gg.h)]

def report_pair(a,b,g):
    fields=("position","rays","fresh","known","component","eligible","ray_walls","old_target",
            "target","reason","cursor_before","cursor_after","skips","next")
    k=0
    for x,y in zip(a,b):
        k+=1
        if x!=y:
            return {"step":k,"col":g.g.w,"same_until":k-1,
                    "deltas":{f:[u,v] for f,u,v in zip(fields,x,y) if u!=v}}
    assert len(a)==len(b)
    return None

def initial_check(g,base,r,x):
    coords=id_coords(r,g)
    assert coords<=g.g.initial and g.g.b[0] in coords and g.g.b[-1] in coords
    assert ({g.g.b[0]}&(g.g.initial-coords))==set()
    assert g.g.b[-1] in reachable(g.g.h,g.g.w,coords,g.g.b[0])
    d0=reachable(g.g.h,g.g.w,coords,g.g.b[0])[g.g.b[-1]][0]
    assert d0==x["d"] and len(coords)==x["size"]
    assert (base-r)==set() # applies to plans with old physical open protection

def compile_shapes(g,gate):
    gg=g.g
    L=len(g.b)-1
    base=g.inspect(g.old)
    assert base["edges"]==base["size"]-1 and base["d"]==L
    assert g.inspect(g.initial)["size"]==len(g.initial)
    c,leaf=map(g.id,(gg.c,gg.leaf))
    assert g.contacts(leaf)==[gate["u"]]
    slots=tuple(map(g.id,gg.slots))
    assert len(slots)==len(set(slots))==9 and set(slots)==g.initial-g.old
    d_plan,l_plan=g.old|{c},g.old|{leaf}
    plans={"D":d_plan,"C1":l_plan,"C0":g.old,"S":g.old}
    compare=[]
    # All three loop/old/leaf calculations iterate the SAME slots. The no-op S
    # shares D's calculation, so only the resulting real plan changes.
    for i,x in enumerate(slots):
        real=g.old|{x}
        gi,status=g.admissible(x)
        degree=len(g.contacts(x))
        assert degree in {1,2}
        wd=real
        if degree==2:
            assert x==c and gi==gate and status=="pass"
            doomed=[(abs(2*k-g.i-g.j),k,v) for k,v in enumerate(g.b)
                    if g.i<k<g.j and len(g.contacts(v))==2]
            assert doomed
            wd=real-{min(doomed)[2]}
        ld=real if degree==1 else g.old
        xinfo={"D":g.inspect(real),"W":g.inspect(wd),"C1":g.inspect(ld)}
        assert xinfo["W"]["edges"]==xinfo["W"]["size"]-1
        assert xinfo["W"]["d"]>=L
        assert xinfo["D"]["d"]==L and xinfo["C1"]["d"]==L
        assert xinfo["D"]["edges"]==xinfo["D"]["size"]-1+(x==c)
        plans[f"W{i}"]=wd
        compare.append({"slot":x,"D_accept":x==c,"C1_accept":x==leaf,
                        "W_tree_cut":sorted(g.old-wd),"work":xinfo})
    for name in ("C0","D","C1","S"):
        initial_check(g,g.old,plans[name],g.inspect(plans[name]))
    assert plans["D"]-g.old=={c}
    assert plans["C1"]-g.old=={leaf}
    assert plans["C0"]==plans["S"]
    return plans, compare

def tally(meta,key,other):
    def one(seq):
        d=[x[key]-x[other] for x in seq]
        return {"n":len(d),"T_arm":sum(x[key] for x in seq),
                "T_control":sum(x[other] for x in seq),"delta":sum(d),
                "W":sum(x>0 for x in d),"T":sum(x==0 for x in d),
                "L":sum(x<0 for x in d),"worst":min(d),"best":max(d),
                "minus_one_max_gain":sum(d)-max(0,max(d))}
    out={"all":one(meta)}
    for label in ("strict","equal"):
        out[label]=one([x for x in meta if x["stratum"]==label])
    return out

def main(directory):
    destination=Path(directory)
    assert destination.is_dir()
    assert not (destination/"traces.jsonl.gz").exists()
    tests=[]
    for guard,x,expected in rejected_geometry():
        m=Grid(guard)
        assert m.inspect(m.old)["edges"]==len(m.old)-1
        value,why=m.admissible(m.id(x))
        assert why==expected and value is None,(guard.name,x,why)
        info=m.inspect(m.old|{m.id(x)})
        assert info["edges"]>=info["size"] # connected, introduces cycle(s)
        if expected=="shorter":
            assert info["d"]<m.inspect(m.old)["d"]
        tests.append({"name":guard.name,"reject":why,"old":m.inspect(m.old),
                      "if_open_illegally_for_this_hypothesis":info})
    meta=[]
    fixture_info=[]
    positive=[]
    negative=[]
    comparison_arms=Counter()
    total_steps=full_traces=0
    with (destination/"traces.jsonl.gz").open("wb") as f, gzip.GzipFile(filename="",fileobj=f,mode="wb",mtime=0,compresslevel=6) as sink:
        for fmt in fixtures():
            g=Grid(fmt)
            gate,why=g.admissible(g.c)
            assert why=="pass" and gate is not None and g.id(fmt.u)==gate["u"] and g.id(fmt.v)==gate["v"]
            assert gate["i"]==g.i and gate["j"]==g.j
            L=len(g.b)-1
            st="strict" if gate["ell"]>gate["span"] else "equal"
            plans,work_gen=compile_shapes(g,gate)
            board={"name":fmt.name,"size":[fmt.h,fmt.w],"tree_trunk":list(g.b),
                    "L":L,"side":gate,"slots":work_gen,
                    "actual_layouts":enc(plans,g),
                    "map":{k:ascii(g,r) for k,r in plans.items() if k in ("C0","C1","D","W0")}}
            fixture_info.append(board)
            tape_set=set()
            for tid,tape in tapes(fmt):
                assert tape not in tape_set
                tape_set.add(tape)
                flat=tuple(map(g.id,tape))
                results={}
                rows={}
                recv={}
                for arm,plan in plans.items():
                    coords=id_coords(plan,g)
                    if plan not in recv:
                        x,work=g.onewalk(plan,flat)
                        y=literal(fmt,coords,tape)
                        assert x==y, (fmt.name,tid,arm,report_pair(x,y,g))
                        full_traces+=1
                        total_steps+=len(x)
                        flow=g.flow(plan,x)
                        bf,br,bs,bp,off,cr=literal_edge_totals(fmt,y)
                        assert (bf,br,bs,bp,off)==(flow["B_front"],flow["B_back"],flow["bridge_sign"],flow["bridge_edges"],flow["off"])
                        assert cr==[(u["begin_step"],u["end_step"],u["from"],u["to"],u["length"]) for u in flow["full_crosses"]]
                        recv[plan]=(x,{"walk":flow,"work":work})
                    x,info=recv[plan]
                    results[arm]=info
                    rows[arm]=x
                    comparison_arms[arm]+=1
                assert rows["C0"]==rows["S"]
                C0=results["C0"]["walk"]
                C1=results["C1"]["walk"]
                D=results["D"]["walk"]
                wm=max((results[k]["walk"]["T"],k) for k in plans if k.startswith("W"))
                wr=wm[1] if wm[0]>=C0["T"] else "C0"
                W=results[wr]["walk"]
                measures={k:v["walk"]["T"] for k,v in results.items()}
                fp=report_pair(rows["C0"],rows["D"],g)
                is_pos=D["T"]>max(C0["T"],C1["T"],W["T"]) and bool(D["full_crosses"])
                is_neg=D["T"]<C0["T"] and D["R"]<C0["R"]
                if is_pos or is_neg:
                    w={"fixture":fmt.name,"tape":tid,"stratum":st,"L":L,
                       "old_envelope_arm":wr,"first_diff_old_D":fp,
                       "trace_move_ids":{k:[v[0] for v in rows[k]]+[g.f] for k in ("C0","C1","D",wr)},
                       "controls":{k:v["walk"] for k,v in results.items()}}
                    if is_pos: positive.append(w)
                    if is_neg: negative.append(w)
                m={"fixture":fmt.name,"tape":tid,"stratum":st,"L":L,"side_ell":gate["ell"],
                   "C0":C0["T"],"C1":C1["T"],"S":results["S"]["walk"]["T"],"D":D["T"],
                   "W":W["T"],"W_arm":wr,"R_old":C0["R"],"R_D":D["R"],
                   "out_old":C0["off"],"out_D":D["off"],"bridge_sign_D":D["bridge_sign"],
                   "full_crosses_D":len(D["full_crosses"]),"pos":is_pos,"neg":is_neg}
                meta.append(m)
                trace={"meta":m,"priority":list(flat),"priority_sha256":sha256(bytes(repr(flat),"utf-8")).hexdigest(),
                       "results":results,"rows":rows,'first_diff_C0_D':fp}
                sink.write((json.dumps(trace,sort_keys=True,separators=(",",":"))+"\n").encode())
            assert len(tape_set)==32
    assert len(fixture_info)==6 and len(meta)==192
    assert Counter(k["stratum"] for k in meta)=={"strict":128,"equal":64}
    verify={"per_arm":dict(comparison_arms),"unique_plan_tape_replays":full_traces,
            "unique_plan_turns":total_steps,"zero_IL_or_unfinished":True,
            "structural_rejections":tests,"n":len(meta)}
    outcome={"summary":verify,"comparisons":{k:tally(meta,"D",k) for k in ("C0","C1","S","W")},
             "full_cross_worlds":sum(x["full_crosses_D"]>0 for x in meta),
             "positives":len(positive),"negatives":len(negative),
             "positive_tape_groups":sorted({(x["fixture"].removesuffix("-mirror"),x["tape"]) for x in positive}),
             "negative_tape_groups":sorted({(x["fixture"].removesuffix("-mirror"),x["tape"]) for x in negative})}
    write_json(destination/"results.json",outcome)
    write_json(destination/"fixtures.json",fixture_info)
    write_json(destination/"cases.json",meta)
    write_json(destination/"witnesses.json",{"positive":positive,"negative":negative})
    print(json.dumps(outcome,sort_keys=True,ensure_ascii=False))

if __name__=="__main__":
    assert len(sys.argv)==2,"output folder only; no reader for contest or other inputs"
    main(sys.argv[1])
