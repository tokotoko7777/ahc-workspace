#!/usr/bin/env python3
"""Artificial Q20 C++ vs old exact graph tape, logical lot trace and direct oracle."""
import argparse
from fractions import Fraction
import hashlib
import json
import subprocess

from q20_u_wrap4_ref import Q, Shape, SPARE, Exact, candidate, edge, pressure
from q32_u_nearest import exhaustive


MOTION_NAMES=("mixed","direct","w","retired","first","reload","peak","max_wrap","left",
              "split","release","reset","visits","mixed_pours","half_made","half_used")


def req(x,*args):
    if not x:raise AssertionError(args)


def sha(b): return hashlib.sha256(b).hexdigest()


def rec_words(d):
    return (len(d),*(a for k,v in sorted(d.items()) for a in (k,v)))


def wire(op,rows):
    out=[f"{op} {len(rows)}"]
    for head,part in rows:
        out.append(" ".join(map(str,head)))
        out.extend(" ".join(map(str,v)) for v in part)
    return ("\n".join(out)+"\n").encode("ascii")


def parse(raw):
    lines=raw.splitlines(keepends=True)
    at=0;cases={}
    while at<len(lines):
        base=lines[at].decode("ascii").split();at+=1
        req(len(base)>=3,"short native row",base)
        kind,name,status,*tail=base
        req(name not in cases,"duplicate native ID",name)
        if kind=="REJECT":
            req(not tail,"unexpected reject fields",base)
            cases[name]={"status":status,"raw":None}
            continue
        req(kind=="BEGIN" and len(tail)==9,"incorrect body header",base)
        H,V,O,nrows,nloads,ncups,ending,opbound,pad=map(int,tail)
        req(1<=H<=1000 and ncups==H and H+V<=O and nrows==O+39,"body integer fields",name)
        data=b"".join(lines[at:at+nrows]);at+=nrows
        req(lines[at]==f"END {name}\n".encode(),"native body end",name)
        at+=1
        loads={}
        for _ in range(nloads):
            tag,who,idx,lot,k,slot=lines[at].decode("ascii").split();at+=1
            req(tag=="LOAD" and who==name and int(idx) not in loads,"load record",name)
            loads[int(idx)]=(int(lot),int(k),int(slot))
        cups=[]
        for i in range(ncups):
            h=lines[at].decode("ascii").split();at+=1
            req(h[:3]==["CUP",name,str(i)],"cup identity",name,h[:3])
            begin,attach,serve,n,d,e,f,*nums=map(int,h[3:])
            req(1<=n<=4 and 0<=d<=8 and 0<=e<=8 and 0<=f<=20 and
                len(nums)==2*n+4*d+e+4*f,"cup record length",name,i)
            j=0
            recipe={}
            for _ in range(n):
                a,b=nums[j:j+2];j+=2
                req(a not in recipe and b>0,"cup recipe domain",name,i)
                recipe[a]=b
            draws=[]
            for _ in range(d):
                draws.append(tuple(nums[j:j+4]));j+=4
            gone=nums[j:j+e];j+=e
            rem={}
            for _ in range(f):
                c,lot,slot,u=nums[j:j+4];j+=4
                req(c not in rem and u>0,"cup remaining",name,i)
                rem[c]=(lot,slot,u)
            req(sum(recipe.values())==Q,"non-unit cup",name,i)
            cups.append({"begin":begin,"attach":None if attach<0 else attach,"deliver":serve,
                         "recipe":recipe,"draws":draws,"retired":gone,"remaining":rem})
        tag,who,*numbers=lines[at].decode("ascii").split();at+=1
        req(tag=="MOTION" and who==name and len(numbers)==len(MOTION_NAMES),"motion counts",name)
        m=dict(zip(MOTION_NAMES,map(int,numbers),strict=True))
        cases[name]={"status":status,"raw":data,"H":H,"V":V,"O":O,"ending":ending,
                     "opbound":opbound,"pad":pad,"loads":loads,"trace":cups,"motion":m}
    return cases


def parse_diag(raw):
    out={}
    for row in raw.decode("ascii").splitlines():
        tag,name,*r=row.split()
        req(tag=="Q20_U" and name not in out,"native counters prefix",row)
        info={}
        for field in r:
            k,v=field.split("=",1)
            req(k not in info,"duplicate native counter",name,k)
            info[k]=v if k=="status" else int(v)
        out[name]=info
    return out


def native(binary,data):
    p=subprocess.run([binary],input=data,capture_output=True,timeout=18)
    req(p.returncode==0,"unusable native result",p.returncode,p.stderr)
    return parse(p.stdout),parse_diag(p.stderr),sha(p.stdout),sha(p.stderr)


def oracle_compare(raw,pl,K,pad=0):
    req(raw["raw"]==pl.raw() and raw["loads"]==pl.loads and raw["trace"]==pl.log,
        "C++ output or logical lot IDs differ from Python")
    a=pl.evidence()
    req([raw[k] for k in ("H","V","O","ending","opbound","pad")]==
        [a["H"],a["V"],a["O"],a["terminated_stock_units"],a["no_padding_bound"],pad],
        "native totals differ from Python")
    t=a["details"]
    m={
       "mixed":a["M"],"direct":t.get("direct",0),"w":a["wrapped_lots"],
       "retired":a["old_lots_exhausted"],"first":len(pl.reassign),"reload":t.get("reloaded_slots",0),
       "peak":t.get("max_pure_lot_peak_before_serve",0),"max_wrap":t.get("max_wrap_in_one_cup",0),
       "left":t.get("left",0),"split":t.get("split",0),"release":t.get("release",0),"reset":t.get("reset",0),
       "visits":a["mixed_visit_lots"],"mixed_pours":t.get("mixed_pours",0),
       "half_made":t.get("half_made",0),"half_used":t.get("halves_used",0),
    }
    req(raw["motion"]==m,"native motion totals",raw["motion"],m)
    if pad:
        # The extra edges are only the isolated end-cells used in neutral
        # T-limit tests; this avoids re-running 24k BFS for a dry no-op prefix.
        req(not any(v in e for e in pl.shape.initial for v in SPARE),"padding cells not isolated")
        rows=raw["raw"].splitlines(keepends=True)
        s=f"4 19 0 19 1\n".encode()
        req(all(x==s for x in rows[39:39+pad]),"non-neutral padding")
        blob=b"".join(rows[:39]+rows[39+pad:])
        loads={k-pad:v for k,v in raw["loads"].items()}
        cups=[{**r,"begin":r["begin"]-pad,"deliver":r["deliver"]-pad,
                 "attach":None if r["attach"] is None else r["attach"]-pad} for r in raw["trace"]]
    else:
        blob=raw["raw"];loads=raw["loads"];cups=raw["trace"]
    x=Exact(blob,cups,loads,K).run()
    req(x.pours==raw["V"],"independent counts")
    return x


def fixed_probes():
    t=pressure()
    normal=[{0:7,1:13},{0:13,1:7},{1:20},{0:11,2:9},{0:9,2:11}]
    return (("triple27",20,t,24000,27),("triple23",20,t,24000,23),
            ("triple22_reject",20,t,24000,22),("no_wrap_control",3,normal,24000,27))


def fixed_wire(cases):
    return wire("Q20_WRAP_TAPE_V1",[
        ((name,K,len(t),T,S,0),[rec_words(r) for r in t]) for name,K,t,T,S in cases
    ])


def closest(p,y,g):
    # Unconstrained color at each cup. Lot capacity proof made wrapping a
    # renderer property. The full integer stencil is independently enumerated.
    out=[]
    npoints=0
    ns=Q//g
    for z in y:
        best,total=exhaustive(p,z,(g,)*len(p),g)
        d,ids,weight=best
        out.append(dict(zip(ids,(u*ns for u in weight))))
        npoints+=total
    return out,npoints


def old_pure(p,y):
    def d2(a,b):return sum((a[i]-b[i])**2 for i in range(3))
    return [{min(range(len(p)),key=lambda i:(d2(p[i],z),i)):Q} for z in y]


def studies():
    p=((20000,0,0),(0,0,0))
    y=((7000,0,0),(13000,0,0))
    yold=({0:10,1:10},{0:10,1:10})
    p3=((20000,0,0),(0,20000,0),(0,0,20000))
    y3=((1000,1000,18000),(3000,3000,14000),(10000,7000,3000))
    regular=candidate(2,closest(p,y,20)[0],24000).evidence()["O"]
    return (
        ("small_Q10",p,y,10,24000,0,None,"complete"),
        ("small_Q20",p,y,20,24000,0,None,"complete"),
        ("generated_wrap_Q20",p3,y3,20,24000,0,None,"complete"),
        ("generated_wrap_Q10",p3,y3,10,24000,0,None,"complete"),
        ("actual_O_equal_T24000",p,y,20,24000,24000-regular,yold,"complete"),
        ("actual_O_plus_one",p,y,20,24000,24001-regular,yold,"operation_cap"),
        ("pure_old_case",p,y,20,4,0,None,"operation_cap"),
    )


def study_wire(cases):
    return wire("Q20_WRAP_STUDY_V1",[
        ((name,len(pal),len(y),T,g,pad,int(old is not None)),
         [*pal,*y,*[rec_words(x) for x in old or ()]])
        for name,pal,y,g,T,pad,old,state in cases
    ])


def validate_fixed(cases,view):
    out={}
    for name,K,t,T,slots in cases:
        a=view[name]
        if slots==22:
            req(a=={"status":"insufficient_slots","raw":None},"overfull branch emitted partial result")
            continue
        p=candidate(K,t,T,slots)
        req(a["status"]=="fixed","fixed status",name,a["status"])
        exact=oracle_compare(a,p,K)
        if name.startswith("triple"):
            req(a["motion"]["peak"]==23 and a["motion"]["max_wrap"]==3 and exact.pure_while_live==1,
                "simultaneous wraps/pure bypass not actually replayed")
            got=[r for r in exact.cross_record if r[0]==11]
            req([(r[1],r[3],r[4]) for r in got]==[(1,1,5),(3,1,6),(5,1,6)],"wrong old/new split")
        out[name]={"O":a["O"],"V":a["V"],"raw_sha":sha(a["raw"]),"peak":a["motion"]["peak"],
                   "wraps":a["motion"]["w"]}
    req(out["triple23"]==out["triple27"],"unused slots changed output of an identical tape")
    return out


def axis_error(p,y,t):
    req(all(v[1:]==(0,0) for v in p+y),"test is not axial")
    return sum(Fraction(abs(sum(p[k][0]*u for k,u in r.items())-Q*z[0]),Q)
               for z,r in zip(y,t,strict=True))


def validate_study(cases,view,diag):
    out={}
    for name,pal,y,g,T,pad,old,st in cases:
        a=view[name]
        h=diag[name]
        req(a["status"]==h["status"]==st and h["queries"]==len(y) and h["cap_reject"]==0,
            "study search status/work",name,h)
        t,n=closest(pal,y,g)
        req(h["candidates"]<=n,"more actual points than exhaustive or mismatched counting",name)
        chosen=t if st=="complete" else old or old_pure(pal,y)
        selected_pad=pad if st=="complete" else 0
        p=candidate(len(pal),chosen,T,pad=selected_pad)
        exact=oracle_compare(a,p,len(pal),selected_pad)
        if name=="generated_wrap_Q20":
            req([c["recipe"] for c in a["trace"]]==[{0:1,1:1,2:18},{0:3,1:3,2:14},{0:10,1:7,2:3}]
                and exact.cross_record==[[1,2,3,2,12,4]],"candidate generator did not trigger actual wrap")
        if name=="actual_O_equal_T24000":
            req(a["O"]==24000 and a["pad"]>0,"T exact positive test")
        if name=="actual_O_plus_one":
            math0=candidate(len(pal),t,64000,pad=pad).evidence()["O"]
            req(math0==24001 and a["raw"]==candidate(len(pal),old,T).raw(),"immutable old after 24001 op candidate")
        if name=="pure_old_case":
            req(a["O"]==2*len(y) and all(len(r)==1 for r in chosen),"pure fallback not preserved")
        if g==10 and st=="complete":
            req(all(v%2==0 for r in chosen for v in r.values()) and a["motion"]["half_made"]==0,
                "odd weight escaped Q10")
        row={"status":st,"Q":g,"O":a["O"],"V":a["V"],"raw_sha":sha(a["raw"]),
             "wraps":a["motion"]["w"],"padding_operations":a["pad"],"work":h}
        if name.startswith("small_Q"):
            row["color_axis_uncosted_in_1e5_units"]=str(axis_error(pal,y,chosen))
        out[name]=row
    req(out["small_Q10"]["color_axis_uncosted_in_1e5_units"]=="2000" and
        out["small_Q20"]["color_axis_uncosted_in_1e5_units"]=="0","grid witness")
    return out


def prepared(fx,ss):
    a={}
    for name,K,t,T,S in fx:
        if S==22:
            a[name]={"status":"insufficient_slots"}
        else:
            x=candidate(K,t,T,S)
            a[name]={"status":"fixed","O":x.evidence()["O"],"V":x.evidence()["V"],
                     "raw_sha":sha(x.raw())}
    b={}
    for name,pal,y,g,T,pad,old,st in ss:
        t,n=closest(pal,y,g)
        chosen=t if st=="complete" else old or old_pure(pal,y)
        u=candidate(len(pal),chosen,T,pad=(pad if st=="complete" else 0))
        b[name]={"status":st,"O":u.evidence()["O"],"V":u.evidence()["V"],
                 "raw_sha":sha(u.raw()),"oracle_recipes":n}
    return a,b


def main():
    p=argparse.ArgumentParser(description=__doc__)
    q=p.add_mutually_exclusive_group(required=True)
    q.add_argument("--prepare-only",action="store_true")
    q.add_argument("--native")
    args=p.parse_args()
    fx,ss=fixed_probes(),studies()
    f,s=fixed_wire(fx),study_wire(ss)
    result={"artificial_only":True,"fixed_wire_sha":sha(f),"study_wire_sha":sha(s)}
    if args.prepare_only:
        a,b=prepared(fx,ss)
        result.update(fixed_expected=a,study_expected=b,native_processes=0)
    else:
        aa,da,osa,esa=native(args.native,f)
        bb,db,osb,esb=native(args.native,s)
        req(all(q["setup"]==q["mix"]==0 for q in da.values()),"fixed rendering entered candidate search")
        result.update(fixed=validate_fixed(fx,aa),study=validate_study(ss,bb,db),
            fixed_stdout_sha=osa,fixed_stderr_sha=esa,study_stdout_sha=osb,study_stderr_sha=esb,
            native_processes=2)
    print(json.dumps(result,sort_keys=True,indent=2))


if __name__=="__main__":
    main()
