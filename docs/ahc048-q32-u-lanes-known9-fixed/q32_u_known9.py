#!/usr/bin/env python3
"""Fixed known9 research check of Q16 vs Q32 on one U/no-wrap renderer.

Preparation does not open a real input. Only explicit run starts the frozen
diagnostic engine or the official local judge. No generator or current solver.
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

ORDER=tuple(f"K{k}-T1-D{d}" for k in range(3) for d in range(3))
Q=32
L=10**12
CPU=7
ENGINE_LIMIT=25
VIS_LIMIT=5
COMMON_LOCK=Path("/workspace/shared/ahc-matched-benchmark.lock")
META_PIN="9ca9c2a91b7a702a14a78583dfa78610ee0645291aea217c2f692bfafebef27b"
SEAL_PIN="246b344ca19be442de7c2c0ce0efc09985271f6fc9a91699014cd7ffb26134d8"
KNOWN={
    "known9-metadata.json":META_PIN,
    "run/report.json":"59dcfd9259830f3e338f04eafb1ad02dd1f4fca624c4309d1a5ef5e50d16c3dd",
}
PILOT={
    "frozen/manifest.json":"4feade25c1ebfc5d97cf143c486e106c4010a7a48e77cca04ab6fee31d312ee1",
    "incumbent/frozen-capture.json":"1d8eef5c31a9abbded45f9a0ba9de600a5b6ca80678abdc119e5d74aa5a916e4",
    "paired/cases.csv":"c53edb15212fa5e834d225fd7884733a4d24e8b0b392f688ef3b539e5bb9b930",
}
NATIVE={
    "q32_u_port":"774187ad71001ec2881d3f75a2f7c0fc89e53837a732d9825a431274d39eb688",
    "q32_u_port.cpp":"ab1223d1a68267503a3935639d9ca3e471f693444205e6d62ef731c6f15668eb",
    "native.log":"586adf55d6eca62e55746dcf0a446a87ba20a7a6c2d72e92c04f55fa96bf5e5b",
    "q32_u_physical.py":"fc2f4625a76db7ea7ddaf5ec647364595b190984bb8de18247e5cd52b41e26b0",
}
EVAL={
    "bin/official-vis":"8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102",
    "src/replay.py":"da25a67c84c62bda7ee7a588f757b444f2a16fd96201b7735026128a509a1906",
    "src/replay_bits.py":"b9c87c7cf32b2d0ad7bd878658cada6324e5021afa277b7a5de2e567ae7b157e",
}
HEX=re.compile(r"[a-f0-9]{64}\Z")
UI=re.compile(rb"(?:0|[1-9][0-9]*)\Z")
CMY=re.compile(rb"[01]\.[0-9]{5}\Z")
SCORE=re.compile(rb"Score = ([1-9][0-9]*)\s*\Z")
EVAL_KEYS=("cost","pours","ops","merges","splits","fractional_splits",
           "discard_ops","clipped_grams","final_grams","raw_E")


class Reject(RuntimeError):
    pass


def req(ok,label):
    if not ok:
        raise Reject(label)


def sha(b):
    return hashlib.sha256(b).hexdigest()


def canonical(o):
    return (json.dumps(o,sort_keys=True,indent=2,allow_nan=False)+"\n").encode("ascii")


def pinned(f,h):
    b=f.read_bytes()
    req(sha(b)==h,f"SHA mismatch: {f.name}")
    return b


def udec(t):
    req(UI.fullmatch(t) is not None,"noncanonical integer")
    return int(t)


def color_int(s):
    req(CMY.fullmatch(s) is not None,"expected official five-decimal color token")
    a=int(s[0:1])*100000+int(s[2:])
    req(0<=a<=100000,"CMY outside [0,100000]")
    return a


def decode_case(raw,r):
    lines=raw.splitlines()
    req(len(lines)==1+r["K"]+r["H"],"case record count")
    req(tuple(udec(x) for x in lines[0].split())==tuple(r[k] for k in ("N","K","H","T","D")),
        "case header differs from fixed pilot metadata")
    out=[]
    for ln in lines[1:]:
        w=ln.split()
        req(len(w)==3,"color arity")
        out.append(tuple(color_int(x) for x in w))
    return out


def ports(a):
    return a.fixed_run,a.known_root,a.port_stage,a.evaluator


def prepared(a):
    fixed,known,port,ev=ports(a)
    cache=[]
    for root,table in ((fixed,PILOT),(known,KNOWN),(port,NATIVE),(ev,EVAL)):
        cache.append({key:pinned(root/key,h) for key,h in table.items()})
    f,k,n,e=cache
    old=json.loads(k["known9-metadata.json"])
    ref=json.loads(k["run/report.json"])
    roster=json.loads(f["frozen/manifest.json"])
    proof=json.loads(n["native.log"].split(b"\n",1)[1])
    req(proof["mode"]=="native+independent-artificial" and proof["tapes"]["offers"]==108
        and proof["nearest"]["matched"]==73 and proof["study"]["status_counts"]==
        {"completed":2,"operation_cap":1,"stopped_setup":2,"stopped_mix":2,"stopped_draw":2},
        "required artificial evidence")
    req(ref["result"]=="fixed_known9_geometry_diagnosis_only","prior bound evidence incomplete")
    req(tuple(row["id"] for row in old["rows"])==ORDER==tuple(row["id"] for row in ref["rows"]),
        "prior known9 roster")
    req(tuple(row["id"] for row in roster["rows"] if row["scope"]=="main" and row["T"]>=24000)==ORDER,
        "not the entire long-T slice of the prior pilot")
    match={r["id"]:r for r in roster["rows"]}
    case_rows=[]
    for aug,diag in zip(old["rows"],ref["rows"],strict=True):
        cid=aug["id"]
        kd=match[cid]
        path=f"frozen/cases/{cid}.txt"
        req(aug["input_file"]==path and kd["input_file"]==path.removeprefix("frozen/"),"case relative path")
        req(all(aug[key]==kd[key] for key in ("seed","K","T","D","input_sha")) and
            diag["input_sha"]==aug["input_sha"],"old metadata input pin conflict")
        req(aug["A_106_capture"]["cost"]==diag["106_cost"] and
            aug["q16_fixed_pilot"]["cost"]==diag["q16_fixed_cost"],"old cost provenance")
        req(aug["N"]==20 and aug["H"]==1000 and 15<=aug["K"]<=20 and 24000<=aug["T"]<=64000
            and 10<=aug["D"]<=10000,"fixed-case operating domain")
        case_rows.append({
          **{t:aug[t] for t in ("id","input_file","input_sha","seed","N","K","H","T","D")},
          "106_capture_not_remeasured":aug["A_106_capture"],
          "different_prior_q16_renderer_not_a_control":aug["q16_fixed_pilot"]["cost"],
          "prior_ideal_three_cost":[diag["math_3"]["B_lo"],diag["math_3"]["B_hi"]],
          "prior_ideal_four_cost":[diag["math_4"]["B_lo"],diag["math_4"]["B_hi"]],
        })
    req(len({r["input_sha"] for r in case_rows})==len(ORDER),"duplicate inputs")
    arms=[f'{cid}_Q{res}' for i,cid in enumerate(ORDER)
          for res in ((16,32) if i%2==0 else (32,16))]
    return {
      "version":1,"label":"fixed-work mechanism only; all nine reused, no acceptance or rank",
      "case_rows":case_rows,"arm_order":arms,"fixed_limits":[-1,-1,-1],
      "engine_processes":1,"legacy_solver_processes":0,"official_local_vis_processes_max":18,
      "cpu":CPU,"engine_operational_stop_seconds":ENGINE_LIMIT,"one_vis_operational_stop_seconds":VIS_LIMIT,
      "pins":{"pilot":PILOT,"known_geometry":KNOWN,"native":NATIVE,"eval":EVAL},
      "native_artificial_streams":{"nearest":proof["nearest"]["native_stream_sha256"],
         "tapes":proof["tapes"]["native_stream_sha256"],"study":proof["study"]["native_stream_sha256"]},
      "baseline": "same U/no-wrap greedy even Q16; old 106 is context and current 105 longT is not rerun",
      "error_enclosure_root_scale":L,
    }


def write_json(p,o):
    # Never overwrites an earlier run's artifact. In a new run, checkpoints are
    # replaced atomically so a stopped external process cannot leave torn JSON.
    t=p.with_name("."+p.name+".tmp")
    t.write_bytes(canonical(o))
    t.replace(p)


def rec_from(t):
    req(bool(t),"empty recipe")
    n=udec(t[0])
    req(1<=n<=3 and len(t)==1+2*n,"recipe arity")
    pairs=list(zip(map(udec,t[1::2]),map(udec,t[2::2]),strict=True))
    ids=[i for i,_ in pairs]
    req(ids==sorted(set(ids)) and all(1<=w<=Q for _,w in pairs) and sum(w for _,w in pairs)==Q,
        "recipe support or mass")
    return dict(pairs)


def parse_arm_stream(blob,seal):
    out={}
    case={r["id"]:r for r in seal["case_rows"]}
    lines=blob.splitlines(keepends=True)
    i=0
    for name in seal["arm_order"]:
        cid,grid=name.split("_Q")
        r=case[cid]
        x=lines[i].split()
        i+=1
        req(len(x)==8 and x[:2]==[b"BEGIN",name.encode("ascii")],"native arm identity or partial stream")
        desc=x[2].decode("ascii")
        h,V,O,nrows,nrec=map(udec,x[3:])
        req(h==nrec==r["H"] and nrows==39+O and h+V<=O<=r["T"] and V>=h,"native board counters")
        raw=b"".join(lines[i:i+nrows])
        i+=nrows
        req(lines[i]==f"END {name}\n".encode("ascii"),"native board termination")
        i+=1
        tape=[]
        for j in range(h):
            z=lines[i].split(); i+=1
            req(z[:3]==[b"R",name.encode("ascii"),str(j).encode("ascii")],"native tape record sequence")
            one=rec_from(z[3:])
            req(max(one)<r["K"] and (grid=="32" or all(u%2==0 for u in one.values())),
                "unexpected color or odd recipe in Q16")
            tape.append(one)
        out[name]={"status":desc,"H":h,"V":V,"O":O,"board":raw,"tape":tape}
    req(i==len(lines),"extra native output")
    return out


def native_counters(raw,expected):
    result={}
    for line,name in zip(raw.splitlines(),expected,strict=True):
        tag,who,*words=line.decode("ascii").split()
        req(tag=="Q32_PORT" and name==who,"native trace order")
        row={}
        for kv in words:
            k,v=kv.split("=",1)
            req(k not in row,"duplicate native key")
            row[k]=v if k=="status" else int(v)
            req(k=="status" or row[k]>=0,"negative native counter")
        req(all(row[k]==0 for k in ("setup_clock","mix_clock","draw_clock")),"fixed run probed real clock")
        result[name]=row
    req(tuple(result)==tuple(expected),"native trace count")
    return result


def clinical_trace(tape,r,grid):
    stock=[0]*r["K"]
    rows=[]
    direct=absent=parity=0
    factor=Q//grid
    for rec in tape:
        before=stock.copy()
        limit=[(v or Q)//factor for v in before]
        capacities=sorted((c for c in limit if c),reverse=True)
        mixed_possible=len(capacities)>=2 and sum(capacities[:3])>=grid
        if len(rec)==1:
            direct+=1
            absent+=int(not mixed_possible)
        else:
            parity+=sum(w%2 for w in rec.values())
            for c,w in rec.items():
                req(w%factor==0 and w//factor<=limit[c],"no-wrap/step violated in native tape")
                stock[c]=(stock[c] or Q)-w
        rows.append((before,stock.copy()))
    return {
       "stock_pairs":rows,"mixed":len(tape)-direct,"pure_direct":direct,
       "direct_when_no_mixed_feasible":absent,"direct_with_some_mixed_feasible":direct-absent,
       "odd_visits":parity,"ending_stock":stock,
       "min_positive_ready":min((v for before,_ in rows for v in before if v),default=0),
    }


def color_sq(palette,target,recipe):
    diff=[sum(palette[k][i]*v for k,v in recipe.items())-Q*target[i] for i in range(3)]
    return sum(x*x for x in diff)


def band(ds):
    low=high=0
    for a in ds:
        n=a*L*L
        u=math.isqrt(n)
        req(u*u<=n<(u+1)*(u+1),"root arithmetic")
        low+=u
        high+=u+(u*u!=n)
    shift=5*Q*L
    den=10*Q*L
    return ((low+shift)//den,(high+shift-int(low!=high))//den)


def condition_under(r,stock,grid):
    if len(r)==1:
        return (True,True)
    return (all(w<= (stock[k] or Q) for k,w in r.items()),
            grid==32 or all(w%2==0 for w in r.values()))


def compare_histories(x,y,a,b,coords,targets):
    # No second search. If the other saved recipe was feasible in this
    # exact state, exact 1-step nearest must be at least as good.
    c=Counter()
    for j,(q16,q32,v) in enumerate(zip(x,y,targets,strict=True)):
        p16,p32=a["stock_pairs"][j][0],b["stock_pairs"][j][0]
        dx=color_sq(coords,v,q16); dy=color_sq(coords,v,q32)
        c["rows"]+=1
        c["same_stock_before"]+=int(p16==p32)
        c["same_chosen_recipe"]+=int(q16==q32)
        c["Q32_odd_rows"]+=int(any(w%2 for w in q32.values()))
        ok32,_=condition_under(q16,p32,32)
        ok16,even=condition_under(q32,p16,16)
        c["Q16_recipe_fits_Q32_stock"]+=int(ok32)
        c["Q32_recipe_fits_Q16_stock_ignoring_grid"]+=int(ok16)
        c["Q32_recipe_fits_Q16_grid_ignoring_stock"]+=int(even)
        c["Q32_recipe_fits_Q16_both"]+=int(ok16 and even)
        c["Q32_color_better_same_stock"]+=int(p16==p32 and dy<dx)
        c["Q32_color_worse_distinct_stock"]+=int(p16!=p32 and dy>dx)
        if ok32: req(dy<=dx,"Q32 lost to a legal witness under its own stock")
        if ok16 and even: req(dx<=dy,"Q16 lost to a legal witness under its own stock")
        if p16==p32: req(ok32 and dy<=dx,"same-state nesting violation")
    return dict(c)


def stage_data(fixed,seal):
    result={}
    for r in seal["case_rows"]:
        p=fixed/r["input_file"]
        req(not p.is_symlink() and p.resolve(strict=True).is_relative_to(
            (fixed/"frozen"/"cases").resolve(strict=True)),"not a pinned pilot leaf")
        raw=pinned(p,r["input_sha"])
        points=decode_case(raw,r)
        result[r["id"]]=(r,raw,points)
    return result


def arm_wire(seal,data):
    out=[f'Q32_U_STUDY_V1 {len(seal["arm_order"])}']
    for name in seal["arm_order"]:
        r,_,points=data[name.split("_Q")[0]]
        g=int(name.split("_Q")[1])
        # oldmode=0 creates complete pure fallback internally; if activated
        # its score is not used as the candidate arm.
        out.append(f'{name} {r["K"]} {r["H"]} {r["T"]} {g} 0 -1 -1 -1')
        out.extend(" ".join(map(str,p)) for p in points)
    return ("\n".join(out)+"\n").encode("ascii")


def load_module(path,key,h):
    mod=types.ModuleType(key)
    mod.__file__=str(path)
    exec(compile(pinned(path,h),str(path),"exec"),mod.__dict__)
    return mod


def official_once(vis,in_path,out_path,case_dir):
    try:
        p=subprocess.run([str(vis),str(in_path),str(out_path)],cwd=case_dir,
                         capture_output=True,timeout=VIS_LIMIT)
    except subprocess.TimeoutExpired as e:
        (case_dir/"official.stdout").write_bytes(e.stdout or b"")
        (case_dir/"official.stderr").write_bytes(e.stderr or b"")
        raise Reject("official operational stop") from e
    (case_dir/"official.stdout").write_bytes(p.stdout)
    (case_dir/"official.stderr").write_bytes(p.stderr)
    html=case_dir/"vis.html"
    svg=None
    if html.is_file():
        svg=sha(html.read_bytes())
        html.unlink()
    m=SCORE.fullmatch(p.stdout)
    req(not p.returncode and m is not None and not p.stderr,"official nonpositive/illegal/malformed result")
    return {"cost":int(m[1]),"stdout_sha":sha(p.stdout),"stderr_sha":sha(p.stderr),
            "html_sha_discarded_after_hash":svg}


def audit_arm(vis,audit,in_path,case_dir,r,raw,points,block,trace,grid):
    req(block["status"]==trace["status"]=="completed","fallback: candidate not a completed raw arm")
    recipe=block["tape"]
    palette,targets=points[:r["K"]],points[r["K"]:]
    s=clinical_trace(recipe,r,grid)
    row=audit[2](block["board"],recipe,r["K"]).run()
    req(row.snapshots==[{"stock":after,"half":[x%2 for x in after]} for _,after in s["stock_pairs"]],
        "Fraction replay differs from actual prescribed stock")
    req(s["odd_visits"]==trace["odd_visits"] and trace["direct"]==s["pure_direct"] and
        trace["served"]==r["H"] and trace["actions"]==block["O"] and
        trace["stock_units"]==sum(s["ending_stock"]) and sum(row.literal_pours.values())==block["V"],
        "native opcode/material counters versus independently reproduced")
    ds=[color_sq(palette,t,x) for t,x in zip(targets,recipe,strict=True)]
    el,eu=band(ds)
    # Score is small-first; cost_e is fixed by the official output and
    # separately audited BFS+bit, not manufactured from the colors alone.
    official=official_once(vis,in_path,case_dir/"output.txt",case_dir)
    two=tuple(a(raw,block["board"]) for a in audit[:2])
    for z in two: req(len(z)==len(EVAL_KEYS),"old independent replay schema")
    req(two[0][:7]==two[1][:7] and two[0][:3]==(official["cost"],block["V"],block["O"]),
        "official/BFS/bit disagreement")
    req(two[0][6]==two[1][6]==0 and all(abs(x[7])<1e-9 and abs(x[8]*Q-sum(s["ending_stock"]))<1e-6
        and math.isfinite(x[9]) for x in two) and abs(two[0][9]-two[1][9])<1e-8,
        "old replay differs in material, discard, terminal residue or error")
    material=r["D"]*(block["V"]-r["H"])
    error=official["cost"]-1-material
    req(0<=el<=error<=eu,"mathematical color enclosure disagrees with official error")
    req((block["V"]-r["H"])*Q==sum(s["ending_stock"]) and r["H"]<=block["V"]<=r["H"]+r["K"]-1,
        "pure residue and material bound")
    req(block["O"]<=2*r["H"]+15*s["mixed"]+3*r["K"],"operation proof bound")
    proof={
       "status":"official+bfs+bits+exact-color-stock",
       "arm_grid":grid,"cost":official["cost"],"V":block["V"],"O":block["O"],
       "extra_pours":block["V"]-r["H"],"material":material,"error":error,"error_bounds":[el,eu],
       "color_raw_E_float":two[0][-1],
       "official":official,"bfs":dict(zip(EVAL_KEYS,two[0],strict=True)),
       "bit":dict(zip(EVAL_KEYS,two[1],strict=True)),
       "diagnostic":{k:v for k,v in s.items() if k!="stock_pairs"},
       "native_counts":trace,
    }
    stock_raw=canonical(s["stock_pairs"])
    (case_dir/"stock-history.json").write_bytes(stock_raw)
    proof["stock_history_sha"]=sha(stock_raw)
    return proof,s


def digest_score(row):
    return {k:row[k] for k in ("cost","V","O","extra_pours","material","error")}


def summarizes(seal,results,per_case):
    rows=[]
    for r in seal["case_rows"]:
        cid=r["id"]
        a,b=(results[f"{cid}_Q{g}"] for g in (16,32))
        both=a["status"]==b["status"]=="official+bfs+bits+exact-color-stock"
        out={"id":cid,"K":r["K"],"T":r["T"],"D":r["D"],"status_pair":"compared" if both else "unresolved",
             "106_reference_not_control":r["106_capture_not_remeasured"]["cost"],
             "prior_ideal_three_not_attained_by_claim":r["prior_ideal_three_cost"],
             "Q16":digest_score(a) if both else {"status":a["status"]},
             "Q32":digest_score(b) if both else {"status":b["status"]}}
        if both:
            out["delta_Q16_minus_Q32"]=a["cost"]-b["cost"]
            out["diagnostic_cross_state"]=per_case[cid]
        rows.append(out)
    ok=[r for r in rows if r["status_pair"]=="compared"]
    if len(ok)!=len(ORDER):
        main=None
        status="unresolved_no_replacements"
    else:
        vals=[r["delta_Q16_minus_Q32"] for r in rows]
        rp=[F(r["delta_Q16_minus_Q32"],r["Q16"]["cost"]) for r in rows]
        mids=sorted(rp)
        status="fixed_known9_mechanism_complete"
        main={
           "wins":sum(v>0 for v in vals),"ties":vals.count(0),"losses":sum(v<0 for v in vals),
           "raw_total_gain":sum(vals),"largest_raw_gain_removed":sum(vals)-max(vals),
           "signed_relative_gain_sum_exact":str(sum(rp)),
           "largest_relative_gain_removed_exact":str(sum(rp)-max(rp)),
           "median_relative_gain_exact":str(mids[len(mids)//2]),
           "max_deterioration_exact":str(max(F(0),-min(rp))),
           "sums":{f"Q{g}":{k:sum(r[f"Q{g}"][k] for r in rows)
                     for k in ("cost","V","O","extra_pours","material","error")} for g in (16,32)},
           "behavior_sums":{f"Q{g}":{k:sum(results[f'{r["id"]}_Q{g}']["diagnostic"][k] for r in rows)
                        for k in ("mixed","pure_direct","direct_when_no_mixed_feasible",
                                  "direct_with_some_mixed_feasible","odd_visits")} for g in (16,32)},
           "cross_state_sums":dict(sum((Counter(per_case[r["id"]]) for r in rows),Counter())),
           "phases":{f"Q{g}":{k:sum(results[f'{r["id"]}_Q{g}']["native_counts"][k] for r in rows)
                     for k in ("setup_ticks","mix_ticks","draw_ticks","candidates","bound_values")}
                     for g in (16,32)},
        }
    return {"version":1,"status":status,"expected":len(ORDER),"compared":len(ok),
            "rows":rows,"summary":main,"rank_or_timed_performance":False,
            "context":"old 106 reference only; no new strong 105 run; same renderer and different historical stock trajectories"}


def check_lock():
    fd=9
    mine=os.fstat(fd)
    lock=COMMON_LOCK.stat()
    req((mine.st_dev,mine.st_ino)==(lock.st_dev,lock.st_ino),"fd9 does not refer to common lock")
    fcntl.flock(fd,fcntl.LOCK_EX|fcntl.LOCK_NB)
    req(os.sched_getaffinity(0)=={CPU},f"fixed proof needs single CPU {CPU}")


def run_gate(a):
    check_lock()
    computed=prepared(a)
    seal_raw=pinned(a.seal,SEAL_PIN)
    req(canonical(computed)==seal_raw,"prepared roster/assets differ")
    a.dest.mkdir()
    dest=a.dest.resolve(strict=True)
    (dest/"seal.json").write_bytes(seal_raw)
    state={"status":"pending","expected":computed["arm_order"],"completed":[],
           "seal_sha256":SEAL_PIN,"input_checked":False,"arm_proof_sha":{}}
    write_json(dest/"execution.json",state)
    try:
        data=stage_data(a.fixed_run,computed)
    except (OSError,Reject,ValueError) as e:
        state.update(status="input_contract_unresolved_no_retry",reason=str(e))
        write_json(dest/"execution.json",state)
        return 2
    state["input_checked"]=True
    for cid,(_,raw,_) in data.items():
        d=dest/cid
        d.mkdir()
        (d/"input.txt").write_bytes(raw)
    blob=arm_wire(computed,data)
    state["wire_sha"]=sha(blob)
    write_json(dest/"execution.json",state)
    try:
        native=subprocess.run([str((a.port_stage/"q32_u_port").resolve(strict=True))],
          input=blob,capture_output=True,timeout=ENGINE_LIMIT)
    except subprocess.TimeoutExpired as e:
        (dest/"native.stdout").write_bytes(e.stdout or b"")
        (dest/"native.stderr").write_bytes(e.stderr or b"")
        state["status"]="candidate_operational_stop_no_retry"
        write_json(dest/"execution.json",state)
        return 2
    (dest/"native.stdout").write_bytes(native.stdout)
    (dest/"native.stderr").write_bytes(native.stderr)
    state.update(native_stdout_sha=sha(native.stdout),native_stderr_sha=sha(native.stderr),
                 native_rc=native.returncode)
    write_json(dest/"execution.json",state)
    try:
        req(native.returncode==0,"candidate process interrupted")
        blocks=parse_arm_stream(native.stdout,computed)
        counters=native_counters(native.stderr,computed["arm_order"])
    except (Reject,ValueError,IndexError) as e:
        state.update(status="invalid_candidate_packet_no_retry",reason=str(e))
        write_json(dest/"execution.json",state)
        return 2
    ev=a.evaluator
    check=(load_module(ev/"src/replay.py","u32_old_bfs",EVAL["src/replay.py"]).replay,
           load_module(ev/"src/replay_bits.py","u32_old_bit",EVAL["src/replay_bits.py"]).replay_bits,
           load_module(a.port_stage/"q32_u_physical.py","u32_exact_physical",NATIVE["q32_u_physical.py"]).Replay)
    vis=(ev/"bin/official-vis").resolve(strict=True)
    results={}
    hist={}
    cross={}
    for name in computed["arm_order"]:
        cid,level=name.split("_Q")
        r,raw,coords=data[cid]
        g=int(level)
        block=blocks[name]
        d=dest/cid/f"Q{g}"
        d.mkdir()
        (d/"output.txt").write_bytes(block["board"])
        frozen_tape=canonical([sorted(t.items()) for t in block["tape"]])
        (d/"tape.json").write_bytes(frozen_tape)
        try:
            proof,s=audit_arm(vis,check,d.parent/"input.txt",d,r,raw,coords,block,counters[name],g)
            hist[name]=s
        except (AssertionError,IndexError,KeyError,OSError,ValueError,Reject) as x:
            proof={"status":"unresolved_candidate_arm","code":type(x).__name__,"reason":str(x),
                   "raw_port_status":block["status"]}
        proof.update(board_sha=sha(block["board"]),tape_sha=sha(frozen_tape),input_sha=sha(raw))
        results[name]=proof
        write_json(d/"proof.json",proof)
        state["arm_proof_sha"][name]=sha(canonical(proof))
        state["completed"].append(name)
        write_json(dest/"execution.json",state)
    try:
        for cid in ORDER:
            l,r=f"{cid}_Q16",f"{cid}_Q32"
            if l not in hist or r not in hist: continue
            row,_,p=data[cid]
            cross[cid]=compare_histories(blocks[l]["tape"],blocks[r]["tape"],hist[l],hist[r],
                                        p[:row["K"]],p[row["K"]:])
    except (Reject,ValueError,IndexError) as e:
        state.update(status="cross_state_audit_unresolved_no_retry",reason=str(e))
        write_json(dest/"execution.json",state)
        return 2
    write_json(dest/"cross.json",cross)
    report=summarizes(computed,results,cross)
    write_json(dest/"report.json",report)
    state.update(status=report["status"],report_sha=sha(canonical(report)),cross_sha=sha(canonical(cross)))
    write_json(dest/"execution.json",state)
    print(json.dumps(state,sort_keys=True))
    return 0 if report["status"]=="fixed_known9_mechanism_complete" else 2


def readback(dest):
    z=json.loads((dest/"execution.json").read_bytes())
    seal=json.loads(pinned(dest/"seal.json",SEAL_PIN))
    req(z["seal_sha256"]==SEAL_PIN and z["completed"]==seal["arm_order"] and z["native_rc"]==0,
        "unfinished run, nothing comparable")
    ar=parse_arm_stream(pinned(dest/"native.stdout",z["native_stdout_sha"]),seal)
    co=native_counters(pinned(dest/"native.stderr",z["native_stderr_sha"]),seal["arm_order"])
    cross0=json.loads(pinned(dest/"cross.json",z["cross_sha"]))
    rem={}
    data={}
    sum_states={}
    for r in seal["case_rows"]:
        cid=r["id"]
        raw=pinned(dest/cid/"input.txt",r["input_sha"])
        data[cid]=decode_case(raw,r)
    for name in seal["arm_order"]:
        cid,g=name.split("_Q")
        r=next(t for t in seal["case_rows"] if t["id"]==cid)
        p=dest/cid/("Q"+g)
        row=json.loads(pinned(p/"proof.json",z["arm_proof_sha"][name]))
        req(pinned(p/"output.txt",row["board_sha"])==ar[name]["board"] and
            pinned(p/"tape.json",row["tape_sha"])==canonical([sorted(t.items()) for t in ar[name]["tape"]]) and
            row["input_sha"]==r["input_sha"],"archived raw output/tape mismatch")
        if row["status"]=="official+bfs+bits+exact-color-stock":
            o=row["official"]
            m=SCORE.fullmatch(pinned(p/"official.stdout",o["stdout_sha"]))
            req(m is not None and not pinned(p/"official.stderr",o["stderr_sha"]),"archived judge stdout")
            req(int(m[1])==o["cost"]==row["cost"]==row["bfs"]["cost"]==row["bit"]["cost"] and
                row["cost"]==1+row["material"]+row["error"],"archived absolute ledger")
            req(row["V"]==ar[name]["V"]==row["bfs"]["pours"]==row["bit"]["pours"] and
                row["O"]==ar[name]["O"]==row["bfs"]["ops"]==row["bit"]["ops"] and
                row["native_counts"]==co[name] and row["material"]==r["D"]*(row["V"]-r["H"]),
                "archived counters and material")
            s=clinical_trace(ar[name]["tape"],r,int(g))
            jj=pinned(p/"stock-history.json",row["stock_history_sha"])
            req(jj==canonical(s["stock_pairs"]),"independent readback stock history")
            cols=data[cid]
            nums=[color_sq(cols[:r["K"]],y,t) for y,t in zip(cols[r["K"]:],ar[name]["tape"],strict=True)]
            lo,hi=band(nums)
            req([lo,hi]==row["error_bounds"] and lo<=row["error"]<=hi,
                "archived color math differs")
            sum_states[name]=s
        rem[name]=row
    cross={}
    for r in seal["case_rows"]:
        cid=r["id"]
        l,m=cid+"_Q16",cid+"_Q32"
        if l not in sum_states or m not in sum_states: continue
        p=data[cid]
        cross[cid]=compare_histories(ar[l]["tape"],ar[m]["tape"],sum_states[l],sum_states[m],
                                     p[:r["K"]],p[r["K"]:])
    req(cross==cross0,"cross-state summary changed")
    report=summarizes(seal,rem,cross)
    req(canonical(report)==pinned(dest/"report.json",z["report_sha"]) and report["status"]==z["status"],
        "report readback differs")
    print(json.dumps({"readback":report["status"],"rows":report["compared"],
                      "report_sha":z["report_sha"],"processes_started":0},sort_keys=True))
    return 0 if report["status"]=="fixed_known9_mechanism_complete" else 2


def unit():
    m={"id":"a","N":20,"K":2,"H":2,"D":50,"T":24000}
    bb=b"20 2 2 24000 50\n0.32000 0.00000 0.00000\n0.00000 0.00000 0.00000\n0.13000 0.00000 0.00000\n0.19000 0.00000 0.00000\n"
    p,y=decode_case(bb,m)[:2],decode_case(bb,m)[2:]
    x=[{0:12,1:20},{0:20,1:12}]
    z=[{0:13,1:19},{0:19,1:13}]
    a,b=clinical_trace(x,m,16),clinical_trace(z,m,32)
    cross=compare_histories(x,z,a,b,p,y)
    req(cross=={"rows":2,"same_stock_before":1,"same_chosen_recipe":0,
        "Q32_odd_rows":2,"Q16_recipe_fits_Q32_stock":1,
        "Q32_recipe_fits_Q16_stock_ignoring_grid":1,
        "Q32_recipe_fits_Q16_grid_ignoring_stock":0,"Q32_recipe_fits_Q16_both":0,
        "Q32_color_better_same_stock":1,"Q32_color_worse_distinct_stock":0}, "unit cross")
    req(band([color_sq(p,v,r) for v,r in zip(y,x)])==(200,200) and
        band([color_sq(p,v,r) for v,r in zip(y,z)])==(0,0),"unit mathematical rounding")
    fake={"case_rows":[m],"arm_order":["a_Q16","a_Q32"]}
    boards=(b"dummy\n"*43)
    parts=[]
    for grid,t in ((16,x),(32,z)):
        label=f"a_Q{grid}"
        lines=[f"BEGIN {label} completed 2 2 4 43 2\n".encode(),boards,f"END {label}\n".encode()]
        for i,r in enumerate(t):
            vals=["R",label,i,len(r),*(v for kv in r.items() for v in kv)]
            lines.append((" ".join(map(str,vals))+"\n").encode())
        parts.extend(lines)
    raw=b"".join(parts)
    guard=parse_arm_stream(raw,fake)
    req(guard["a_Q16"]["tape"]==x and guard["a_Q32"]["tape"]==z,"native block unit")
    negatives=[
        lambda:decode_case(bb.replace(b"0.13000",b"0.1300"),m),
        lambda:decode_case(bb.replace(b"0.13000",b"1.13000"),m),
        lambda:decode_case(bb.replace(b"24000",b"24001"),m),
        lambda:parse_arm_stream(raw[:-2],fake),
        lambda:parse_arm_stream(raw.replace(b"0 12 1 20",b"0 13 1 19",1),fake),
        lambda:parse_arm_stream(raw.replace(b"END a_Q16",b"END a_Q32"),fake),
        lambda:clinical_trace([{0:16,1:16},{0:17,1:15}],m,32),
        lambda:native_counters(b"Q32_PORT a status=completed setup_clock=0 mix_clock=1 draw_clock=0\n",["a"]),
    ]
    passed=0
    for test in negatives:
        try: test()
        except (Reject,IndexError,ValueError): passed+=1
    req(passed==len(negatives),"synthetic guard allowed artificial violation")
    fake_rows=[]
    fake_result={}
    fake_cross={}
    for i,cid in enumerate(ORDER):
        fake_rows.append({"id":cid,"K":15,"T":24000,"D":50,
                          "106_capture_not_remeasured":{"cost":999},"prior_ideal_three_cost":[1,1]})
        fake_cross[cid]={"same_stock_before":1}
        for g in (16,32):
            fake_result[cid+f"_Q{g}"]={"status":"official+bfs+bits+exact-color-stock",
                "cost":100+i-g//16,"V":1000,"O":12000,"extra_pours":0,"material":0,
                "error":99+i-g//16,
                "diagnostic":{t:0 for t in ("mixed","pure_direct","direct_when_no_mixed_feasible",
                                           "direct_with_some_mixed_feasible","odd_visits")},
                "native_counts":{t:0 for t in ("setup_ticks","mix_ticks","draw_ticks","candidates","bound_values")}}
    r=summarizes({"case_rows":fake_rows},fake_result,fake_cross)
    req(r["summary"]["wins"]==9 and r["summary"]["largest_raw_gain_removed"]==8
        and r["summary"]["cross_state_sums"]=={"same_stock_before":9},"full denominator arithmetic")
    fake_result[ORDER[6]+"_Q32"]={"status":"unverified"}
    r=summarizes({"case_rows":fake_rows},fake_result,fake_cross)
    req(r["expected"]==9 and r["compared"]==8 and r["summary"] is None,"no favorable denominator trim")
    req(bool(SCORE.fullmatch(b"Score = 123\n")) and not SCORE.fullmatch(b"Score = 0\n")
        and not SCORE.fullmatch(b"Score = 123\nextra"),"official stdout contract")
    print(json.dumps({"mode":"artificial guards only","negative_rejections":passed,
           "artificial_complete_and_partial_aggregates":2,
           "native_processes":0,"official_processes":0,"real_input_reads":0},sort_keys=True))


def add_roots(p):
    p.add_argument("--fixed-run",type=Path,required=True)
    p.add_argument("--known-root",type=Path,required=True)
    p.add_argument("--port-stage",type=Path,required=True)
    p.add_argument("--evaluator",type=Path,required=True)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    a=p.add_subparsers(dest="phase",required=True)
    a.add_parser("unit")
    add_roots(a.add_parser("prepare"))
    b=a.add_parser("run")
    add_roots(b)
    b.add_argument("--seal",type=Path,required=True)
    b.add_argument("--dest",type=Path,required=True)
    b.add_argument("--approved-fixed-known9",action="store_true",required=True)
    a.add_parser("readback").add_argument("--dest",type=Path,required=True)
    b=p.parse_args()
    try:
        if b.phase=="unit": unit()
        elif b.phase=="prepare": sys.stdout.buffer.write(canonical(prepared(b)))
        elif b.phase=="run": return run_gate(b)
        else: return readback(b.dest)
        return 0
    except (Reject,ValueError,IndexError,KeyError,OSError,AssertionError) as x:
        print(f"fixed_known9 unresolved, do not retry/replace: {x}",file=sys.stderr)
        return 2


if __name__=="__main__":
    sys.exit(main())
