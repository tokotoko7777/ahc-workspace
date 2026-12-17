#!/usr/bin/env python3
"""Verify the published synthetic experiment from portable captures; no executions."""
from fractions import Fraction
from hashlib import sha256
import json
from pathlib import Path, PurePosixPath
import re
import tarfile

BASE=Path(__file__).resolve().parent.parent
TYPICAL=("q16-k15-cloud.m3t","q16-k17-corners.m3t","q16-k20-cloud.m3t")
STRESS=("q16-k20-slim.m3t","q16-k20-hot.m3t","q16-k20-same.m3t")
TAPES=TYPICAL+STRESS
PAIRS=(("S","F","fusion S→F"),("M","S","ownership M→S"),("V","F","current baseline V→F"))
METRICS=("build_wall","build_cpu","drop_wall","drop_cpu","query_wall_1000","query_cpu_1000")

def ok(x,s):
    if not x: raise ValueError(s)

def h(x): return sha256(x).hexdigest()

def median(values):
    t=sorted(Fraction(v) for v in values)
    return (t[(len(t)-1)//2]+t[len(t)//2])/2

def number(x):
    ok(re.fullmatch(rb"[0-9]{1,20}",x),"not an unsigned integer")
    return int(x)

def raw_clock(b,phase):
    ok(b.endswith(b'\n'),"truncated clock capture")
    a=[tuple(map(number,z.split(b'\t'))) for z in b.splitlines()]
    if phase=="build":
        ok(len(a)==16 and all(len(z)==5 and z[0]==i and z[1]>0 and z[2]>0 for i,z in enumerate(a)),"build repetitions")
        return {k:median(z[i] for z in a) for i,k in enumerate(METRICS[:4],1)}
    ok(len(a)==1 and len(a[0])==4 and a[0][:2]==(24,24000) and min(a[0][2:])>0,"query workload")
    return {k:Fraction(1000*z,a[0][1]) for k,z in zip(METRICS[4:],a[0][2:])}

def assert_time(y,x):
    ok(Fraction(y["ns_exact"])==x,"summary time does not follow raw results")

def assert_ratio(y,x):
    ok((y is None and x is None) or
        (y is not None and x is not None and Fraction(y["exact"])==x),"summary ratio does not follow raw results")

def div(a,b):return a/b if b else None

def main():
    e=BASE/"evidence"
    ledger=(e/"issued-plan.json").read_bytes()
    p=json.loads(ledger)
    m=(e/"tape-manifest.json").read_bytes()
    manifest={x["tape"]:x for x in json.loads(m)["rows"]}
    ok(h(m)==p["expected_artificial_tape_manifest_sha"],"different fixture manifest")
    with tarfile.open(e/"clock-raw-public.tar.gz","r:gz") as f:
        files={}
        for member in f:
            name=PurePosixPath(member.name)
            ok(member.isfile() and not name.is_absolute() and ".." not in name.parts and member.name not in files,
               "unexpected capture member")
            files[member.name]=f.extractfile(member).read()
    expected={}
    for line in files.pop("SHA256SUMS").decode("ascii").splitlines():
        digest,k=line.split("  ",1)
        ok(k not in expected and re.fullmatch(r"[0-9a-f]{64}",digest),"wrong internal file ledger")
        expected[k]=digest
    ok(len(files)==405 and set(expected)==set(files) and all(h(v)==expected[k] for k,v in files.items()),"capture SHA")
    control=json.loads(files["control.json"])
    ok(files["control.json"]==(e/"control.json").read_bytes(),"control copy changed")
    ok(control["pins"]["issued_plan_sha256"]==h(ledger) and control["pins"]["tape_manifest_sha256"]==h(m)
       and control["pins"]["executable_sha256"]==p["binary_sha"],"wrong archived plan or binary")
    for name,want in p["source_hashes"].items():
        ok(h((BASE/"source"/name).read_bytes())==want,"wrong source file "+name)
    ok(tuple(x["tape"] for x in p["exact_checks"])==TAPES,"incorrect exact roster")
    for x in p["exact_checks"]:
        t=x["tape"]
        stem=Path(t).stem
        d=p["checked_digest_evidence"][t]
        for ext,ds in (("stdout","raw_sha"),("stderr","stderr_sha"),("exit","exit_sha")):
            ok(h(files[f"exact/{stem}.{ext}"])==d[ds],"bad exact {t} "+ext)
        case=(f'exact-feed\t{x["points"]}\t1000\t4\t{12*x["points"]}\t'+
              '\t'.join(d[k] for k in ("first","forward","reverse"))+'\n').encode()
        ok(files[f"exact/{stem}.stdout"]==case and not files[f"exact/{stem}.stderr"] and
           files[f"exact/{stem}.exit"]==b"0\n" and x["points"]==manifest[t]["points"],"bad exact result")
    vals={}
    previous_lock_release=-1
    for mode,window in zip(("build","query"),control["windows"]):
        begin,end=window["relative_lock_acquire_ns"],window["relative_lock_release_ns"]
        ok(window["phase"]==mode and window["planned"]==window["valid"]==96 and
           previous_lock_release<begin<end and window["exit"]==0 and
           window["window_active_soft_and_outer_seconds"]==([180,184] if mode=="build" else [270,274]) and
           window["per_child_soft_and_kill_grace_seconds"]==[45,2],"wrong public windows")
        previous_lock_release=end
        journal=files[f"{mode}/journal.jsonl"]
        ok(h(journal)==window["journal_sha256"],"journal SHA")
        rows=[json.loads(z) for z in journal.splitlines()]
        quads=[g for g in p["schedule"] if g["phase"]==mode]
        commands=[(g,b) for g in quads for b in g["commands"]]
        ok(len(rows)==len(commands)==96,"wrong launch denominator")
        previous=begin
        for i,(r,(g,cmd)) in enumerate(zip(rows,commands)):
            j=r["job"]
            ok(r["launch_order"]==i and r["exit"]==0 and
               j=={"id":i,"block":g["block"],"tape":g["tape"],"arm":cmd[3],"command":cmd},"wrong launch order")
            ok(g["tape_sha"]==manifest[j["tape"]]["sha256"],"different tape command")
            s,t=r["relative_start_ns"],r["relative_finish_ns"]
            ok(previous<=s<t<=end and t-begin<=window["window_active_soft_and_outer_seconds"][0]*10**9,"chronology")
            previous=t
            a=r["wrapper_argv"]
            ok(a[:3]==["timeout","--foreground","--kill-after=2s"] and
               re.fullmatch(r"[0-9]{1,2}\.[0-9]{6}s",a[3]) and 0<Fraction(a[3][:-1])<=45 and a[4:]==cmd,"command custody")
            for k in ("stdout","stderr"):
                c=r["capture"][k]
                actual=files[f"{mode}/{i:03}.{k}"]
                ok(c["file"]==f"{mode}/{i:03}.{k}" and len(actual)==c["bytes"] and h(actual)==c["sha256"],
                   "raw output custody")
                if k=="stderr": ok(not actual,"unexpected benchmark stderr")
            key=(j["tape"],j["block"],j["arm"])
            target=vals.setdefault(key,{})
            part=raw_clock(files[f"{mode}/{i:03}.stdout"],mode)
            ok(not target.keys()&part.keys(),"duplicate measured metric")
            target.update(part)
    ok(set(vals)=={(t,b,a) for t in TAPES for b in range(4) for a in "MSFV"},"missing evidence")
    s=json.loads((e/"summary.json").read_bytes())
    ok(s["verified"]==s["expected"]==192 and s["status"]=="complete_descriptive","summary status")
    for old,new,label in PAIRS:
        r=s["pairs"][label]
        usual=r["usual_only_sum_of_case_medians"]
        totals={k:[Fraction(),Fraction()] for k in METRICS}
        for name in TAPES:
            result=r["usual_per_tape" if name in TYPICAL else "stress_per_tape"][name]
            for k in METRICS:
                x=[vals[name,b,old][k] for b in range(4)]
                y=[vals[name,b,new][k] for b in range(4)]
                a,b=median(x),median(y)
                z=result[k]
                assert_time(z["old_median"],a)
                assert_time(z["new_median"],b)
                assert_time(z["difference"],b-a)
                assert_ratio(z["ratio_of_medians"],div(b,a))
                q=[div(child,parent) for parent,child in zip(x,y)]
                assert_ratio(z["median_paired_ratio"],None if None in q else median(q))
                for i,v in enumerate(z["blocks"]):
                    ok(v["block"]==i,"summary block order")
                    assert_time(v["old"],x[i]);assert_time(v["new"],y[i])
                if name in TYPICAL:
                    totals[k][0]+=a
                    totals[k][1]+=b
        for k,(a,b) in totals.items():
            assert_time(usual[k]["old"],a);assert_time(usual[k]["new"],b)
            assert_time(usual[k]["difference"],b-a);assert_ratio(usual[k]["new_over_old"],div(b,a))
    print(json.dumps({"clock_jobs_checked":192,"exact_cases_checked":6,"cpu_wall_cases":"typical and stress separate",
                      "archive_members_checked":406,"archive_sha256":h((e/"clock-raw-public.tar.gz").read_bytes()),
                      "summary_sha256":h((e/"summary.json").read_bytes()),"result":"published raw and recalculation match"},
                     sort_keys=True,indent=2))

if __name__=="__main__":main()
