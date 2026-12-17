#!/usr/bin/env python3
"""AHC048 Q20 wide ceiling diagnostic. prepare reads signed metadata, not case bodies."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import sys
import types

sys.dont_write_bytecode=True
TU="085faa5f13f8b36f4fccd93143eeeaab2c23da879883cb670e5082a65e604901"
ANCHOR="q20-four-known9.KNWDv7el"
RUN=ANCHOR+"/run-fixed-known9"
PIN={
    ANCHOR+"/q20_four_fixed.cpp":"ae6e271b91541395446cfd75e1e4681b0d3b0ab200e7b7af0fc7f09d4e423937",
    ANCHOR+"/q20_four_fixed":"825207490b40cd042e33328510d5b4bf1dcc2a81d1d2736d7f4a488dd8e9c619",
    ANCHOR+"/q20_four_fixed_known9.py":"3df3f9342c74e7ef9b31e8be4e69a5fe0149c53ad61c902b8a4a8213cc5eae4e",
    ANCHOR+"/artificial-smoke.json":"7975798112a19fd5d8af73d9155306fcf14c45f8ddff1e0dec150e547e9a08cc",
    ANCHOR+"/readback.stdout":"2404e30ba93aedc3f70a74aaec038f6fd18c9e76325288923c4f0990c922af22",
    RUN+"/execution.json":"467091db3fad9ac210708058e62567ef943264b1af9eda145a2dc517fe679478",
    RUN+"/summary.json":"ec82f4c8445bf9360a50eb1da1377eb8d834062b8667ff142a5048e127d51926",
    RUN+"/seal.json":"61bf4ef0c34cbb9202cc8de9f3a976ce8ea1685d5a075fd64723289a7c527c9d",
}
IDS=tuple(f"K{k}-T1-D{d}" for k in range(3) for d in range(3))
ORDER=tuple((r,b) for i,r in enumerate(IDS) for b in ((512,1000) if i%2==0 else (1000,512)))
HEX=re.compile(r"[a-f0-9]{64}\Z")
WALL=("left","split","release","reset")
PHASES=(256,512,1000)


def req(v,s):
    if not v:
        raise RuntimeError(s)


def enc(x):
    return (json.dumps(x,indent=2,sort_keys=True,allow_nan=False)+"\n").encode("ascii")


def sha(x):
    return hashlib.sha256(x).hexdigest()


def pin(p,h):
    a=p.read_bytes()
    req(sha(a)==h,("SHA",p.name,h))
    return a


def load_old(w):
    p=w/ANCHOR/"q20_four_fixed_known9.py"
    m=types.ModuleType("q20_four_fixed_archive")
    m.__file__=str(p)
    exec(compile(pin(p,PIN[ANCHOR+"/q20_four_fixed_known9.py"]),str(p),"exec"),m.__dict__)
    return m


def save(p,obj):
    q0=p.with_name("."+p.name+".tmp")
    q0.write_bytes(enc(obj));q0.replace(p)


def limits(n):
    return {"cups_at_most":n,"support_sets":32*n,"integer_lines":32*153*n,
            "distance_points":64*153*n,"bound_polys":32*234*n}


def metrics(a):
    h=a["header"]
    return {"score":a["score"],"material":a["material"],"error":a["error"],"V":h["V"],"O":h["O"],
            "T":h["T"],"headroom":h["T"]-h["O"],"wraps":h["wraps"],"max_slots":h["max_slots"],
            "pending":a["O_forecast"].get("pending",0),"left":h["left"],"split":h["split"],
            "release":h["release"],"reset":h["reset"],"searched":a["selection"]["searched"],
            "chosen_prefix":a["selection"]["prefix"],"changed":a["selection"]["changes"]}


def prior(w,row,with_props=False):
    p=w/RUN/row["id"]/"cap256"
    a=json.loads(pin(p/"result.json",row["signed_256_arm"]))
    # Proposal/recipe bodies are deliberately not read by static prepare.
    b=json.loads(pin(p/"proposals.json",a["proof_sha"]["proposals"])) if with_props else None
    return a,b


def prepare(w):
    x={name:pin(w/name,h) for name,h in PIN.items()}
    s=json.loads(x[RUN+"/seal.json"])
    e=json.loads(x[RUN+"/execution.json"])
    q=json.loads(x[RUN+"/summary.json"])
    v=json.loads(x[ANCHOR+"/readback.stdout"])
    req(e["source_sha"]==s["source_sha"]==PIN[ANCHOR+"/q20_four_fixed.cpp"] and
        e["binary_sha"]==PIN[ANCHOR+"/q20_four_fixed"] and e["seal_sha"]==PIN[RUN+"/seal.json"] and
        e["summary_sha"]==PIN[RUN+"/summary.json"],"previous build/seal digest")
    req(e["status"]==q["status"]==v["status"]=="fixed_mechanism_only" and v["all_same_digest"] and
        q["paired"]==v["paired"]==9 and e["at_arm"] is None and len(e["hashes"])==18,
        "prior fixed nine incomplete")
    req(tuple(z["id"] for z in s["rows"])==tuple(z["id"] for z in q["rows"])==IDS,"full archive roster")
    t=q["totals"]
    req([t[k] for k in ("Q20_3","raw_cost_64","raw_cost_256","old106_reference","material_256","error_256","actual_O_256")]==
        [612649,586996,546127,515043,70166,475952,155257],"archive summary changed")
    rows=[]
    for r,qr in zip(s["rows"],q["rows"],strict=True):
        new={**r,"signed_256_arm":e["hashes"][r["id"]+":256"]}
        a,_none=prior(w,new)
        m=metrics(a)
        req(a["status"]=="complete" and a["first_resource"] is None and a["id"]==r["id"] and
            a["input_sha"]==r["input_sha"] and a["cap_eligible"]==a["selection"]["requested"]==m["searched"]==256
            and qr["status"]=="paired_complete" and qr["raw_cost_256"]==m["score"]==
            a["official"]["cost"]==1+m["material"]+m["error"],"invalid archive result")
        req(m["O"]==qr["actual_O_256"] and m["T"]==r["T"] and m["headroom"]>0 and
            len(r["eligible_order"])==256 and sha(enc(r["eligible_order"]))==r["eligible_order_digest"],
            "archive order or headroom differs")
        rows.append({**new,"archive_256":m,"proposal_256_sha":a["proof_sha"]["proposals"],
                     "board_256_sha":a["board_sha"],"archive_256_clock_probes":a["selection"]["clock_probes"]})
    req(sum(z["archive_256"]["score"] for z in rows)==546127 and
        sum(z["archive_256"]["O"] for z in rows)==155257 and all(z["archive_256_clock_probes"]==0 for z in rows),
        "archive score/O/clock debt")
    return {"version":1,"source_sha":TU,"bytes_changed":"only three CLI cap-limit strings in prior source",
            "archived_pins":PIN,"archived_256_total":546127,"older_106_reference_not_105":515043,
            "rows":rows,"launch_order":[list(z) for z in ORDER],"caps":[512,1000],
            "candidate_order":"all positive signed Q20_3 numerators, larger first then lower index; zero never improves",
            "extended_order_before_any_solver":"reconstruct from already pinned base color_proof_sha, freeze digests",
            "same_catalogue_per_cup_max":32,"ladder":"unchanged ascending powers and final actually searched count",
            "work_bounds":{str(a):limits(a) for a in PHASES},
            "fresh_window_bounds":{"257_to_512":limits(256),"513_to_1000":limits(488)},
            "watchdog_per_solver_seconds":12,"formal_or_speed_or_adoption":False}


def window(p,a,b):
    xs=p[a:b]
    out={k:sum(x[k] for x in xs) for k in ("supports","lines","points","bound")}
    return {**out,"queried":len(xs),"strict_color":sum(z["d4"]<z["d3"] for z in xs),
            "proposal_digest":sha(enc(xs))}


def compare_set(a,b,pa,pb):
    # b is a superset on exactly the same fixed former package.
    if a["status"]!="complete" or b["status"]!="complete":
        return "incomplete"
    n=len(pa)
    if len(pb)<n or sha(enc(pa))!=a["proof_sha"]["proposals"] or sha(enc(pb))!=b["proof_sha"]["proposals"] or \
            sha(enc(pb[:n]))!=a["proof_sha"]["proposals"]:
        return "anomaly_common_proposals"
    if b["attempts"][:len(a["attempts"])]!=a["attempts"]:
        return "anomaly_common_wall_prefix"
    if b["score"]>a["score"]:
        return "anomaly_nonnested_cost"
    if b["score"]==a["score"] and b["board_sha"]!=a["board_sha"]:
        return "anomaly_equal_cost_rewrote_tape"
    return "valid"


def summarize(s,archive,past,arms,pp):
    rows=[]
    for r in s["rows"]:
        cid=r["id"]
        a,pa=archive[cid],past[cid]
        b,c=arms[cid,512],arms[cid,1000]
        pb,pc=pp.get((cid,512),[]),pp.get((cid,1000),[])
        ab,ac,bc=compare_set(a,b,pa,pb),compare_set(a,c,pa,pc),compare_set(b,c,pb,pc)
        checks={"256_512":ab,"256_1000":ac,"512_1000":bc}
        state="paired_complete" if set(checks.values())=={"valid"} else (
            "anomaly" if any(x.startswith("anomaly") for x in checks.values()) else "unresolved"
        )
        row={"id":cid,"state":state,"T":r["T"],"K":r["K"],"D":r["D"],
             "prefix_checks":checks,"cap256":metrics(a),"old_106_reference":r["captured_106_not_current_105"],
             "previous_256_proposals_sha":sha(enc(pa)),
             "window_1_256":window(pa,0,256)}
        for cap,z,ps in ((512,b,pb),(1000,c,pc)):
            row[f"state_{cap}"]=z["status"];row[f"first_resource_{cap}"]=z["first_resource"]
            if z["status"]=="complete":
                mm=metrics(z)
                row[f"cap{cap}"]=mm
                row[f"delta_from_256_{cap}"]={k:mm[k]-row["cap256"][k] for k in
                                             ("score","material","error","O","headroom",*WALL)}
                row[f"work_new_257_512_in_{cap}"]=window(ps,256,512)
                if cap==1000:
                    row["work_new_513_1000"]=window(ps,512,1000)
                row[f"cited_cuts_{cap}"]=dict(Counter(x["reason"] for x in z["attempts"]))
        rows.append(row)
    complete=all(r["state"]=="paired_complete" for r in rows)
    agg=None
    if complete:
        agg={}
        for k in PHASES:
            z=[r[f"cap{k}"] for r in rows]
            sums={m:sum(a[m] for a in z) for m in ("score","material","error","V","O","headroom",*WALL,"searched","changed")}
            sums["min_per_case_headroom"]=min(a["headroom"] for a in z)
            agg[str(k)]=sums
        for now,old in ((512,256),(1000,256),(1000,512)):
            zz=[r[f"cap{now}"]["score"]-r[f"cap{old}"]["score"] for r in rows]
            agg[f"{now}_vs_{old}_W_T_L"]=[sum((x>0)-(x<0)==k for x in zz) for k in (-1,0,1)]
        agg["older_106_absolute_reference_not_rerun"]=sum(r["old_106_reference"] for r in rows)
    return {"status":"fixed_mechanism_only" if complete else "incomplete_or_anomaly_no_replacement",
            "required_pairs":9,"paired":sum(r["state"]=="paired_complete" for r in rows),
            "rows":rows,"totals":agg,"status_counts":dict(Counter(r["state"] for r in rows)),
            "current105_updated":False,"speed_or_rank_or_adoption_tested":False}


def run(a):
    w=a.workspace.resolve(strict=True)
    o=load_old(w)
    native=o.attach(w/(o.PREV+"/q20_u_fixed_known9.py"),o.PIN[o.PREV+"/q20_u_fixed_known9.py"],"q20_old")
    native.lock()
    s=prepare(w);sealed=enc(s)
    req(HEX.fullmatch(a.seal_sha) and pin(a.seal,a.seal_sha)==sealed,"metadata-only seal differs")
    pin(a.source,TU);exe=a.binary.resolve(strict=True);pin(exe,a.binary_sha)
    refs=native.roots(a)
    ref=o.attach(w/(o.PREV+"/q20_u_fixed_known9.py"),o.PIN[o.PREV+"/q20_u_fixed_known9.py"],"prior_extended",True)
    oracle=o.attach(w/(o.FOUR+"/verify_q20_four.py"),o.PIN[o.FOUR+"/verify_q20_four.py"],"prior_dry")
    exact=o.attach(w/(o.FOUR+"/q20_u_wrap4_ref.py"),o.PIN[o.FOUR+"/q20_u_wrap4_ref.py"],"prior_actual_lots").Exact
    f=lambda d,n,m:o.attach(refs[d]/n,native.LOCKED_V[d][n],m)
    bfs=f("judge","src/replay.py","prior_BFS").replay
    bit=f("judge","src/replay_bits.py","prior_bits").replay_bits
    util=f("no_wrap","q32_u_known9.py","prior_io")
    vis=refs["judge"]/"bin/official-vis";pin(vis,native.LOCKED_V["judge"]["bin/official-vis"])
    a.dest.mkdir();out=a.dest.resolve(strict=True);(out/"seal.json").write_bytes(sealed)
    info={"status":"metadata_verified","source_sha":TU,"binary_sha":a.binary_sha,"seal_sha":a.seal_sha,
          "archive_record":{},"arm_sha":{}}
    save(out/"execution.json",info)
    records={};old_arms={};past={};live={};pp={};orders={}
    try:
        for row in s["rows"]:
            cid=row["id"]
            x,y=prior(w,row,True)
            req(sha(enc(y))==row["proposal_256_sha"] and len(y)==256,"archived 256 candidate digest")
            old_arms[cid]=x;past[cid]=y
            # Write standalone attested 256 evidence, without its output or official log.
            dest=out/cid;dest.mkdir()
            (dest/"archive256-result.json").write_bytes(enc(x))
            (dest/"archive256-proposals.json").write_bytes(enc(y))
            info["archive_record"][cid]={"result":row["signed_256_arm"],"proposals":row["proposal_256_sha"]}
            leaf=refs["pilot"]/row["input_file"]
            req(not leaf.is_symlink() and leaf.resolve().is_relative_to((refs["pilot"]/"frozen"/"cases").resolve()),
                "pilot input path")
            raw=pin(leaf,row["input_sha"]);points=util.decode_case(raw,row)
            old_ready=o.ready(w,native,row,raw,points)
            ds=old_ready[1]
            order=sorted((i for i,v in enumerate(ds) if v>0),key=lambda i:(-ds[i],i))[:1000]
            req(row["eligible_order"]==order[:256] and [v["index"] for v in y]==order[:256] and
                sha(enc(ds))==row["color_proof_sha"],"extended order has changed known prefix or source numerators")
            longrow={**row,"eligible_order":order}
            orders[cid]={"src_color_sha":row["color_proof_sha"],"ordered_targets":order,"order_sha":sha(enc(order)),
                         "head_256_sha":sha(enc(order[:256])),"head_512_sha":sha(enc(order[:512]))}
            (dest/"input.txt").write_bytes(raw)
            records[cid]=(raw,points,old_ready,longrow)
    except Exception as err:
        info.update(status="unresolved_before_any_new_solver",error=str(err));save(out/"execution.json",info)
        return 2
    save(out/"sealed_extended_order.json",orders)
    info.update(status="running",extended_order_sha=sha(enc(orders)))
    for cid,g in ORDER:
        raw,p,old_ready,r=records[cid]
        q=out/cid/f"cap{g}";q.mkdir()
        info["at_arm"]=[cid,g];save(out/"execution.json",info)
        arm=o.determine(exe,q,vis,raw,p,r,old_ready,g,(native,ref,exact,bfs,bit,oracle,util))
        live[cid,g]=arm
        save(q/"result.json",arm)
        info["arm_sha"][f"{cid}:{g}"]=sha(enc(arm))
        if arm["status"]=="complete":
            pp[cid,g]=json.loads(pin(q/"proposals.json",arm["proof_sha"]["proposals"]))
        save(out/"execution.json",info)
    digest=summarize(s,old_arms,past,live,pp)
    save(out/"summary.json",digest)
    info.update(status=digest["status"],summary_sha=sha(enc(digest)),at_arm=None)
    save(out/"execution.json",info)
    print(json.dumps(info,sort_keys=True))
    return 0 if digest["status"]=="fixed_mechanism_only" else 2


def readback(dest):
    e=json.loads((dest/"execution.json").read_bytes())
    s=json.loads(pin(dest/"seal.json",e["seal_sha"]))
    z=json.loads(pin(dest/"summary.json",e["summary_sha"]))
    ods=json.loads(pin(dest/"sealed_extended_order.json",e["extended_order_sha"]))
    req(e["source_sha"]==s["source_sha"]==TU and e["at_arm"] is None and
        s["launch_order"]==[list(z) for z in ORDER],"not the complete declared runs")
    prev={};pa={};arms={};pp={}
    for r in s["rows"]:
        cid=r["id"];q=dest/cid
        prev[cid]=json.loads(pin(q/"archive256-result.json",r["signed_256_arm"]))
        pa[cid]=json.loads(pin(q/"archive256-proposals.json",r["proposal_256_sha"]))
        req(e["archive_record"][cid]=={"result":r["signed_256_arm"],"proposals":r["proposal_256_sha"]} and
            ods[cid]["head_256_sha"]==r["eligible_order_digest"] and
            sha(enc(ods[cid]["ordered_targets"]))==ods[cid]["order_sha"],"archive digest")
    for cid,g in ORDER:
        q=dest/cid/f"cap{g}"
        a=json.loads(pin(q/"result.json",e["arm_sha"][f"{cid}:{g}"]))
        arms[cid,g]=a
        if "board_sha" in a:
            pin(q/"output.txt",a["board_sha"]);pin(q/"diagnostic.stderr",a["diag_sha"])
        if a["status"]=="complete":
            pp[cid,g]=json.loads(pin(q/"proposals.json",a["proof_sha"]["proposals"]))
            pin(q/"color_numerators.json",a["proof_sha"]["color"])
            h=pin(q/"official.stdout",a["official"]["stdout_sha"])
            req(int(re.fullmatch(rb"Score = ([0-9]+)\s*",h)[1])==a["score"] and
                not pin(q/"official.stderr",a["official"]["stderr_sha"]),"archived new official score")
    req(summarize(s,prev,pa,arms,pp)==z,"archived compare not reproduced")
    print(json.dumps({"summary_sha":e["summary_sha"],"status":z["status"],"pairs":z["paired"],
                      "new_native_processes":0,"new_official_processes":0},sort_keys=True))


def main():
    ap=argparse.ArgumentParser()
    sub=ap.add_subparsers(dest="cmd",required=True)
    p=sub.add_parser("prepare");p.add_argument("--workspace",type=Path,required=True)
    q=sub.add_parser("run")
    for k in ("workspace","source","binary","seal","dest"):
        q.add_argument("--"+k,type=Path,required=True)
    for k in ("binary-sha","seal-sha"):
        q.add_argument("--"+k,required=True)
    q.add_argument("--approved-known9-wide-fixed",action="store_true",required=True)
    o=sub.add_parser("readback");o.add_argument("--dest",type=Path,required=True)
    a=ap.parse_args()
    if a.cmd=="prepare":
        sys.stdout.buffer.write(enc(prepare(a.workspace.resolve(strict=True))));return 0
    if a.cmd=="run":
        return run(a)
    readback(a.dest);return 0


if __name__=="__main__":
    raise SystemExit(main())
