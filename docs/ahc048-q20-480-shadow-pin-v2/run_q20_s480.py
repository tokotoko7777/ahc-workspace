#!/usr/bin/env python3
"""Preregistered artificial-only runner. Real-clock probe requires a separate opt-in."""
import argparse
import fcntl
import hashlib
import json
import os
from pathlib import Path
import subprocess

OLD_SHA="b15b33feca07facafa0820597b9e87c279231694fd9e1fbae495be9d76cfee83"
ORDER=(
 ("mono15",1762595,18,"LU"),("space15",1792684,18,"UL"),("cluster15",1811374,18,"LU"),
 ("mono20",1763884,9,"UL"),("space20",1800438,18,"LU"),("cluster20",1808920,18,"UL"),
)
UNIT={"controls":2,"cuts":13,"exceptions":5,"null_raw":2,"domain":2,
      "screens":2,"old_checks":26,"clock_calls":0,"accepted":0}
MAX_BYTES=1520+14*24000


def sha(b): return hashlib.sha256(b).hexdigest()


def need(x, message):
    if not x: raise ValueError(message)


def exclusive(path,b):
    with path.open("xb") as f: f.write(b)


def as_json(path,obj):
    exclusive(path,(json.dumps(obj,ensure_ascii=False,sort_keys=True,indent=2)+"\n").encode())


def lock_check(lock):
    st=os.stat(lock)
    it=os.fstat(9)
    need((st.st_dev,st.st_ino)==(it.st_dev,it.st_ino),"real benchmark.lock FD 9")
    need(os.sched_getaffinity(0)=={6},"CPU 6 only")
    fcntl.flock(9,fcntl.LOCK_EX|fcntl.LOCK_NB)
    return f"{it.st_dev}:{it.st_ino}"


def command(exe, args, directory, payload=b"", deadline=4):
    directory.mkdir()
    timed_out=False
    try:
        p=subprocess.run([str(exe),*args],input=payload,capture_output=True,check=False,timeout=deadline)
        rc,stdout,stderr=p.returncode,p.stdout,p.stderr
    except subprocess.TimeoutExpired as e:
        timed_out=True
        rc=None
        stdout=e.stdout or b""
        stderr=e.stderr or b""
    exclusive(directory/"stdout",stdout)
    exclusive(directory/"stderr.raw",stderr)
    as_json(directory/"process.json",{"command":args,"returncode":rc,"external_timeout":timed_out})
    return rc,stdout,stderr


def count_board(raw):
    rows=raw.splitlines()
    need(39<=len(rows) and raw.endswith(b"\n"),"strict output lines")
    for i,line in enumerate(rows[:39]):
        a=line.split()
        need(len(a)==(19 if i<20 else 20) and all(p in (b"0",b"1") for p in a),"output wall rows")
    c=[0]*5
    for line in rows[39:]:
        k,*arg=map(int,line.split())
        need(k in (1,2,3,4),"output op")
        need(len(arg)==(2+(k in (1,4))+(k==4)),"output arity")
        need(all(0<=x<20 for x in arg),"output coordinate/tube upper")
        if k==4:need(abs(arg[0]-arg[2])+abs(arg[1]-arg[3])==1,"output adjacent")
        c[k]+=1
    return sum(c),c[1],c[2],c[3],c[4]


def preflight(exe, prev, root):
    f=prev/"old-freeze.json"
    old_bytes=f.read_bytes()
    need(sha(old_bytes)==OLD_SHA,"previous old manifest SHA")
    m=json.loads(old_bytes)
    need(set(m)=={i for i,*_ in ORDER},"frozen six only")
    cases={}
    exclusive(root/"old-freeze.json",old_bytes)
    # All capsules and reproduced hard-coded inputs are checked before any timed probe.
    for id,offset,warm,_ in ORDER:
        here=root/id;here.mkdir()
        m0=m[id]
        cap=(prev/"old"/id/"capsule").read_bytes()
        need(sha(cap)==m0["capsule_sha"],f"{id} old capsule")
        line,old=cap.split(b"\n",1)
        row=line.decode().split()
        need(len(row)==8 and row[:2]==["Q20_MATRIX_OLD1",id],"old capsule schema")
        need(list(map(int,row[2:]))==[m0[k] for k in ("old_score","warm_observed","old_O","old_V","old_fnv","input_fnv")],
             "old capsule headers")
        need(m0["prior_q_begin_us"]==offset and m0["warm_observed"]==warm,"capture origin and warm")
        need(sha(old)==m0["old_sha"],"old output SHA")
        need(count_board(old)[:3]==(m0["old_O"],m0["old_V"],1000),"old raw structural counts")
        exclusive(here/"old.capsule",cap)
        exclusive(here/"old.out",old)
        rc,wire,diag=command(exe,["fixture",id],here/"fixture-check")
        need(rc==0 and not diag and sha(wire)==m0["input_sha"],"same artificial fixture bytes")
        exclusive(here/"fixture.in",wire)
        cases[id]=(m0,cap,old)
    return cases


def check_executable_pins(exe,root,cases):
    rows=[]
    for id,_,_,_ in ORDER:
        m,cap,_=cases[id]
        expected=("Q20S480_PIN_OK "+id+" "+m["old_path"]+" "+
                  " ".join(str(m[k]) for k in ("prior_q_begin_us","old_score","warm_observed",
                                              "old_O","old_V","old_fnv","input_fnv"))+"\n").encode()
        rc,out,diag=command(exe,["pin-check",id],root/id/"probe-pin-check",cap)
        rows.append({"id":id,"same_pin_as_probe":True,"ok":rc==0 and out==expected and diag==b"",
                     "old_capsule_sha256":sha(cap),"native_check_sha256":sha(out),"expected_sha256":sha(expected),
                     "returncode":rc})
    bad_id="space15"
    _,cap,_=cases[bad_id]
    rc,out,diag=command(exe,["pin-reject",bad_id],root/bad_id/"probe-pin-reject",cap)
    poison={"id":bad_id,"mutated_field":"expected_own_fnv","bit_xor":1,"old_capsule_sha256":sha(cap),
            "same_pin_as_probe":True,"rejected":rc==2 and out==b"" and diag==b"Q20S480_FATAL old_pin_metadata\n",
            "returncode":rc,"stderr_sha256":sha(diag)}
    as_json(root/"native-pin-preflight.json",{"positive":rows,"intentional_rejection":poison,
                                              "clock_probes_started":0})
    need(len(rows)==6 and all(r["ok"] for r in rows) and poison["rejected"],
         "zero-clock native pin preflight failed; do not start any clock probes")


def one(exe,d,m,id,arm,cap,old):
    rc,stdout,stderr=command(exe,["probe",id,arm],d/"process",cap)
    r={"id":id,"arm":arm,"input_sha256":m["input_sha"],"old_seal_sha256":m["capsule_sha"],
       "old_stdout_sha256":sha(stdout),"old_stdout_agrees":stdout==old and sha(stdout)==m["old_sha"],
       "candidate_raw_sha256":None,"raw_store_status":"missing_transport","external_error":None}
    try:
        # Preserve any opened frame tail before interpreting its validity.
        header,sep,raw=stderr.partition(b"\n")
        if sep and header.startswith(b"Q20S480 ") and raw:
            exclusive(d/"candidate-received.raw",raw)
            r["candidate_raw_sha256"]=sha(raw)
            r["raw_store_status"]="received_unvalidated"
        need(rc==0 and r["old_stdout_agrees"],"old stdout or process exit")
        need(sep and header.startswith(b"Q20S480 "),"shadow transcript prefix")
        q=json.loads(header[len(b"Q20S480 "):])
        need((q["id"],q["arm"])==(id,arm) and q["selected"] is False and q["source_build_pinned"] is False and
             q["official_score"] is None and q["rank"] is None,"no selection/official/rank")
        need(q["old_expected"]==m["old_score"] and q["old_O"]==m["old_O"] and q["old_V"]==m["old_V"],
             "old evidence unchanged")
        need(q["cut_us"]==480000 and len(raw)==q["raw_bytes"] and len(raw)<=MAX_BYTES,"one slice and payload length")
        need(bool(raw)==q["raw_complete"] and (not q["raw_in_budget"] or q["raw_complete"]) and
             (not q["proof_in_budget"] or (q["raw_in_budget"] and not q["deadline_late"])),"completion separation")
        if raw:
            O,V,H,dis,W=count_board(raw)
            need(dis==0 and O<=24000 and H==1000 and (O,V,H,W)==tuple(q[k] for k in
                 ("candidate_O","candidate_V","candidate_H","candidate_wall_count")),"raw physical counters")
            if q["legality"] is True:
                need((q["cert_O"],q["cert_V"],q["cert_H"])==(O,V,H),"certificate physical counters")
            exclusive(d/"candidate.raw",raw)
            need((d/"candidate.raw").read_bytes()==raw,"candidate store readback")
            r["raw_store_status"]="saved"
        else:r["raw_store_status"]="no_candidate"
        r.update(q)
    except (ValueError,KeyError,TypeError,OSError) as e:
        r["external_error"]=f"{type(e).__name__}: {e}"
    as_json(d/"probe.json",r)
    return r


def bench(exe,root,cases):
    rows=[];pairs=[]
    for id,_,_,order in ORDER:
        h=root/id
        m,cap,old=cases[id]
        duo={}
        for arm in order:
            p=h/arm;p.mkdir()
            duo[arm]=one(exe,p,m,id,arm,cap,old)
            rows.append(duo[arm])
        a,b=(duo[k] for k in "LU")
        again=bool(a.get("raw_complete") and b.get("raw_complete"))
        fields=("candidate_raw_sha256","candidate_O","candidate_H","candidate_V","candidate_math_lo","candidate_math_hi")
        same=all(a[x]==b[x] for x in fields) if again else None
        oldok=a["old_stdout_agrees"] and b["old_stdout_agrees"] and a["old_stdout_sha256"]==b["old_stdout_sha256"]==m["old_sha"]
        pairs.append({"id":id,"same_old_bytes":oldok,"two_complete_raws":again,
                      "same_joint_candidate":same,"transport_ok":all(not x["external_error"] for x in duo.values())})
    summary={"pairs":pairs,"all_six_shadow_old_bytes_match":all(p["same_old_bytes"] for p in pairs),
             "matched_when_both_raw":all(p["same_joint_candidate"] is not False for p in pairs),
             "all_transports_valid":all(p["transport_ok"] for p in pairs),
             "source_build_pinned":False,"selected":False,"official_score":None,"rank":None,
             "rows":rows}
    as_json(root/"summary.json",summary)
    need(summary["all_six_shadow_old_bytes_match"] and summary["matched_when_both_raw"]
         and summary["all_transports_valid"],"contradiction or missing evidence; retain, never retry silently")


def main():
    p=argparse.ArgumentParser()
    p.add_argument("mode",choices=("unit-preflight","run-authorized"))
    p.add_argument("executable",type=Path)
    p.add_argument("old_evidence",type=Path,help="immutable old-freeze.json + old/ID/capsule")
    p.add_argument("new_stage",type=Path,help="must not exist")
    p.add_argument("--source",type=Path,required=True)
    p.add_argument("--source-sha",required=True)
    p.add_argument("--lock",type=Path,required=True)
    a=p.parse_args()
    exe=a.executable.resolve(strict=True)
    need(sha(a.source.read_bytes())==a.source_sha,"frozen TU SHA")
    inode=lock_check(a.lock)
    a.new_stage.mkdir()
    root=a.new_stage
    binsha=sha(exe.read_bytes())
    as_json(root/"run-pin.json",{"binary_sha256":binsha,"source_sha256":a.source_sha,"lock_devino":inode,
                                "cpu":6,"mode":a.mode,"fixture_order":ORDER,"certifier_pin":False})
    rc,out,diag=command(exe,["unit"],root/"unit",deadline=10)
    h,sep,rest=diag.partition(b" ")
    need(rc==0 and out==b"" and h==b"Q20S480_UNIT" and bool(sep) and json.loads(rest)==UNIT,
         "fixed no-clock controls")
    cases=preflight(exe,a.old_evidence,root)
    check_executable_pins(exe,root,cases)
    if a.mode=="run-authorized":bench(exe,root,cases)
    need(sha(exe.read_bytes())==binsha,"no executable replacement")
    print(f"{a.mode}: six pinned artificial fixtures; binary {binsha}")


if __name__=="__main__":
    main()
