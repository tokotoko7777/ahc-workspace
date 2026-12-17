#!/usr/bin/env python3
"""Q20/Q10 real-input fixed-work diagnostic, only the frozen known long-T nine.

Only explicit run opens those 9 case bodies and starts binaries. No generator,
new seed, production solver, leaderboard or timed-quality comparison.
"""
import argparse
from collections import Counter
import fcntl
from fractions import Fraction as F
import hashlib
import json
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import types

sys.dont_write_bytecode=True
CPU=7
Q=20
SCALE=10**12
SOLVER_WATCHDOG=12  # operational guard, not a comparison budget
COMMON=Path("/workspace/shared/ahc-matched-benchmark.lock")
IDS=tuple(f"K{k}-T1-D{d}" for k in range(3) for d in range(3))
ORDER=tuple((cid,g) for i,cid in enumerate(IDS) for g in ((10,20) if i%2==0 else (20,10)))
HEX=re.compile(r"[0-9a-f]{64}\Z")
ROM=re.compile(rb"Score = ([1-9][0-9]*)\s*\Z")
INTEGER=re.compile(r"(?:0|[1-9][0-9]*|-[1-9][0-9]*)\Z")

STANDALONE="29cb6c010a9ae8d8aca7a0b8ae51705efb8565e128571e34990979c3819c0e97"
SEAL_PIN="444951a5e78c129ebec03840b448d5d8ed2f4ae2ea1dd2140bdeebd74001bd57"
LOCKED_V={
    "pilot":{"frozen/manifest.json":"4feade25c1ebfc5d97cf143c486e106c4010a7a48e77cca04ab6fee31d312ee1",
             "incumbent/frozen-capture.json":"1d8eef5c31a9abbded45f9a0ba9de600a5b6ca80678abdc119e5d74aa5a916e4",
             "paired/cases.csv":"c53edb15212fa5e834d225fd7884733a4d24e8b0b392f688ef3b539e5bb9b930"},
    "geometry":{"known9-metadata.json":"9ca9c2a91b7a702a14a78583dfa78610ee0645291aea217c2f692bfafebef27b",
                "run/report.json":"59dcfd9259830f3e338f04eafb1ad02dd1f4fca624c4309d1a5ef5e50d16c3dd"},
    "no_wrap":{"q32-fixed-known9-seal.json":"246b344ca19be442de7c2c0ce0efc09985271f6fc9a91699014cd7ffb26134d8",
               "run/report.json":"ac9b63df3b6f7dfb44217b360be845cd431db9f7463cf8c9c016071af0a37b39",
               "q32_u_known9.py":"0c81df65b78e08d24675b7f671b92469d978d7e145227e51a157b41fdeb2a6f4"},
    "artificial":{"q20_u_wrap_port.cpp":"edf6ae13a1bba88b1984ea67d7e4882e941974c18370bf639c903416f4cc14ae",
                  "q20_u_wrap_port":"a2e9e76b50f44459ae7bc50efc789ab8ed8709e7c00a81553d2470e610c98718",
                  "q20_u_wrap.py":"a97c846837d3196ee9c079e60b470a74f12b9344f9bf9f59986184ed1e21405a",
                  "q32_u_nearest.py":"02c52e3b84b84a90169b298c6efcb07ca2bc3c76ae7b08bcb3bc04bdbc069874",
                  "native.stdout":"90cf28d9e6461b345f994ca5319818c4568f0131adcbf7fa7cef1decf193ae1a"},
    "judge":{"bin/official-vis":"8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102",
             "src/replay.py":"da25a67c84c62bda7ee7a588f757b444f2a16fd96201b7735026128a509a1906",
             "src/replay_bits.py":"b9c87c7cf32b2d0ad7bd878658cada6324e5021afa277b7a5de2e567ae7b157e"},
}
FROZEN_NAMES={
    "pilot":"q16-fixed-pilot-root.Eb1552DE/run",
    "geometry":"ahc48-support34-known9-root.KDW6RSQ3",
    "no_wrap":"ahc48-q32-u-known9-root.OerQcbm6",
    "artificial":"q20-wrap-port.42QFWLXo",
    "judge":"ahc048_k6_formal_prepared_20261217",
}
EVAL_KEYS=("cost","V","O","merges","splits","fractional_splits","discard_ops","clipping","end","raw_E")


class Stop(RuntimeError):
    pass


def req(ok, why):
    if not ok: raise Stop(why)


def sha(b):return hashlib.sha256(b).hexdigest()


def canon(o):return (json.dumps(o,sort_keys=True,indent=2,allow_nan=False)+"\n").encode("ascii")


def pin(path,h):
    b=path.read_bytes()
    req(sha(b)==h,f"SHA mismatch: {path.name}")
    return b


def save(path,obj):
    p=path.with_name("."+path.name+".tmp")
    p.write_bytes(canon(obj))
    p.replace(path)


def load_at(path,tag,h):
    mod=types.ModuleType(tag)
    mod.__file__=str(path)
    exec(compile(pin(path,h),str(path),"exec"),mod.__dict__)
    return mod


def roots(a):
    return {key:a.workspace/name for key,name in FROZEN_NAMES.items()}


def primitive(rows,g):
    pair=sum(math.comb(r["K"],2)*r["H"] for r in rows)
    triple=sum(math.comb(r["K"],3)*r["H"] for r in rows)
    pure=sum(r["K"]*r["H"] for r in rows)
    bound=3+2*(g-3).bit_length()
    return {"pure_points":pure,"pair_lines":pair,"triple_supports":triple,
            "triple_lines_upper_before_prune":triple*(g-2),
            "bound_poly_eval_upper_excluding_line_rechecks":triple*bound,
            "distance_eval_upper_before_prune":pure+2*pair+2*triple*(g-2),
            "unpruned_flat_bank_point_checks":pure+pair*(g-1)+triple*math.comb(g-1,2)}


def prepared(a):
    Pin={}
    R=roots(a)
    for k,tab in LOCKED_V.items():
        Pin[k]={name:pin(R[k]/name,h) for name,h in tab.items()}
    old=json.loads(Pin["geometry"]["known9-metadata.json"])
    ideal=json.loads(Pin["geometry"]["run/report.json"])
    previous=json.loads(Pin["no_wrap"]["run/report.json"])
    prep=json.loads(Pin["no_wrap"]["q32-fixed-known9-seal.json"])
    origin=json.loads(Pin["pilot"]["frozen/manifest.json"])
    art=json.loads(Pin["artificial"]["native.stdout"])
    req(art["artificial_only"] and art["native_processes"]==2
        and art["study"]["actual_O_plus_one"]["status"]=="operation_cap"
        and art["study"]["generated_wrap_Q20"]["wraps"]>=1, "artificial wrap/T proof")
    req(ideal["result"]=="fixed_known9_geometry_diagnosis_only" and
        previous["status"]=="fixed_known9_mechanism_complete" and previous["compared"]==9,
        "previous reference cohorts incomplete")
    for seq in (old["rows"],ideal["rows"],previous["rows"],prep["case_rows"]):
        req(tuple(r["id"] for r in seq)==IDS,"known9 roster differs")
    old_long=[r for r in origin["rows"] if r["scope"]=="main" and r["T"]>=24000]
    req(tuple(z["id"] for z in old_long)==IDS,"not the full fixed long-T slice")
    rows=[]
    for x,y,z,w in zip(old["rows"],ideal["rows"],previous["rows"],old_long,strict=True):
        req(x["input_sha"]==y["input_sha"]==w["input_sha"] and x["A_106_capture"]["cost"]==y["106_cost"]
            and z["106_reference_not_control"]==y["106_cost"],"reference identity conflict")
        keys=("id","K","T","D","seed","input_sha")
        req(all(x[k]==w[k] for k in keys) and x["N"]==20 and x["H"]==1000 and 24000<=x["T"]<=64000,
            "metadata operating domain")
        rows.append({
          **{k:x[k] for k in (*keys,"N","H","input_file")},
          "captured_106_not_current_105":x["A_106_capture"]["cost"],
          "known_continuous_three_ideal":[y["math_3"]["B_lo"],y["math_3"]["B_hi"]],
          "previous_no_wrap_Unrelated_Physical_Q16":z["Q16"]["cost"],
          "previous_no_wrap_Unrelated_Physical_Q32":z["Q32"]["cost"]})
    req(len(set(r["input_sha"] for r in rows))==9 and len(set(r["seed"] for r in rows))==9,
        "duplicate known input")
    return {
       "version":1,"roster":"all nine reused longT from original pilot and no-wrap diagnostic",
       "order":[[r,g] for r,g in ORDER],"rows":rows,"pin":LOCKED_V,
       "source_sha":STANDALONE,"primitive":{"Q10":primitive(rows,10),"Q20":primitive(rows,20)},
       "phase":"fixed complete work, no engine clock, fallback always excluded as candidate",
       "solver_ops_per_arm_upper":24060,"cpu":CPU,
       "solver_operational_watchdog_seconds":SOLVER_WATCHDOG,
       "quality_or_speed_gate":False,"formal_rank_recomputed":False,
       "current_rank_reference_not_remeasured":{"105_equivalent":244566103916},
    }


def read_fields(line,tag,string_keys=()):
    q=line.split()
    req(q and q[0]==tag,f"expected {tag}")
    out={}
    for w in q[1:]:
        k,v=w.split("=",1)
        req(k not in out,f"duplicate field {k}")
        if k in string_keys:out[k]=v
        else:
            req(INTEGER.fullmatch(v) is not None,f"noncanonical integer {k}")
            out[k]=int(v)
    return out


def decode_proof(raw,out,m,g):
    rows=raw.decode("ascii").splitlines()
    req(len(rows)>=3,"partial candidate diagnostics")
    h=read_fields(rows[0],"Q20_FIXED",("status","output"))
    w=read_fields(rows[1],"WORK")
    cap=read_fields(rows[2],"CAP")
    req(tuple(h[k] for k in ("grid","K","H","T","D"))==
        (g,m["K"],m["H"],m["T"],m["D"]) and h["slots"]==27 and h["pad"]==w["clock_probes"]==0,
        "stream header or fixed clock/shape")
    req(h["H"]==h["cups"] and 2*h["H"]<=h["H"]+h["V"]<=h["O"]<=h["T"] and
        h["O"]==h["H"]+h["V"]+h["left"]+h["split"]+h["release"]+h["reset"],
        "actual output O/V ledger")
    req(out.endswith(b"\n") and len(out.splitlines())==39+h["O"],"plain board byte length")
    req({"complete":"candidate","operation_cap":"pure_fallback",
         "candidate_invalid":"pure_fallback","insufficient_slots":"pure_fallback"}.get(h["status"])==h["output"],
         "status/old-complete branch")
    stop_type=None
    if h["status"]=="operation_cap":
        req(cap["O"]==h["T"] and cap["H"]+cap["V"]+cap["left"]+cap["split"]+cap["release"]+
            cap["reset"]+cap["pad"]==cap["O"] and cap["pad"]==0 and cap["H"]<h["H"],
            "failed-candidate O-prefix ledger")
        opcode=cap["opcode"]
        req(0<=cap["cell"]<400,"cap cell")
        if opcode==4:
            req(0<=cap["wall"]<=3,"unknown wall category at cap")
            stop_type=("left","split","release","reset")[cap["wall"]]
        else:
            req(opcode in (1,2) and cap["wall"]==-1,"unknown op at cap")
            stop_type="pour" if opcode==1 else "serve"
    else:
        req(all(cap[k]==-1 for k in ("opcode","wall","cell","O")),"unexpected cap telemetry")
    req(h["status"]!="complete" or
        (w["queries"]==h["H"] and w["cap_reject"]==0 and w["pair_cache"]==math.comb(m["K"],2) and
         w["tri_cache"]==math.comb(m["K"],3) and w["tri"]==m["H"]*w["tri_cache"] and
         w["lines"]<=w["tri"]*(g-2) and
         w["candidates"]<=m["H"]*m["K"]+2*m["H"]*w["pair_cache"]+2*w["lines"]),
        "not the fixed exact search work")
    at=3;loads={}
    for _ in range(h["loads"]):
        k,ix,lot,c,slot=rows[at].split();at+=1
        i,t,v,z=map(int,(ix,lot,c,slot))
        req(k=="LOAD" and 0<=i<h["O"] and t>0 and 0<=v<m["K"] and 0<=z<27 and i not in loads,
            "invalid physical lot row")
        loads[i]=(t,v,z)
    trace=[]
    for j in range(h["cups"]):
        k,jj,*s=rows[at].split();at+=1
        req(k=="CUP" and int(jj)==j,"cup sequence")
        begin,attach,deliver,n,d,e,f,*nums=map(int,s)
        req(0<=begin<=deliver<h["O"] and (attach==-1 or begin<=attach<=deliver) and 1<=n<=3 and
            0<=d<=6 and 0<=e<=6 and 0<=f<=m["K"] and len(nums)==2*n+4*d+e+4*f,"cup arity")
        off=0
        pairs=[]
        for _ in range(n):
            pairs.append(tuple(nums[off:off+2]));off+=2
        recipe=dict(pairs)
        req(len(recipe)==n and tuple(recipe)==tuple(sorted(recipe)) and
            all(0<=i<m["K"] and 1<=v<=Q and (g!=10 or v%2==0) for i,v in recipe.items()) and sum(recipe.values())==Q,
            "wrong recipe mass/quantization")
        draws=[]
        for _ in range(d):
            draws.append(tuple(nums[off:off+4]));off+=4
        retired=nums[off:off+e];off+=e
        left={}
        for _ in range(f):
            color,lot,slot,v=nums[off:off+4];off+=4
            req(0<=color<m["K"] and color not in left and lot>0 and 0<=slot<27 and 1<=v<Q,"inventory row")
            left[color]=(lot,slot,v)
        trace.append({"begin":begin,"attach":None if attach==-1 else attach,"deliver":deliver,
                      "recipe":recipe,"draws":draws,"retired":retired,"remaining":left})
    req(at==len(rows),"extra diagnostics")
    if h["output"]!="candidate":
        req(h["O"]==2*h["H"] and h["V"]==h["H"] and not loads and
            all(len(t["recipe"])==1 for t in trace),"fallback was not whole pure")
    return h,w,cap,stop_type,loads,trace


def squared(p,y,t):
    return sum((sum(p[k][j]*w for k,w in t.items())-Q*y[j])**2 for j in range(3))


def color_band(ds):
    a=b=0
    for z in ds:
        n=z*SCALE*SCALE
        m=math.isqrt(n)
        a+=m;b+=m+(m*m!=n)
    base=10*Q*SCALE
    shift=5*Q*SCALE
    return ((a+shift)//base,(b+shift-int(a!=b))//base)


def check_material(physical,trace,K):
    used=Counter()
    for cup in trace: used.update(cup["recipe"])
    out={}
    final=physical.active
    for k in range(K):
        V=(used[k]+Q-1)//Q
        r=V*Q-used[k]
        if not (physical.in_units[k]==V*Q and physical.out_units[k]==used[k] and
                (final[k][2] if k in final else 0)==r):
            raise Stop("per-color exact material/remaining conservation")
        out[k]={"used_units":used[k],"V":V,"remaining_units":r}
    return out


def safe_status(name,m,g,status,resource,**rest):
    return {"id":name,"K":m["K"],"T":m["T"],"D":m["D"],"grid":g,"status":status,
            "first_resource":resource,**rest}


def run_one(binary,r,raw,points,vis,check,case,g,b0):
    in_path=case.parent/"input.txt";out_path=case/"output.txt"
    name=r["id"];cp=None
    try:
        cp=subprocess.run([str(binary),"--grid",str(g)],input=raw,capture_output=True,
                         timeout=SOLVER_WATCHDOG)
    except subprocess.TimeoutExpired as e:
        out_path.write_bytes(e.stdout or b"")
        (case/"diagnostic.stderr").write_bytes(e.stderr or b"")
        return safe_status(name,r,g,"unresolved","solver_external_watchdog",judged=False),None
    except OSError as e:
        return safe_status(name,r,g,"unresolved","solver_launch",detail=str(e),judged=False),None
    out_path.write_bytes(cp.stdout)
    (case/"diagnostic.stderr").write_bytes(cp.stderr)
    pins={"board_sha":sha(cp.stdout),"diagnostic_sha":sha(cp.stderr),"input_sha":sha(raw)}
    if cp.returncode:
        return safe_status(name,r,g,"unresolved","solver_nonzero",rc=cp.returncode,judged=False,**pins),None
    try:
        h,w,cap,wall,loads,trace=decode_proof(cp.stderr,cp.stdout,r,g)
        colors,targets=points[:r["K"]],points[r["K"]:]
        replay=check[2](cp.stdout,trace,loads,r["K"]).run()
        need_p=check_material(replay,trace,r["K"])
        req(replay.pours==h["V"] and sum(z["V"] for z in need_p.values())==h["V"] and
            sum(z["remaining_units"] for z in need_p.values())==h["end"] and h["V"]-h["H"]<r["K"],
            "native material ledger differs from Fraction replay")
        req(h["O"]<=h["bound"]<=24060,"Q20 operation proof upper")
        prior_count=peak=visits=retired=direct=0
        for cup in trace:
            retired+=len(cup["retired"])
            if len(cup["recipe"])==1:
                direct+=1
            else:
                visits+=len(cup["draws"])
                born=sum(cup["begin"]<=i<cup["attach"] for i in loads)
                peak=max(peak,prior_count+born)
            prior_count=len(cup["remaining"])
        req(len(replay.cross_record)==h["wraps"] and
            (retired,direct,h["H"]-direct,visits,peak)==
            (h["retired"],h["direct"],h["mixed"],h["visits"],h["max_slots"]) and peak<=r["K"]+3,
            "native wrap, live slot or retirement counters differ from replay")
        info={"header":h,"work":w,"cap":cap,"cap_operation":wall,**pins}
        if h["status"]!="complete":
            # Fallback legality checked above; don't score or substitute it.
            return safe_status(name,r,g,"unresolved",h["status"],judged=False,**info),None
        try:
            sig=b0.official_once(vis,in_path,out_path,case)
        except Exception as exc:
            return safe_status(name,r,g,"unresolved","official_guard_or_rejection",
                               judged=False,detail=str(exc),**info),None
        pair=[f(raw,cp.stdout) for f in check[:2]]
        req(all(len(x)==len(EVAL_KEYS) for x in pair), "old replay schema")
        req(pair[0][:7]==pair[1][:7] and pair[0][:3]==(sig["cost"],h["V"],h["O"]),
            "official/old BFS/old bitset disagreement")
        req(pair[0][6]==pair[1][6]==0 and all(abs(x[7])<1e-9 and
            abs(x[8]*Q-h["end"])<1e-6 and math.isfinite(x[9]) for x in pair) and
            abs(pair[0][9]-pair[1][9])<1e-8,"old replay material/round disagreement")
        nums=[squared(colors,y,f["recipe"]) for y,f in zip(targets,trace,strict=True)]
        lo,hi=color_band(nums)
        mat=r["D"]*(h["V"]-h["H"])
        error=sig["cost"]-1-mat
        req(0<=lo<=error<=hi,"official error outside mathematical rounding enclosure")
        ds=canon(nums)
        (case/"color_numerators.json").write_bytes(ds)
        return safe_status(name,r,g,"complete",None,judged=True,**info,
            color_proof_sha=sha(ds),absolute_cost=sig["cost"],material=mat,error=error,band=[lo,hi],
            V=h["V"],O=h["O"],wraps=h["wraps"],slots_used=h["max_slots"],direct=h["direct"],
            pure_material=need_p,official=sig,
            bfs=dict(zip(EVAL_KEYS,pair[0],strict=True)),bit=dict(zip(EVAL_KEYS,pair[1],strict=True))),nums
    except (AssertionError,IndexError,KeyError,OSError,ValueError,Stop) as exc:
        return safe_status(name,r,g,"unresolved","independent_validation",
                           judged=False,detail=str(exc),**pins),None


def per_case_report(seal,results,cmp_by_case):
    out=[]
    failures=Counter()
    for row in seal["rows"]:
        k=row["id"]
        a,b=(results[f"{k}_Q{q0}"] for q0 in (10,20))
        coherent=a["status"]==b["status"]=="complete"
        item={x:row[x] for x in ("id","K","T","D","captured_106_not_current_105")}
        for q0,p in ((10,a),(20,b)):
            if p["status"]=="complete":
                item[f"Q{q0}"]={z:p[z] for z in ("status","O","V","absolute_cost","material","error","wraps","slots_used","direct")}
            else:
                item[f"Q{q0}"]={z:p.get(z) for z in ("status","first_resource","cap_operation","cap")}
                failures[p["first_resource"]]+=1
        if coherent:
            item["delta_cost_Q10_minus_Q20"]=a["absolute_cost"]-b["absolute_cost"]
            item["same_state_quantization"]=cmp_by_case[k]
        out.append(item)
    pair=[x for x in out if "delta_cost_Q10_minus_Q20" in x]
    stats=None
    if len(pair)==9:
        d=[x["delta_cost_Q10_minus_Q20"] for x in pair]
        p=[F(x["delta_cost_Q10_minus_Q20"],x["Q10"]["absolute_cost"]) for x in pair]
        stats={
          "Q20_wins_ties_losses":[sum(x>0 for x in d),d.count(0),sum(x<0 for x in d)],
          "absolute_gain_sum":sum(d),"absolute_gain_drop_max_1":sum(d)-max(d),
          "relative_gain_sum":str(sum(p)),"relative_gain_drop_max_1":str(sum(p)-max(p)),
          "median_relative":str(sorted(p)[4]),"worst_relative":str(min(p)),
          "sums":{f"Q{g}":{z:sum(r[f"Q{g}"][z] for r in pair)
               for z in ("O","V","absolute_cost","material","error","wraps","direct")
              } for g in (10,20)},
          "peak_slots":{f"Q{g}":max(r[f"Q{g}"]["slots_used"] for r in pair) for g in (10,20)},
          "row_strict_color_gain":sum(x["same_state_quantization"]["strictly_better"] for x in pair),
          "work":{f"Q{g}":{z:sum(results[f'{r["id"]}_Q{g}']["work"][z] for r in pair)
                         for z in ("setup","mix","draw","candidates","lines","bound_values")}
                         for g in (10,20)},
        }
    return {"fixed_expected":9,"complete_comparison_pairs":len(pair),
            "status":"fixed_mechanism_only" if stats is not None else "unresolved_no_replacement",
            "first_resource_counts":dict(failures),"rows":out,"aggregate":stats,
            "rank_and_speed_tested":False}


def lock():
    a=os.fstat(9);b=COMMON.stat()
    req((a.st_dev,a.st_ino)==(b.st_dev,b.st_ino),"FD9 does not hold common lock file")
    fcntl.flock(9,fcntl.LOCK_EX|fcntl.LOCK_NB)
    req(os.sched_getaffinity(0)=={CPU},"not exactly single CPU 7")


def main_work(a):
    lock()
    seal=prepared(a)
    frozen=a.seal.read_bytes()
    req(frozen==canon(seal),"metadata seal differs")
    req(a.seal_sha==SEAL_PIN and sha(frozen)==SEAL_PIN,"explicit approved metadata pin")
    pin(a.source,STANDALONE)
    exe=a.binary.resolve(strict=True)
    req(HEX.fullmatch(a.binary_sha),"explicit binary SHA")
    pin(exe,a.binary_sha)
    a.dest.mkdir()
    dest=a.dest.resolve(strict=True)
    (dest/"seal.json").write_bytes(frozen)
    info={"status":"pending","native_sha":a.binary_sha,"seal_sha":a.seal_sha,
          "arms":[],"arm_sha":{},"first_resource":None}
    save(dest/"execution.json",info)
    root=roots(a)
    b0=load_at(root["no_wrap"]/"q32_u_known9.py","older_fixed_util",LOCKED_V["no_wrap"]["q32_u_known9.py"])
    actions=(load_at(root["judge"]/"src/replay.py","q20old_bfs",LOCKED_V["judge"]["src/replay.py"]).replay,
       load_at(root["judge"]/"src/replay_bits.py","q20old_bit",LOCKED_V["judge"]["src/replay_bits.py"]).replay_bits,
       load_at(root["artificial"]/"q20_u_wrap.py","q20_stock_exact",LOCKED_V["artificial"]["q20_u_wrap.py"]).Exact)
    vis=(root["judge"]/"bin/official-vis").resolve(strict=True)

    data={}
    try:
        for r in seal["rows"]:
            cid=r["id"]; leaf=root["pilot"]/r["input_file"]
            req(not leaf.is_symlink() and leaf.resolve().is_relative_to((root["pilot"]/"frozen"/"cases").resolve()),
                "input escaped frozen pilot path")
            raw=pin(leaf,r["input_sha"]);points=b0.decode_case(raw,r)
            sub=dest/cid;sub.mkdir();(sub/"input.txt").write_bytes(raw)
            data[cid]=r,raw,points
    except Exception as e:
        info.update(status="unresolved_no_native_opened",first_resource="input_integrity",failure=str(e))
        save(dest/"execution.json",info)
        return 2

    results={};ds={}
    for cid,g in ORDER:
        r,raw,x=data[cid];tag=f"{cid}_Q{g}"
        sub=dest/cid/f"Q{g}";sub.mkdir()
        info["at_arm"]=tag
        save(dest/"execution.json",info)
        arow,n=run_one(exe,r,raw,x,vis,actions,sub,g,b0)
        results[tag]=arow
        if n is not None: ds[tag]=n
        save(sub/"arm.json",arow)
        info["arms"].append(tag)
        info["arm_sha"][tag]=sha(canon(arow))
        save(dest/"execution.json",info)
    cmp={}
    for cid in IDS:
        a,b=f"{cid}_Q10",f"{cid}_Q20"
        if a not in ds or b not in ds: continue
        aa,bb=ds[a],ds[b]
        if not all(y<=x for x,y in zip(aa,bb,strict=True)):
            info.update(status="fixed_quantization_audit_failed",first_resource="nested_exact_color",broken_case=cid)
            save(dest/"execution.json",info)
            return 2
        cmp[cid]={"strictly_better":sum(y<x for x,y in zip(aa,bb,strict=True)),"tied":sum(x==y for x,y in zip(aa,bb,strict=True))}
    report=per_case_report(seal,results,cmp)
    save(dest/"summary.json",report)
    info.update(status=report["status"],summary_sha=sha(canon(report)),at_arm=None)
    save(dest/"execution.json",info)
    print(json.dumps(info,sort_keys=True))
    return 0 if report["status"]=="fixed_mechanism_only" else 2


def readback(d):
    m=json.loads((d/"execution.json").read_bytes())
    req(m["seal_sha"]==SEAL_PIN,"archived known9 seal changed")
    seal=json.loads(pin(d/"seal.json",SEAL_PIN))
    req(m["arms"]==[f"{cid}_Q{g}" for cid,g in ORDER],"neutral incomplete run")
    tables={};cmp={};alln={}
    for cid,g in ORDER:
        tag=f"{cid}_Q{g}"
        root=d/cid/f"Q{g}"
        r=next(x for x in seal["rows"] if x["id"]==cid)
        pin(root.parent/"input.txt",r["input_sha"])
        x=json.loads(pin(root/"arm.json",m["arm_sha"][tag]))
        if "board_sha" in x:
            packet=pin(root/"output.txt",x["board_sha"])
            diag=pin(root/"diagnostic.stderr",x["diagnostic_sha"])
            req(x["input_sha"]==r["input_sha"],"mismatched arm/raw on readback")
            if x["status"]=="complete":
                h,w,cap,_,_,trace=decode_proof(diag,packet,r,g)
                req(h==x["header"] and w==x["work"] and cap==x["cap"],"candidate trace")
                nums=json.loads(pin(root/"color_numerators.json",x["color_proof_sha"]))
                lo,hi=color_band(nums)
                req(len(nums)==len(trace)==r["H"] and [lo,hi]==x["band"] and lo<=x["error"]<=hi,
                    "archived mathematical bound")
                vis=ROM.fullmatch(pin(root/"official.stdout",x["official"]["stdout_sha"]))
                req(vis and int(vis[1])==x["absolute_cost"]==x["bfs"]["cost"]==x["bit"]["cost"]==
                    1+x["material"]+x["error"] and not pin(root/"official.stderr",x["official"]["stderr_sha"]),
                    "archived score")
                alln[tag]=nums
        tables[tag]=x
    for cid in IDS:
        a,b=f"{cid}_Q10",f"{cid}_Q20"
        if a not in alln or b not in alln:continue
        aa,bb=alln[a],alln[b]
        req(all(y<=x for x,y in zip(aa,bb,strict=True)),"nesting in archived row")
        cmp[cid]={"strictly_better":sum(y<x for x,y in zip(aa,bb)),"tied":sum(y==x for x,y in zip(aa,bb))}
    o=per_case_report(seal,tables,cmp)
    req(canon(o)==pin(d/"summary.json",m["summary_sha"]),"readback summary changed")
    print(json.dumps({"status":o["status"],"pairs":o["complete_comparison_pairs"],"summary_sha":m["summary_sha"],
                      "native_processes":0,"official_processes":0},sort_keys=True))
    return 0 if o["status"]=="fixed_mechanism_only" else 2


def unit():
    fake=[{"K":k,"H":1000} for k in (16,16,15,17,17,18,20,20,19)]
    a,b=primitive(fake,10),primitive(fake,20)
    req(a["triple_supports"]==b["triple_supports"]==7_000_000 and
        (a["triple_lines_upper_before_prune"],b["triple_lines_upper_before_prune"])==
        (56_000_000,126_000_000),"counted primitive upper")
    p=((20000,0,0),(0,0,0))
    y=(7000,0,0)
    req(squared(p,y,{0:7,1:13})==0 and color_band([squared(p,y,{0:6,1:14})])==(100,100),
        "nested color artificial")
    try: read_fields("CAP a=-1 a=0","CAP")
    except Stop: pass
    else: raise AssertionError("duplicate cap field allowed")
    print(json.dumps({"unit":"artificial arithmetic and parser","launched":0,"real_reads":0,
                      "Q10_upper":a,"Q20_upper":b},sort_keys=True))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(dest="phase",required=True)
    sub.add_parser("unit")
    pre=sub.add_parser("prepare")
    pre.add_argument("--workspace",type=Path,required=True)
    r=sub.add_parser("run")
    r.add_argument("--workspace",type=Path,required=True)
    r.add_argument("--source",type=Path,required=True)
    r.add_argument("--binary",type=Path,required=True)
    r.add_argument("--binary-sha",required=True)
    r.add_argument("--seal",type=Path,required=True)
    r.add_argument("--seal-sha",required=True)
    r.add_argument("--dest",type=Path,required=True)
    r.add_argument("--approved-known9-fixed",action="store_true",required=True)
    rb=sub.add_parser("readback")
    rb.add_argument("--dest",type=Path,required=True)
    a=p.parse_args()
    try:
        if a.phase=="unit":unit()
        elif a.phase=="prepare":
            built=canon(prepared(a))
            req(sha(built)==SEAL_PIN,"known9 static metadata changed")
            sys.stdout.buffer.write(built)
        elif a.phase=="run":return main_work(a)
        else:return readback(a.dest)
        return 0
    except (Stop,KeyError,IndexError,ValueError,OSError,AssertionError) as e:
        print(f"Q20 fixed known9 unresolved; no retry or replacement: {e}",file=sys.stderr)
        return 2


if __name__=="__main__":
    sys.exit(main())
