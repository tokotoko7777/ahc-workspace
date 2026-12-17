#!/usr/bin/env python3
"""Compare the Q32 C++ port to the sealed, artificial-only Python references."""
import argparse
from collections import Counter
from fractions import Fraction
import hashlib
import json
import subprocess

from q32_u_physical import Replay, build, fixtures, vectors, Q
from q32_u_nearest import exhaustive, nearest_fast, synthetic_cases


def guard(ok,*why):
    if not ok:
        raise AssertionError(why)


def sha(b):
    return hashlib.sha256(b).hexdigest()


def wire(tag,entries):
    body=[f"{tag} {len(entries)}"]
    for head,rows in entries:
        body.append(" ".join(map(str,head)))
        body.extend(" ".join(map(str,r)) for r in rows)
    return ("\n".join(body)+"\n").encode("ascii")


def vals(r):
    return (len(r),*(t for pair in sorted(r.items()) for t in pair))


def decode_record(xs):
    n=int(xs[0])
    guard(1<=n<=3 and len(xs)==1+2*n,"recipe record",xs)
    ids=tuple(map(int,xs[1::2]))
    weights=tuple(map(int,xs[2::2]))
    guard(tuple(sorted(set(ids)))==ids and all(x>0 for x in weights),"recipe normalization",xs)
    return ids,weights


def recs(raw_name,target_lines,expected_count):
    out=[]
    for j,s in enumerate(target_lines):
        b=s.split()
        guard(b[:3]==[b"R",raw_name,str(j).encode("ascii")],
              "native recipe row",raw_name,b,j)
        k,v=decode_record(b[3:])
        out.append(dict(zip(k,v)))
    guard(len(out)==expected_count,"wrong number of chosen recipes",raw_name)
    return out


def decode_trials(blob):
    rows=blob.splitlines(keepends=True)
    blocks={}
    i=0
    while i<len(rows):
        fields=rows[i].split()
        guard(len(fields)>=3,"short stdout row",fields)
        tag,name,status=fields[:3]
        name=name.decode("ascii")
        status=status.decode("ascii")
        i+=1
        guard(name not in blocks,"duplicate output case",name)
        if tag==b"REJECT":
            guard(len(fields)==3,"reject row",fields)
            blocks[name]={"status":status,"raw":None}
            continue
        guard(tag==b"BEGIN" and len(fields)==8,"begin row",fields)
        h,V,ops,nlines,recipes=map(int,fields[3:])
        guard(h>0 and V>=h and nlines==39+ops and recipes in (0,h),"stdout block counts",fields)
        raw=b"".join(rows[i:i+nlines])
        i+=nlines
        guard(i<len(rows) and rows[i]==("END "+name+"\n").encode("ascii"),"end row",name)
        i+=1
        cur=recs(name.encode("ascii"),rows[i:i+recipes],recipes)
        i+=recipes
        blocks[name]={"status":status,"H":h,"V":V,"ops":ops,"raw":raw,"chosen":cur}
    return blocks


def traces(raw):
    result={}
    for ln in raw.decode("ascii").splitlines():
        tag,case,*rest=ln.split()
        guard(tag=="Q32_PORT" and case not in result,"trace tag",ln)
        r={}
        for kv in rest:
            k,v=kv.split("=",1)
            guard(k not in r,"trace duplicate key",kv)
            r[k]=v if k=="status" else int(v)
            guard(k=="status" or r[k]>=0,"negative trace field",kv)
        guard([r[k] for k in ("setup_clock","mix_clock","draw_clock")]==[0,0,0],
              "artificial stream used actual clocks",case)
        result[case]=r
    return result


def locked_engine(binary,payload):
    proc=subprocess.run([binary],input=payload,capture_output=True,timeout=15)
    guard(proc.returncode==0,"native exited nonzero",proc.returncode,proc.stderr)
    return proc.stdout,traces(proc.stderr),sha(proc.stderr)


def nearest_data():
    cases=synthetic_cases()
    data=wire("Q32_U_NEAREST_V1",[
        ((name,len(p),g),[*p,y,c]) for name,p,y,c,g in cases
    ])
    ref={}
    total=0
    for name,p,y,c,g in cases:
        expect,n=exhaustive(p,y,c,g)
        fast,_=nearest_fast(p,y,c,g)
        guard(expect==fast,"Python preflight disagrees",name)
        total+=n
        ref[name]=expect
    want=b"".join((" ".join(map(str,("N",name,d,len(ids),
                                    *(x for tup in zip(ids,weights) for x in tup))))+"\n").encode()
                   for name,(d,ids,weights) in ref.items())
    return data,want,len(ref),total


def fixed_data():
    cases=fixtures()+[("mixed_caps_and_bypass",20,vectors())]
    entries=[((name,K,len(rows),64000),[vals(r) for r in rows]) for name,K,rows in cases]
    entries.append((("illegal_wrap",2,2,64000),[vals({0:16,1:16}),vals({0:17,1:15})]))
    return cases,wire("Q32_U_TAPE_V1",entries)


def palette_tapes(pal,targets,grid):
    read=[0]*len(pal)
    tape=[]
    for y in targets:
        q=Q//grid
        caps=tuple((r or Q)//q for r in read)
        expected,_=exhaustive(pal,y,caps,grid)
        got,_=nearest_fast(pal,y,caps,grid)
        guard(expected==got,"synthetic study Python disagreement",y,grid,read)
        _,ids,n=expected
        v=dict(zip(ids,(int(x)*q for x in n)))
        if len(v)>1:
            for c,u in v.items():
                read[c]=(read[c] or Q)-u
                guard(read[c]>=0,"reference crossed residual")
        tape.append(v)
    return tape


def fallback_pure(pal,ys):
    def dist(a,b):
        return sum((a[i]-b[i])**2 for i in range(3))
    return [{min(range(len(pal)),key=lambda k:(dist(pal[k],v),k)):Q} for v in ys]


def portfolio_cases():
    pal=((32000,0,0),(0,0,0))
    ys=((13000,0,0),(19000,0,0))
    old=({0:16,1:16},{0:16,1:16})
    return [
        ("even_Q16",pal,ys,16,old,64000,(-1,-1,-1),"completed"),
        ("all_Q32",pal,ys,32,old,64000,(-1,-1,-1),"completed"),
        ("zero_setup",pal,ys,32,old,64000,(0,-1,-1),"stopped_setup"),
        ("later_setup",pal,ys,32,old,64000,(1,-1,-1),"stopped_setup"),
        ("zero_mix",pal,ys,32,old,64000,(-1,0,-1),"stopped_mix"),
        ("later_mix",pal,ys,32,old,64000,(-1,5,-1),"stopped_mix"),
        ("zero_draw",pal,ys,32,old,64000,(-1,-1,0),"stopped_draw"),
        ("late_draw_serializer",pal,ys,32,old,64000,(-1,-1,60),"stopped_draw"),
        ("tight_T_pure_old",pal,ys,32,None,4,(-1,-1,-1),"operation_cap"),
    ]


def portfolio_wire(cases):
    return wire("Q32_U_STUDY_V1",[
        ((name,len(pal),len(ys),T,grid,int(old is not None),*limits),
         [*pal,*ys,*[vals(r) for r in old or ()]])
        for name,pal,ys,grid,old,T,limits,st in cases
    ])


def axis_error(pal,ys,rows):
    guard(all(p[1:]==(0,0) for p in pal+ys),"artificial distance is on first axis")
    return sum(Fraction(abs(sum(pal[k][0]*n for k,n in r.items())-y[0]*Q),Q)
               for y,r in zip(ys,rows,strict=True))


def audit_fixed(binary,cases,data):
    raw,diag,ds=locked_engine(binary,data)
    blocks=decode_trials(raw)
    payloads={}
    for name,K,r in cases:
        p=build(K,r)
        expectation=p.wire()
        alt=blocks[name]
        info=p.bounds()
        guard(alt["status"]=="fixed" and alt["raw"]==expectation and not alt["chosen"],
              "fixed tape physical byte mismatch",name)
        guard((alt["H"],alt["V"],alt["ops"])==(info["H"],info["V"],info["ops"]),"native fixed action counts",name)
        b=Replay(alt["raw"],r,K).run()
        guard(b.snapshots==p.trace,"independent physical fixed tape disagrees",name)
        c=diag[name]
        for k,expect in (("status","fixed"),("setup_ticks",0),("mix_ticks",0),
                 ("actions",info["ops"]),("served",info["H"]),("stock_units",info["end_units"]),
                 ("left",p.stats["left_wall"]),("split",p.stats["right_create_wall"]),
                 ("half",p.stats["right_release_wall"]),("reset",p.stats["reset_wall"]),
                 ("odd_visits",p.stats["odd_visits"])):
            guard(c[k]==expect,"counter mismatch",name,k,c[k],expect)
        payloads[name]=sha(alt["raw"])
    rejected=blocks["illegal_wrap"]
    guard(rejected=={"status":"no_wrap","raw":None},"illegal wrap printed a solution",rejected)
    guard(diag["illegal_wrap"]["served"]==1,"wrap negative did not exercise partial scratch tape")
    return {"wire_sha256":sha(data),"native_stream_sha256":sha(raw),"trace_stream_sha256":ds,
            "fixed_output_sha256":payloads,"offers":sum(len(t) for _,_,t in cases),
            "no_wrap_rejected":1}


def audit_nearest(binary,data,wanted,n,total):
    raw,diag,ds=locked_engine(binary,data)
    guard(raw==wanted,"C++ distance/recipe including ties differs from exact independent enumeration")
    guard(len(diag)==n and all(c["queries"]==1 and c["draw_ticks"]==0 for c in diag.values()),
          "query proof wrong stage")
    return {"wire_sha256":sha(data),"native_stream_sha256":sha(raw),"trace_stream_sha256":ds,
            "matched":n,"oracle_enumerated":total,
            "native_actual_candidates":sum(c["candidates"] for c in diag.values()),
            "native_integer_lines":sum(c["lines"] for c in diag.values())}


def audit_portfolio(binary,cases,data):
    raw,diag,ds=locked_engine(binary,data)
    blocks=decode_trials(raw)
    report={}
    for name,pal,ys,grid,old,T,limits,st in cases:
        source=blocks[name]
        a=list(old) if old is not None else fallback_pure(pal,ys)
        chosen=palette_tapes(pal,ys,grid) if st=="completed" else a
        p=build(len(pal),chosen)
        wish=p.wire()
        guard(source["status"]==st and source["chosen"]==chosen and source["raw"]==wish,
              "study recipe/bytes do not match the expected arm or immutable old",name,source["status"])
        replay=Replay(source["raw"],chosen,len(pal)).run()
        guard(replay.snapshots==p.trace,"study independent BFS",name)
        proof=p.bounds()
        guard(source["ops"]==proof["ops"]<=T and source["V"]==proof["V"],"study operation/cap bound",name)
        c=diag[name]
        guard(c["status"]==st,"study trace status",name)
        if st.startswith("stopped_"):
            x=st.split("_")[1]
            at=("setup","mix","draw").index(x)
            guard(c[x+"_ticks"]==limits[at]+1 and limits[at]>=0,"stop guard not reached",name,c)
            guard(source["raw"]==build(len(pal),a).wire(),"fallback older bytes lost",name)
            if at<=1: guard(c["draw_ticks"]==0,"drawing before trial mix complete",name,c)
            if at==0: guard(c["mix_ticks"]==0,"mixing before index complete",name,c)
        if name=="late_draw_serializer":
            guard(c["served"]==len(ys) and c["render_rows"]>0,
                  "late cut must happen in serialization after all mixed serves",c)
        if name=="tight_T_pure_old":
            guard(all(len(r)==1 for r in chosen) and c["actions"]==T,
                  "operation cap not exercised at a hard limit",c)
        report[name]={"status":st,"grid":grid,"T":T,"output_sha256":sha(source["raw"]),
                      "stock":replay.snapshots[-1]["stock"],
                      "axis_distance_in_1e5_color_units":str(axis_error(pal,ys,chosen)),
                      "ops":source["ops"],"pours":source["V"],"counters":c}
    guard(report["even_Q16"]["axis_distance_in_1e5_color_units"]=="2000" and
          report["all_Q32"]["axis_distance_in_1e5_color_units"]=="0",
          "odd-grid synthetic witness did not separate the two grids")
    return {"wire_sha256":sha(data),"native_stream_sha256":sha(raw),"trace_stream_sha256":ds,
            "cases":report,"status_counts":dict(Counter(v["status"] for v in report.values()))}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    q=parser.add_mutually_exclusive_group(required=True)
    q.add_argument("--native")
    q.add_argument("--prepare-only",action="store_true")
    a=parser.parse_args()
    data,want,n,total=nearest_data()
    fixed,fx=fixed_data()
    cases=portfolio_cases()
    st=portfolio_wire(cases)
    if a.prepare_only:
        outline={}
        for name,pal,ys,grid,old,T,limits,status in cases:
            expected=(palette_tapes(pal,ys,grid) if status=="completed" else
                      list(old) if old is not None else fallback_pure(pal,ys))
            p=build(len(pal),expected)
            Replay(p.wire(),expected,len(pal)).run()
            guard(p.bounds()["ops"]<=T,"Python prepared fallback/candidate exceeds T")
            outline[name]={"status":status,"op_sha256":sha(p.wire()),"ops":p.bounds()["ops"],
                           "distance_1e5_units":str(axis_error(pal,ys,expected))}
        report={"mode":"artificial-reference-only","fixed_wire_sha256":sha(fx),
                "nearest_wire_sha256":sha(data),"nearest_expected_stdout_sha256":sha(want),
                "study_wire_sha256":sha(st),"study_expected":outline,
                "oracle_candidate_count":total,"oracle_nearest_cases":n,"native_runs":0}
    else:
        report={"mode":"native+independent-artificial","native_runs":3,
                "tapes":audit_fixed(a.native,fixed,fx),
                "nearest":audit_nearest(a.native,data,want,n,total),
                "study":audit_portfolio(a.native,cases,st)}
    print(json.dumps(report,sort_keys=True,indent=2,ensure_ascii=True))


if __name__=="__main__":
    main()
