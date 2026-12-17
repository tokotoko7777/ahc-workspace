#!/usr/bin/env python3
"""Q20 selective four fixed diagnostic. prepare is metadata-only; run is separately gated."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import types
from math import isqrt

sys.dont_write_bytecode=True
TU="ae6e271b91541395446cfd75e1e4681b0d3b0ab200e7b7af0fc7f09d4e423937"
PREV="q20-known9-fixed.tXnbcfW9"
FOUR="q20-select4.IQ4yEFva"
HEAD="q20-four-headroom.gi7yZcRO"
PIN={
    PREV+"/q20_u_fixed_known9.py":"62201136cac86303e59cb3c5386f5bc737017b7d5ba5077764660bc72ae5322c",
    PREV+"/run/seal.json":"444951a5e78c129ebec03840b448d5d8ed2f4ae2ea1dd2140bdeebd74001bd57",
    PREV+"/run/execution.json":"22757950fff2add8bced18d188d7f6dd42c31349ad0065241d7e5d794631218a",
    PREV+"/run/summary.json":"9969b567fd5f691ca02ff736779af2ce7c47a800a7ba4ff6b89aceeb2da6c455",
    FOUR+"/native.stdout":"cb93485f481ffcc1e4f6d166d39508f3f93aa63c14a72ce3e6226b80ac8d941d",
    FOUR+"/q20_u_wrap4_ref.py":"c2ed913023bd20bcd17467b2fa8c1b6fed441d6e91fe48578d3b91b886c6c916",
    FOUR+"/verify_q20_four.py":"77ef6f5eb005cff0e82956515bf0ee1471437e1fdee9d7c75b48daed16f14ecb",
    HEAD+"/result.json":"bce7f5f212a946129607966e6365f62bf3906d16a3a081dd6770780c1c47c0dc",
}
IDS=tuple(f"K{k}-T1-D{d}" for k in range(3) for d in range(3))
ORDER=tuple((r,c) for i,r in enumerate(IDS) for c in ((64,256) if i%2==0 else (256,64)))
SHA=re.compile(r"[0-9a-f]{64}\Z")
WATCHDOG=12


def req(ok,msg):
    if not ok:
        raise RuntimeError(msg)


def enc(o):
    return (json.dumps(o,indent=2,sort_keys=True,allow_nan=False)+"\n").encode("ascii")


def sha(b):
    return hashlib.sha256(b).hexdigest()


def pin(p,h):
    b=p.read_bytes()
    req(sha(b)==h,("SHA mismatch",p.name,h))
    return b


def attach(p,h,name,patch=False):
    s=pin(p,h).decode()
    if patch:
        a="1<=n<=3 and\n            0<=d<=6 and 0<=e<=6"
        b="1<=n<=4 and\n            0<=d<=8 and 0<=e<=8"
        req(s.count(a)==1,"previous proof arity delimiter")
        s=s.replace(a,b)
    m=types.ModuleType(name);m.__file__=str(p)
    exec(compile(s,str(p),"exec"),m.__dict__)
    return m


def save(path,value):
    tmp=path.with_name("."+path.name+".tmp")
    tmp.write_bytes(enc(value))
    tmp.replace(path)


def fnv(s):
    u=14695981039346656037
    for c in s:
        u=((u^c)*1099511628211)&((1<<64)-1)
    return u


def prev_arm(w,row,use_body=False):
    r=w/PREV/"run"/row["id"]/"Q20"
    a=json.loads(pin(r/"arm.json",row["previous_arm_sha"]))
    z=pin(r/"color_numerators.json",a["color_proof_sha"])
    return a,json.loads(z),(pin(r/"output.txt",a["board_sha"]),pin(r/"diagnostic.stderr",a["diagnostic_sha"])) if use_body else None


def prepare(w):
    paths={s:pin(w/s,z) for s,z in PIN.items()}
    ref_paths=lambda s:json.loads(paths[PREV+"/run/"+s+".json"])
    original,steps,report=(ref_paths(r) for r in ("seal","execution","summary"))
    art=json.loads(paths[FOUR+"/native.stdout"])
    head=json.loads(paths[HEAD+"/result.json"])
    req(steps["summary_sha"]==PIN[PREV+"/run/summary.json"] and steps["status"]==report["status"]=="fixed_mechanism_only",
        "previous Q20 run incomplete")
    req(tuple(x["id"] for x in original["rows"])==IDS and tuple(x["id"] for x in report["rows"])==IDS,
        "not the complete previous identical nine")
    req(art["native_checked"] and art["nearest"]["queries"]==33 and len(art["pressure"]["pressure24"]["cross_at20"])==4 and
        art["pressure"]["pressure24"]["work"]["pending"]==14 and
        art["selection"]["one_over_actual_cap"]["status"]=="old_operation_cap", "prior native artificial proof")
    req(head["n"]==9 and head["optimistic_mechanism_diagnostic_not_a_candidate_run"],"previous headroom not a solver")
    bounds={r["eligible_cups_per_input"]:r for r in head["upper_headroom_by_fixed_cup_cap"]}
    req([bounds[k]["best_possible_cost_if_same_material"] for k in (0,64,128,256)]==
        [[612649]*2,[549496]*2,[496864]*2,[404114]*2],"different pre-analysis")
    out=[]
    for case,report_row in zip(original["rows"],report["rows"],strict=True):
        cid=case["id"]
        row={**case,"previous_arm_sha":steps["arm_sha"][cid+"_Q20"]}
        a,d,_=prev_arm(w,row)
        req(a["input_sha"]==case["input_sha"] and a["status"]=="complete" and a["judged"] and
            len(d)==case["H"]==1000 and all(type(z) is int and 0<=z<=12000000000000 for z in d)
            and 15<=case["K"]<=20 and 24000<=case["T"]<=64000, "previous baseline roof/census")
        req(a["absolute_cost"]==report_row["Q20"]["absolute_cost"] and
            a["absolute_cost"]==1+a["material"]+a["error"],"previous signed score")
        order=sorted((j for j,z in enumerate(d) if z>0),key=lambda j:(-d[j],j))
        out.append({**row,"old_absolute_cost":a["absolute_cost"],"color_proof_sha":a["color_proof_sha"],
                    "old_board_sha":a["board_sha"],"old_diag_sha":a["diagnostic_sha"],
                    "eligible_order":order[:256],"eligible_order_digest":sha(enc(order[:256]))})
    req(sum(r["old_absolute_cost"] for r in out)==612649 and
        sum(r["captured_106_not_current_105"] for r in out)==515043,"previous sums")
    return {"version":1,"purpose":"mechanism only; no adoption, timing or rank recomputation",
            "source_sha":TU,"frozen_previous":PIN,"rows":out,"run_order":[list(x) for x in ORDER],
            "candidate_local_supports_limit":32,"candidate_evaluation_caps":[64,256],
            "max_per_case":{"64":{"supports":2048,"lines":313344,"points":626688,"bound_polys":479232},
                            "256":{"supports":8192,"lines":1253376,"points":2506752,"bound_polys":1916928}},
            "schedule":"same ascending powers-of-two prefixes and final checked count, first minimum",
            "old106_reference_is_not_current105":515043,
            "headroom_ideal_if_same_material":[[k,bounds[k]["best_possible_cost_if_same_material"][0]]
                                               for k in (64,128,256)],
            "hold_neither_candidate_as_default":True,"clocks":False,"watchdog_seconds_only_resource_guard":WATCHDOG}


def recipe(a,K,arity):
    req(a and 1<=a[0]<=arity and len(a)==1+2*a[0],"four recipe arity")
    r=dict(zip(a[1::2],a[2::2],strict=True))
    req(len(r)==a[0] and sorted(r)==list(r) and sum(r.values())==20 and
        all(0<=k<K and 1<=w<=20 for k,w in r.items()),"four recipe values")
    return r


def used_cost(base,d,V,H,D):
    lo,hi=base.color_band(d);return [1+D*(V-H)+lo,1+D*(V-H)+hi]


def ready(w,old,r,raw,p):
    meta,d,(a,b)=prev_arm(w,r,True)
    h,_w,_c,_s,_loads,t=old.decode_proof(b,a,r,20)
    req(h==meta["header"],"signed old proof differs")
    K=r["K"]
    req([old.squared(p[:K],v,z["recipe"]) for v,z in zip(p[K:],t,strict=True)]==d,"signed old numerators conflict")
    return meta,d,a,[z["recipe"] for z in t]


def attempt_syntax(s,m):
    req(s.startswith("TRY4 "),"try row")
    return m.read_fields(s,"TRY4",("reason",))


def parse_case(native_out,raw_log,m,row,max_cups,old_meta,old_d,old_bytes,old_tape,color,targets,oracle):
    lines=raw_log.decode("ascii").splitlines(keepends=True)
    landmark=[i for i,x in enumerate(lines) if x.startswith("FOUR_FIXED ")]
    req(len(landmark)==1,"four marker duplicate")
    cut=landmark[0];pr=lines[cut:]
    hdr,work,cap,stop,loads,trace=m.decode_proof("".join(lines[:cut]).encode(),native_out,row,20)
    s=m.read_fields(pr[0],"FOUR_FIXED",("state",))
    req(s["requested"]==max_cups and not s["clock_probes"] and
        s["base_fnv"]==fnv(old_bytes) and s["final_fnv"]==fnv(native_out) and
        (s["base_V"],s["base_O"])==(old_meta["V"],old_meta["O"]), "identity of unchanged baseline")
    req(hdr["status"]=="complete" and s["state"]!="candidate_integrity_guard" and stop is None and
        work==old_meta["work"],"incomplete old or invalid internal candidate")
    K,H,T,D=(row[k] for k in ("K","H","T","D"))
    req([s["base_lo"],s["base_hi"]]==[old_meta["absolute_cost"]]*2,"old cost band and official differ")
    base_t=[]
    for j in range(H):
        b,i,*rr=pr[1+j].split()
        req((b,i)==("BASECUP4",str(j)),"baseline tape index")
        base_t.append(recipe(list(map(int,rr)),K,3))
    req(base_t==old_tape,"baseline tape or its tie resolution changed")
    n=s["searched"]
    req(n==min(max_cups,len(row["eligible_order"])),"wrong number of queries")
    props=[]
    for j in range(n):
        z,ix,k,d3,d4,c,q,l,a,v,*rr=pr[1+H+j].split()
        req((z,int(ix))==("PROBE4",j) and int(k)==row["eligible_order"][j],"changed frozen error order")
        k,d3,d4,c,q,l,a,v=map(int,(k,d3,d4,c,q,l,a,v))
        r=recipe(list(map(int,rr)),K,4)
        cat=oracle.local_catalogue(color,targets[k],(d3,tuple(base_t[k]),tuple(base_t[k].values())))
        req(d3==old_d[k]>0 and d4==m.squared(color,targets[k],r)<=d3 and
            (r==base_t[k] if d4==d3 else len(r)==4 and tuple(r) in cat) and
            q==c==len(cat)<=32 and 0<=l<=153*q and 0<=a<=2*l and 0<=v<=234*q, "four support/score/work")
        props.append({"index":k,"d3":d3,"d4":d4,"recipe":[list(z) for z in r.items()],
                      "supports":q,"lines":l,"points":a,"bound":v})
    req(sum(x["bound"] for x in props)==s["poly"],"recipient work totals")
    ladder=[]
    if n:
        j=1
        while j<n:
            ladder.append(j);j*=2
        ladder.append(n)
    attempt=[attempt_syntax(x,m) for x in pr[1+H+n:]]
    req(len(attempt)==s["rounds"] and [x["prefix"] for x in attempt]==ladder,"unfrozen replay ladder")
    tape=list(base_t);d=list(old_d);changes=seen=cursor=0
    finalized=[]
    best=(old_meta["absolute_cost"],0,0,base_t,old_d,None)
    for p,a in zip(ladder,attempt,strict=True):
        for trial in props[cursor:p]:
            if trial["d4"]<trial["d3"]:
                i=trial["index"];tape[i]=dict(trial["recipe"]);d[i]=trial["d4"]
                changes+=1
        cursor=p
        req(a["changes"]==changes,"nonprefix changes")
        if seen==changes:
            req(a["reason"]==("duplicate" if changes else "empty") and a["exact_O"]==-1,"duplicate replay")
            continue
        seen=changes
        f,_=oracle.pace(tape,K,27)
        checks={"V":f["V"],"M":f.get("M",0),"F":f.get("F",0),"B":f.get("B",0),
                "E":f.get("E",0),"peak":f.get("peak",0),"pending":f.get("pending",0),"reuse":f.get("reload",0),
                "left":f.get("left",0),"split":f.get("split",0),"release":f.get("release",0)}
        checks["lower"]=H+f["V"]+checks["left"]+checks["split"]+checks["release"]
        checks["upper"]=f["safe_O"]
        cost=used_cost(m,d,f["V"],H,D)
        req(all(a[k]==v for k,v in checks.items()) and [a["cost_lo"],a["cost_hi"]]==cost,
            "independent operation interval and original material differ")
        why=a["reason"]
        if a["lower"]>T:
            req(why=="coarse_over_T" and a["exact_O"]==-1,"coarse guard")
        elif cost[0]!=cost[1]:
            req(why=="ambiguous_round" and a["exact_O"]==-1,"ambiguous rounding")
        elif cost[0]>=old_meta["absolute_cost"]:
            req(why=="not_strict" and a["exact_O"]==-1,"would not strictly beat old")
        elif why=="exact_over_T":
            req(a["lower"]<=T<a["upper"] and a["cap_O"]==T and a["cap_H"]<H and a["exact_O"]==-1 and
                sum(a[k] for k in ("cap_H","cap_V","cap_left","cap_split","cap_release","cap_reset"))==T and
                ((a["cap_opcode"]==4 and 0<=a["cap_wall"]<=3) or
                 (a["cap_opcode"] in (1,2) and a["cap_wall"]==-1)), "actual deadline/wall at cap")
        else:
            req(why=="exact_complete" and a["exact_O"]==a["lower"]+a["reset"]<=min(a["upper"],T) and
                0<=a["reset"]<=3*a["reuse"] and a["cap_O"]==-1, "expected fully legal native candidate")
            finalized.append(p)
            if cost[0]<best[0]:
                best=(cost[0],p,changes,list(tape),list(d),a)
    val,prefix,chg,st,ds,a=best
    req([z["recipe"] for z in trace]==st and (s["prefix"],s["changes"])==(prefix,chg) and
        [s["final_lo"],s["final_hi"]]==[val]*2,"chosen tape not the minimum legal strict prefix")
    if not prefix:
        req(native_out==old_bytes and val==old_meta["absolute_cost"] and
            s["state"] in ("retained","no_strict_colour"),"byte-exact old fallback")
    else:
        req(s["state"]=="selected" and a["board_fnv"]==fnv(native_out) and a["exact_O"]==hdr["O"] and
            (a["V"],a["left"],a["split"],a["release"],a["reset"])==
            tuple(hdr[k] for k in ("V","left","split","release","reset")),"selected exact wall ledger")
    return hdr,trace,loads,s,props,attempt,ds,finalized


def determine(binary,run_path,vis,raw,points,row,prior,caps,tools):
    native,ref,exact,bfs,bit,oracle,util=tools
    q=run_path;out=q/"output.txt";stderr=q/"diagnostic.stderr"
    item={"id":row["id"],"cap_eligible":caps,"input_sha":row["input_sha"],"status":"unresolved",
          "old_absolute_cost":row["old_absolute_cost"],"archived_106_reference":row["captured_106_not_current_105"]}
    try:
        cp=subprocess.run([str(binary),"--max-cups",str(caps)],input=raw,capture_output=True,timeout=WATCHDOG)
    except subprocess.TimeoutExpired as e:
        out.write_bytes(e.stdout or b"");stderr.write_bytes(e.stderr or b"")
        return {**item,"first_resource":"solver_external_watchdog"}
    except OSError as exc:
        return {**item,"first_resource":"solver_launch","error":str(exc)}
    out.write_bytes(cp.stdout);stderr.write_bytes(cp.stderr)
    item.update(board_sha=sha(cp.stdout),diag_sha=sha(cp.stderr))
    if cp.returncode:
        return {**item,"first_resource":"solver_nonzero","returncode":cp.returncode}
    try:
        K=row["K"];pal,tgt=points[:K],points[K:]
        h,tr,loads,s,props,ats,d,finished=parse_case(cp.stdout,cp.stderr,ref,row,caps,*prior,pal,tgt,oracle)
        x=exact(cp.stdout,tr,loads,K).run()
        mat=native.check_material(x,tr,K)
        req(x.pours==h["V"] and sum(a["V"] for a in mat.values())==h["V"] and
            sum(a["remaining_units"] for a in mat.values())==h["end"] and
            len(x.cross_record)==h["wraps"] and h["max_slots"]<=K+4 and h["O"]<=h["bound"]<=30060,
            "independent graph or original pigment")
        cnt,_=oracle.pace([z["recipe"] for z in tr],K,27)
        slots=(h["V"],h["wraps"],h["retired"],h["max_slots"],h["left"],h["split"],h["release"],h["reused_slots"])
        req(slots==tuple(cnt.get(j,0) for j in ("V","B","E","peak","left","split","release","reload")) and
            max((z["deliver"]-z["attach"] for z in tr if z["attach"] is not None),default=0)==cnt.get("pending",0),
            "independent primitive wall and pending")
        r1,r2=bfs(raw,cp.stdout),bit(raw,cp.stdout)
        req(r1[:7]==r2[:7] and r1[1:3]==(h["V"],h["O"]) and r1[6]==r2[6]==0 and
            all(abs(z[7])<1e-9 and abs(z[8]*20-h["end"])<1e-6 for z in (r1,r2)) and
            abs(r1[9]-r2[9])<1e-8,"old independent score/material replay")
        req([r1[0],r2[0]]==[s["final_lo"],s["final_hi"]],
            "raw independent score vs exact integer round")
    except Exception as exc:
        return {**item,"first_resource":"independent_validation","error":str(exc)}
    try:
        official=util.official_once(vis,q.parent/"input.txt",out,q)
        req(official["cost"]==s["final_lo"]==r1[0],"official integer score disagreed")
    except Exception as exc:
        return {**item,"first_resource":"official_guard_or_rejection","error":str(exc)}
    props_sha=sha(enc(props));base_prefix=sha(enc(props[:64]));ds_sha=sha(enc(d))
    (q/"proposals.json").write_bytes(enc(props))
    (q/"color_numerators.json").write_bytes(enc(d))
    return {**item,"status":"complete","first_resource":None,"official":official,
            "BFS":dict(zip(native.EVAL_KEYS,r1,strict=True)),"bit":dict(zip(native.EVAL_KEYS,r2,strict=True)),
            "score":official["cost"],"material":row["D"]*(h["V"]-h["H"]),
            "error":official["cost"]-1-row["D"]*(h["V"]-h["H"]),
            "header":h,"selection":s,"material_ledger":mat,"O_forecast":cnt,
            "proof_sha":{"proposals":props_sha,"common_64":base_prefix,"color":ds_sha},
            "attempts":ats,"legal_exact_prefixes":finished,"fallback_is_original_bytes":not s["prefix"]}


def summarize(roster,arms,props_by_arm):
    rows=[]
    for r in roster:
        cid=r["id"];a=arms[cid,64];b=arms[cid,256]
        row={"id":cid,"Q20_3":r["old_absolute_cost"],"old106_reference":r["captured_106_not_current_105"],
             "cap64":a["status"],"cap256":b["status"]}
        if a["status"]==b["status"]=="complete":
            pa,pb=(props_by_arm[cid,k] for k in (64,256))
            c1,c2=a["proof_sha"]["common_64"],b["proof_sha"]["common_64"]
            if pa!=pb[:len(pa)] or c1!=c2 or a["attempts"]!=b["attempts"][:len(a["attempts"])]:
                row["status"]="anomaly_common_prefix";rows.append(row);continue
            if b["score"]>a["score"] or a["score"]>r["old_absolute_cost"]:
                row["status"]="anomaly_nonnested_score";rows.append(row);continue
            row.update(status="paired_complete",raw_cost_64=a["score"],raw_cost_256=b["score"],
                       material_64=a["material"],material_256=b["material"],error_64=a["error"],error_256=b["error"],
                       actual_O_64=a["header"]["O"],actual_O_256=b["header"]["O"],common_prefix_sha=c1,
                       changes_64=a["selection"]["changes"],changes_256=b["selection"]["changes"],
                       wall_64={k:a["header"][k] for k in ("left","split","release","reset")},
                       wall_256={k:b["header"][k] for k in ("left","split","release","reset")})
        else:
            row.update(status="unresolved",first_resource_64=a["first_resource"],first_resource_256=b["first_resource"])
        rows.append(row)
    complete=all(r["status"]=="paired_complete" for r in rows)
    totals=None
    if complete:
        totals={k:sum(r[k] for r in rows) for k in ("Q20_3","old106_reference","raw_cost_64","raw_cost_256",
                            "material_64","material_256","error_64","error_256","actual_O_64","actual_O_256")}
        totals["256_WTL_vs_64"]=[sum((r["raw_cost_256"]>r["raw_cost_64"])-(r["raw_cost_256"]<r["raw_cost_64"])==i
                                      for r in rows) for i in (-1,0,1)]
    return {"status":"fixed_mechanism_only" if complete else "unresolved_no_replacement",
            "rows":rows,"totals":totals,"rank_adoption_timing_tested":False,"required_pairs":9,
            "paired":sum(x["status"]=="paired_complete" for x in rows),
            "status_counts":dict(Counter(r["status"] for r in rows))}


def run(a):
    w=a.workspace.resolve(strict=True)
    m=attach(w/(PREV+"/q20_u_fixed_known9.py"),PIN[PREV+"/q20_u_fixed_known9.py"],"prior")
    m.lock()
    s=prepare(w)
    b=enc(s)
    req(pin(a.seal,a.seal_sha)==b and SHA.fullmatch(a.seal_sha),"sealed cohort changed")
    pin(a.source,TU);exe=a.binary.resolve(strict=True);pin(exe,a.binary_sha)
    ref=attach(w/(PREV+"/q20_u_fixed_known9.py"),PIN[PREV+"/q20_u_fixed_known9.py"],"prior_recipes_extended",True)
    u=attach(w/(FOUR+"/verify_q20_four.py"),PIN[FOUR+"/verify_q20_four.py"],"independent_dry")
    exact=attach(w/(FOUR+"/q20_u_wrap4_ref.py"),PIN[FOUR+"/q20_u_wrap4_ref.py"],"independent_real_lots").Exact
    R=m.roots(a)
    f=lambda guide,name,t:attach(R[guide]/name,m.LOCKED_V[guide][name],t)
    util=f("no_wrap","q32_u_known9.py","io_util")
    bfs=f("judge","src/replay.py","old_bfs").replay
    bit=f("judge","src/replay_bits.py","old_bit").replay_bits
    vis=R["judge"]/"bin/official-vis";pin(vis,m.LOCKED_V["judge"]["bin/official-vis"])
    a.dest.mkdir();q=a.dest.resolve(strict=True);(q/"seal.json").write_bytes(b)
    ex={"status":"preflight","source_sha":TU,"seal_sha":sha(b),"binary_sha":a.binary_sha,"hashes":{}}
    save(q/"execution.json",ex)
    data={}
    try:
        for row in s["rows"]:
            v=R["pilot"]/row["input_file"]
            req(not v.is_symlink() and v.resolve().is_relative_to((R["pilot"]/"frozen"/"cases").resolve()),"escape original inputs")
            raw=pin(v,row["input_sha"]);p=util.decode_case(raw,row)
            prev=ready(w,m,row,raw,p)
            z=q/row["id"];z.mkdir();(z/"input.txt").write_bytes(raw)
            data[row["id"]]=raw,p,prev,row
    except Exception as err:
        ex.update(status="unresolved_preflight",error=str(err));save(q/"execution.json",ex);return 2
    arms={};p_by={}
    ex["status"]="running"
    for cid,g in ORDER:
        raw,p,prev,row=data[cid];z=q/cid/f"cap{g}";z.mkdir()
        ex["at_arm"]=[cid,g];save(q/"execution.json",ex)
        item=determine(exe,z,vis,raw,p,row,prev,g,(m,ref,exact,bfs,bit,u,util))
        arms[cid,g]=item
        save(z/"result.json",item)
        ex["hashes"][f"{cid}:{g}"]=sha(enc(item))
        if item["status"]=="complete":
            p_by[cid,g]=json.loads(pin(z/"proposals.json",item["proof_sha"]["proposals"]))
        save(q/"execution.json",ex)
    summary=summarize(s["rows"],arms,p_by)
    save(q/"summary.json",summary)
    ex.update(status=summary["status"],at_arm=None,summary_sha=sha(enc(summary)))
    save(q/"execution.json",ex)
    print(json.dumps(ex,sort_keys=True))
    return 0 if summary["status"]=="fixed_mechanism_only" else 2


def readback(dest):
    ex=json.loads((dest/"execution.json").read_bytes())
    s=json.loads(pin(dest/"seal.json",ex["seal_sha"]))
    summary=json.loads(pin(dest/"summary.json",ex["summary_sha"]))
    req(s["source_sha"]==ex["source_sha"]==TU and s["run_order"]==[list(x) for x in ORDER] and ex["at_arm"] is None,
        "archived complete roster")
    aa={};pp={}
    for cid,g in ORDER:
        z=dest/cid/f"cap{g}"
        a=json.loads(pin(z/"result.json",ex["hashes"][f"{cid}:{g}"]))
        aa[cid,g]=a
        if "board_sha" in a:
            pin(z/"output.txt",a["board_sha"]);pin(z/"diagnostic.stderr",a["diag_sha"])
        if a["status"]=="complete":
            pp[cid,g]=json.loads(pin(z/"proposals.json",a["proof_sha"]["proposals"]))
            pin(z/"color_numerators.json",a["proof_sha"]["color"])
            rec=pin(z/"official.stdout",a["official"]["stdout_sha"])
            req(int(re.fullmatch(rb"Score = ([0-9]+)\s*",rec)[1])==a["score"],"archived official score")
            req(not pin(z/"official.stderr",a["official"]["stderr_sha"]),"archived official stderr")
    req(summarize(s["rows"],aa,pp)==summary,"archived nested reproduction")
    print(json.dumps({"official_processes":0,"native_processes":0,"paired":summary["paired"],
                      "status":summary["status"],"all_same_digest":True},sort_keys=True))


def main():
    ap=argparse.ArgumentParser()
    sub=ap.add_subparsers(dest="cmd",required=True)
    p=sub.add_parser("prepare");p.add_argument("--workspace",type=Path,required=True)
    q=sub.add_parser("run")
    for k in ("workspace","source","binary","seal","dest"):
        q.add_argument("--"+k,type=Path,required=True)
    for k in ("binary-sha","seal-sha"):
        q.add_argument("--"+k,required=True)
    q.add_argument("--approved-known9-four-fixed",action="store_true",required=True)
    o=sub.add_parser("readback");o.add_argument("--dest",type=Path,required=True)
    a=ap.parse_args()
    if a.cmd=="prepare":
        sys.stdout.buffer.write(enc(prepare(a.workspace.resolve(strict=True))));return 0
    if a.cmd=="run":
        return run(a)
    readback(a.dest);return 0


if __name__=="__main__":
    raise SystemExit(main())
