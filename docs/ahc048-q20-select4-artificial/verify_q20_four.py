#!/usr/bin/env python3
"""Synthetic-only Q20 fourth support: independent finite grid, lot census and full-cell replay."""
from argparse import ArgumentParser
from collections import Counter
from functools import lru_cache
from itertools import combinations
from math import isqrt
from pathlib import Path
from types import ModuleType
import hashlib
import importlib.util
import json
import random
import subprocess
import sys

Q = 20


def req(v, *why):
    if not v:
        raise AssertionError(why)


def sha(b):
    return hashlib.sha256(b).hexdigest()


def install(name, content):
    module = ModuleType(name)
    module.__file__ = name + ".py"
    sys.modules[name] = module
    exec(compile(content,module.__file__,"exec"),module.__dict__)
    return module


def load(art,fragment,assembly=None):
    if assembly is None:
        spec=importlib.util.spec_from_file_location("assemble4",Path(__file__).with_name("assemble_q20_four.py"))
        assembly=importlib.util.module_from_spec(spec)
        spec.loader.exec_module(assembly)
    old=install("q20_u_wrap_old",assembly.pin(art,"q20_u_wrap.py"))
    ref=install("q20_u_wrap4_ref",assembly.python_source(art))
    # The unchanged helper import supports legacy test methods in the parser.
    sys.path.insert(0,str(art))
    io=install("verify_q20_u_wrap4_io",assembly.io_source(art))
    return assembly,old,ref,io,assembly.native_source(art,fragment)


def dist(c,t,ids,w):
    return sum((sum(c[i][k]*z for i,z in zip(ids,w))-Q*t[k])**2 for k in range(3))


@lru_cache(None)
def weights(n,q):
    if n==1:
        return ((q,),)
    return tuple((i,*r) for i in range(1,q-n+2) for r in weights(n-1,q-i))


def brute(c,t,sizes,catalogue=None):
    best=None
    attempts=0
    for n in sizes:
        ids=combinations(range(len(c)),n) if catalogue is None else catalogue
        for k in ids:
            req(len(k)==n,"bad test catalogue")
            for w in weights(n,Q):
                key=(dist(c,t,k,w),k,w)
                attempts+=1
                if best is None or key<best:
                    best=key
    return best,attempts


def local_catalogue(c,t,base,anchor_only=False):
    close=sorted(range(len(c)),key=lambda k:(sum((a-b)**2 for a,b in zip(c[k],t)),k))
    fixed=list(base[1])
    for i in close:
        if len(fixed)==3:
            break
        if i not in fixed:
            fixed.append(i)
    ans={tuple(sorted((*fixed,i))) for i in close if i not in fixed}
    if not anchor_only:
        ans.update(tuple(sorted(k)) for k in combinations(close[:6],4))
    req(len(ans)<=32,"bounded catalogue")
    return sorted(ans)


def exact_lines(c,t,catalogue):
    # No continuous pruning. Cross-check the fixed-two exact line minimizer.
    best=None
    lines=0
    for i,j,k,l in catalogue:
        step=tuple(c[k][h]-c[l][h] for h in range(3))
        den=sum(x*x for x in step)
        for a in range(1,Q-2):
            for b in range(1,Q-a-1):
                top=Q-a-b-1
                z=[(c[l][h]-t[h])*Q+a*(c[i][h]-c[l][h])+b*(c[j][h]-c[l][h]) for h in range(3)]
                f=(-sum(x*y for x,y in zip(step,z)))//den if den else 1
                for u in {max(1,min(x,top)) for x in (f,f+1)}:
                    delta=sum((x+u*v)**2 for x,v in zip(z,step))
                    key=(delta,(i,j,k,l),(a,b,u,Q-a-b-u))
                    if best is None or key<best:
                        best=key
                lines+=1
    return best,lines


def pace(tape,K,S):
    # No graphs. Per-pure-lot integer capacity and each primitive wall charge.
    stocks=[0]*S
    live={};used=set();paint=Counter();pours=Counter();cnt=Counter();trace=[]
    for rec in tape:
        paint.update(rec)
        cnt["H"]+=1
        if len(rec)==1:
            pours[next(iter(rec))]+=1
            cnt["direct"]+=1
            trace.append({"slots":len(live),"draws":[],"pending":0,"wraps":0})
            continue
        cnt["M"]+=1
        cnt["F"]+=int(len(rec)==4)
        cnt["support"]+=len(rec)
        draws=[];wraps=0
        for c,d in sorted(rec.items()):
            prior=live.get(c)
            if prior is not None:
                if stocks[prior]>=d:
                    draws.append((c,prior,d));continue
                req(stocks[prior]>0,"active empty lot")
                draws.append((c,prior,stocks[prior]))
                d-=stocks[prior];wraps+=1
            slot=next((i for i,x in enumerate(stocks) if x==0),None)
            req(slot is not None,"too few slots")
            cnt["reload"]+=int(slot in used)
            used.add(slot);pours[c]+=1
            stocks[slot]=Q;live[c]=slot
            draws.append((c,slot,d))
        peak=sum(v>0 for v in stocks)
        req(peak<=K+len(rec) and len(draws)==len(rec)+wraps,"capacity/concurrency")
        cnt["peak"]=max(cnt["peak"],peak)
        cnt["B"]+=wraps;pending=0
        for c,slot,amt in draws:
            r=stocks[slot];coarse=r//2;n=amt//2
            req(0<amt<=r,"draw amount")
            if amt%2:
                pending+=1
                if r%2:
                    cnt["release"]+=1;cnt["use"]+=1
                else:
                    cnt["split"]+=4+int(coarse>1);cnt["make"]+=1;coarse-=1
            req(n<=coarse,"coarse amount")
            if n:
                pending+=1
                cnt["left"]+=1+int(n<coarse)
            stocks[slot]-=amt
            if not stocks[slot]:
                if live[c]==slot:
                    del live[c]
                cnt["E"]+=1
        req(pending<=14 and len(live)==sum(v>0 for v in stocks),"post-serving capacity")
        cnt["pending"]=max(cnt["pending"],pending)
        trace.append({"slots":peak,"draws":draws,"pending":pending,"wraps":wraps})
    for c in range(K):
        r=stocks[live[c]] if c in live else 0
        req(pours[c]==(paint[c]+Q-1)//Q and pours[c]*Q==paint[c]+r,"per tube exact mass")
    cnt["V"]=sum(pours.values())
    cnt["bits"]=sum(v%2 for v in stocks)
    cnt["safe_O"]=cnt["H"]+cnt["V"]+cnt["left"]+cnt["split"]+cnt["release"]+3*cnt["reload"]
    cnt["coarse_bound"]=2*cnt["H"]+15*cnt["M"]+8*cnt["F"]+3*K+7*cnt["B"]
    req(cnt["B"]<=cnt["E"]<=cnt["M"] and cnt["reload"]<=cnt["E"] and 0<=cnt["V"]-cnt["H"]<K,
        "whole-tape inequalities")
    req(cnt["make"]-cnt["use"]==cnt["bits"] and
        cnt["make"]+cnt["use"]<=2*cnt["M"]+2*cnt["F"]+2*cnt["B"],"parity bound")
    return dict(cnt),trace


def physical(ref,K,t,S=27,T=24000,pad=0):
    p=ref.Plan(K,T,S,pad)
    for r in t:
        p.one(r)
    return p


def evidence(ref,p,K,source,pad=0,io=None,native=None):
    a=p.evidence()
    st,tr=pace(source,K,len(p.lanes))
    data=a["details"]
    for actual,pred in (("release","release"),("split","split"),("left","left"),
                        ("half_made","make"),("halves_used","use"),("reloaded_slots","reload"),
                        ("max_pure_lot_peak_before_serve","peak")):
        req(data.get(actual,0)==st.get(pred,0),"physical operation count",actual)
    req(a["O"]-pad==st["H"]+st["V"]+st.get("left",0)+st.get("split",0)+st.get("release",0)+data.get("reset",0)
        <=st["safe_O"] and a["O"]-pad<=st["coarse_bound"]==a["no_padding_bound"],"physical safety bound")
    req(a["V"]==st["V"] and a["wrapped_lots"]==st.get("B",0) and a["old_lots_exhausted"]==st.get("E",0),
        "independent operation census")
    for x,y,want in zip(p.log,tr,source,strict=True):
        req(x["recipe"]==want,"trace differs from programmed recipe")
        req(x["deliver"]-x["attach"]==y["pending"] if x["attach"] is not None else y["pending"]==0,
            "independent joint-opening count")
        req([(c,s,d) for _,c,s,d in x["draws"]]==y["draws"],"abstract logistics vs symbolic renderer")
    if native is not None:
        ex=io.oracle_compare(native,p,K,pad)
    elif pad:
        raw=p.raw().splitlines(keepends=True)
        req(all(x==b"4 19 0 19 1\n" for x in raw[39:39+pad]),"padding is not isolated dry edge")
        req(not any(v in e for e in p.shape.initial for v in ref.SPARE),"padding endpoints touch live components")
        blob=b"".join(raw[:39]+raw[39+pad:])
        ls={k-pad:v for k,v in p.loads.items()}
        ts=[{**r,"begin":r["begin"]-pad,"deliver":r["deliver"]-pad,
             "attach":None if r["attach"] is None else r["attach"]-pad} for r in p.log]
        ex=ref.Exact(blob,ts,ls,K).run()
    else:
        ex=ref.Exact(p.raw(),p.log,p.loads,K).run()
    req(ex.pours==st["V"],"full graph replay counts")
    return st,tr,ex


def calc_cost(p,tgt,rs,V,D):
    s=100000000
    lo=hi=0
    for y,r in zip(tgt,rs,strict=True):
        x=dist(p,y,tuple(r),tuple(r.values()))*s*s
        root=isqrt(x);lo+=root;hi+=root+int(x!=root*root)
    den=200*s;material=1+D*(V-len(rs))
    return [material+(lo+den//2)//den,material+(hi+den//2)//den]


def t_input(p,r):
    v=[sum(p[k][d]*w for k,w in r.items()) for d in range(3)]
    req(all(z%Q==0 for z in v),"fixture target must be an exact decimal")
    return tuple(z//Q for z in v)


def synth(old,ref,io,native):
    p4=((0,0,0),(20000,0,0),(0,20000,0),(0,0,20000))
    pat=tuple(list(p4)+[(i*20,(19-i)*20,60) for i in range(4,20)])
    # All 20 indexed tubes have residue 3 immediately before the contested cup.
    t=[{i:17,19:3} for i in range(19)]+[{2:Q},{0:6,1:6,2:4,3:4},{0:17,1:3},{0:1,2:19}]
    alt=[dict(r) for r in t]
    y=[t_input(pat,r) for r in t]
    alt[20]=dict(zip(*brute(pat[:4],y[20],range(1,4))[0][1:]))
    a3=physical(ref,20,alt,T=24000)
    a4=physical(ref,20,t,T=24000)
    # The new TU's three-colour path must keep old bytes and traces.
    archived=physical(old,20,alt,T=24000)
    req(a3.raw()==archived.raw() and a3.log==archived.log,"unchanged three-colour baseline bytes")
    needpad=24000-len(a4.op)
    req(0<needpad and all(len(r)<=3 for r in alt),"bad pressure fixture")

    TAPE=[
        ("pressure27",20,t,24000,27,0,"fixed"),("pressure24",20,t,24000,24,0,"fixed"),
        ("pressure23_reject",20,t,24000,23,0,"insufficient_slots"),
        ("three_route",20,alt,24000,27,0,"fixed"),
    ]
    tac=p4;y0=[(5000,5000,5000)];x3=[{1:6,2:7,3:7}];x4=[{0:5,1:5,2:5,3:5}]
    CHOOSE=[
        ("round_energy_wins",tac,y0,x3,x4,10,0,"strict_four"),
        ("rounded_tie_keeps_old",tac,y0,x3,x4,300,0,"old_non_strict"),
        ("material_loses",tac,y0,x3,x4,500,0,"old_non_strict"),
        ("at_actual_cap",pat,y,alt,t,1,needpad,"strict_four"),
        ("one_over_actual_cap",pat,y,alt,t,1,needpad+1,"old_operation_cap"),
    ]
    tapes,chooses={},{}
    if native:
        def call(k,rows):
            h=subprocess.run([native],input=io.wire(k,rows),capture_output=True,timeout=5,check=True)
            return io.parse(h.stdout)
        tapes=call("Q20_WRAP4_TAPE_V1",[
            ((name,K,len(r),T,S,pad),[io.rec_words(v) for v in r]) for name,K,r,T,S,pad,_ in TAPE
        ])
        chooses=call("Q20_WRAP4_CHOOSE_V1",[
            ((name,len(p),len(y),24000,D,pad),[*p,*y,*[io.rec_words(r) for r in a+b]]) for name,p,y,a,b,D,pad,_ in CHOOSE
        ])
    out={};cap={};canonical={}
    for name,K,r,T,S,pad,want in TAPE:
        g=tapes.get(name)
        try:
            pp=physical(ref,K,r,S,T,pad)
        except ref.Reject as e:
            req(want=="insufficient_slots" and str(e)=="no free U lane before serving" and
                (g is None or g=={"status":want,"raw":None}),"wrong overflow condition",name)
            continue
        req(want=="fixed" and (g is None or g["status"]=="fixed"),"expected full fixed tape",name)
        st,tr,ex=evidence(ref,pp,K,r,io=io,native=g)
        cross=[z for z in ex.cross_record if z[0]==20]
        if name.startswith("pressure"):
            req(tr[20]["slots"]==24 and tr[20]["wraps"]==4 and tr[20]["pending"]==14 and
                len(tr[20]["draws"])==8 and [z[3:5] for z in cross]==[[3,3],[3,3],[3,1],[3,1]],
                "maximum simultaneous case",name)
            req(ex.pure_while_live==1 and ex.end_record[19]==ex.end_record[18] and
                0 in ex.end_record[20] and ex.end_record[20][0][2]==17 and 0 not in ex.end_record[21] and
                0 in ex.end_record[22] and ex.end_record[22][0][2]==19,"retirement and reuse after good cup")
        out[name]={"actual_O":len(pp.op),"raw_SHA256":sha(pp.raw()),"work":st,"cross_at20":cross}
    req(out["pressure24"]==out["pressure27"],"unused slots altered bytes")
    for name,p,tg,a,b,D,pad,want in CHOOSE:
        K=len(p);old_plan=physical(ref,K,a)
        ca=calc_cost(p,tg,a,old_plan.evidence()["V"],D)
        try:
            new_plan=physical(ref,K,b,pad=pad)
        except ref.Cut as e:
            req(str(e)=="operation_cap" and want=="old_operation_cap","expected legal protection")
            chosen=old_plan;which=a;usedpad=0;cb=None;status="old_operation_cap"
        else:
            cb=calc_cost(p,tg,b,new_plan.evidence()["V"],D)
            status="strict_four" if cb[1]<ca[0] else "old_non_strict"
            chosen,which,usedpad=(new_plan,b,pad) if status=="strict_four" else (old_plan,a,0)
        req(status==want,"reference choice/cost",name,ca,cb)
        g=chooses.get(name)
        req(g is None or g["status"]==want,"native choice",name,want,g and g["status"])
        st,_,_=evidence(ref,chosen,K,which,usedpad,io,g)
        if name=="at_actual_cap":
            req(len(chosen.op)==24000,"test does not hit exact actual T")
        if want.startswith("old_"):
            req(chosen.raw()==old_plan.raw() and (g is None or g["raw"]==old_plan.raw()),"changed fallback bytes",name)
        cap[name]={"status":status,"O":len(chosen.op),"V":st["V"],"raw_SHA256":sha(chosen.raw()),
                   "old_metric":ca,"new_metric_candidate":cb}
    canonical.update({"pressure":out,"selection":cap})
    return canonical


def nonlocal_cost(ref):
    # A one-serving support change shifts residues on every later repetition.
    out={}
    for H in (3,9,31,999):
        tails=[{0:10,1:10} for _ in range(H-1)]
        a=[{0:10,1:10}]+tails
        b=[{0:9,1:9,2:1,3:1}]+tails
        p,pa=pace(a,4,27);r,ra=pace(b,4,27)
        req(p.get("B",0)==0 and r["B"]==H-1 and r["V"]==p["V"]+2,
            "operation horizon counterexample",H)
        row={"baseline_B":0,"candidate_B":r["B"],"baseline_safe_O":p["safe_O"],
             "candidate_safe_O":r["safe_O"],"material_extra":r["V"]-p["V"]}
        if H<=9:
            aa,bb=physical(ref,4,a),physical(ref,4,b)
            evidence(ref,aa,4,a);evidence(ref,bb,4,b)
            row["baseline_actual_O"]=len(aa.op)
            row["candidate_actual_O"]=len(bb.op)
            req(row["candidate_actual_O"]>row["baseline_actual_O"]+8,"second-order wall cost should exceed +8")
        out[str(H)]=row
    return out


def probes():
    tetra=((0,0,0),(20,0,0),(0,20,0),(0,0,20))
    line=((0,0,0),(20,0,0),(420,0,0),(8820,0,0))
    mod=tuple(tuple(t*10 for t in v) for v in tetra)
    distracted=mod+((51,49,50),(51,50,49),(51,50,50),(51,51,50))
    cases=[
        ("inside_tetra",tetra,[(5,5,5),(0,5,5)],1),
        ("line_finite",line,[(2315,0,0),(2315,1,0)],1),
        ("anchor_failure",mod+((51,50,50),),[(50,50,50)],1),
        ("local_can_miss",distracted,[(50,50,50)],0),
        ("global_recovers",distracted,[(50,50,50)],1),
        ("tie_old",((11,11,11),)*5,[(10,11,11),(11,11,11)],1),
        ("coplanar_max_int",((0,0,100000),(0,100000,100000),(100000,0,100000),(100000,100000,100000),
            (0,0,100000)),[(100000,100000,0),(32501,65534,99111)],1),
    ]
    rng=random.Random(448204)
    for c in range(22):
        K=(4,5,6)[c%3]
        if c%5==0: # Rank-deficient and often duplicated.
            k=tuple((a,a,a) for a in [rng.randrange(99980)+1 for _ in range(K-1)]+[0])
        else:
            k=tuple(tuple(rng.randrange(100001) for _ in range(3)) for _ in range(K))
        if c%4==0:
            y=[t_input(tuple(tuple(20*(v//20) for v in row) for row in k),{0:3,1:4,2:6,3:7})]
            k=tuple(tuple(20*(v//20) for v in row) for row in k)
        else:
            y=[tuple(rng.randrange(100001) for _ in range(3))]
        cases.append((f"synthetic_{c:02}",k,y,int(c%2==0)))
    return cases


def nearest(io,native):
    cases=probes()
    get={}
    if native:
        raw=io.wire("Q20_WRAP4_NEAREST_V1",[
            ((name,len(p),len(y),24000,full),[*p,*y]) for name,p,y,full in cases
        ])
        run=subprocess.run([native],input=raw,capture_output=True,timeout=8,check=True)
        for row in run.stdout.decode("ascii").splitlines():
            tag,name,i,*z=row.split()
            req(tag=="P4","bad native probe prefix",row)
            v=list(map(int,z))
            cut=2+2*v[1]
            def pick(b):
                u=b[2:2+2*b[1]]
                return (b[0],tuple(u[::2]),tuple(u[1::2]))
            k=(name,int(i))
            req(k not in get,"duplicate native probe")
            get[k]=(pick(v),pick(v[cut:]),v[cut+2+2*v[cut+1]:])
    truth={};ntotal=ltotal=0
    for name,p,y,full in cases:
        for j,t in enumerate(y):
            base,n=brute(p,t,(1,2,3))
            cat=list(combinations(range(len(p)),4)) if full else local_catalogue(p,t,base)
            four,m=brute(p,t,(4,),cat)
            v,l=exact_lines(p,t,cat)
            req(v==four,"complete enumeration vs line projection",name,j)
            ntotal+=n+m;ltotal+=l
            keep=four if four[0]<base[0] else base
            if native:
                a,b,co=get[name,j];size,searched,lineA,nLines,ne=co
                req(a==base and b==keep and size==len(cat) and searched==(0 if base[0]==0 else size) and
                    0<=lineA<=17*searched and 0<=nLines<=153*searched and 0<=ne<=2*nLines,
                    "native exact projection/branch work disagreement",name,j,a,b,co)
            truth[f"{name}.{j}"]={"base":base,"grid_four":four,"selected":keep,"catalogue":len(cat)}
            if name=="anchor_failure":
                anchor,_=brute(p,t,(4,),local_catalogue(p,t,base,True))
                req(four[0]==0 and anchor[0]>0 and 4 in base[1],"anchor-only witness")
                truth[f"{name}.{j}"]["anchor_only_grid_four"]=anchor
            if name=="inside_tetra" and j==0:
                req(base[0]==3600 and four[0]==0,"tetrahedron witness")
            if name=="line_finite":
                req(four[0]==(0 if j==0 else 400)<base[0],"non-convex integer stencil witness")
            if name=="local_can_miss":
                req(four[0]>0,"local catalogue should be incomplete")
            if name=="global_recovers":
                req(four[0]==0,"full catalogue recovers exact mixed color")
    req(not native or len(get)==len(truth),"native probe arity mismatch")
    return {"queries":len(truth),"enumerated_grid_candidates":ntotal,"unpruned_integer_lines":ltotal,"rows":truth}


def run_all(art,fragment,assembly=None,native=None):
    ass,old,ref,io,tu=load(art,fragment,assembly)
    ans={"TU_SHA256":sha(tu.encode()),"native_checked":bool(native)}
    ans.update(synth(old,ref,io,native))
    ans["nearest"]=nearest(io,native)
    ans["same_suffix_one_change"]=nonlocal_cost(ref)
    return ans


def main():
    ap=ArgumentParser()
    ap.add_argument("--art",type=Path,required=True)
    ap.add_argument("--fragment",type=Path,required=True)
    ap.add_argument("--native",type=Path)
    a=ap.parse_args()
    print(json.dumps(run_all(a.art,a.fragment.read_text(encoding="utf-8"),native=a.native and a.native.resolve(strict=True)),
                     sort_keys=True,separators=(",",":")))


if __name__=="__main__":
    main()
