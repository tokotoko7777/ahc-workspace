#!/usr/bin/env python3
"""Emit/check the fixed synthetic command roster. Never starts a subprocess."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from verify_public_evidence import BASE, raw_clock

def h(x):return sha256(x).hexdigest()
def must(c,msg):
    if not c: raise ValueError(msg)

def plans(phase):
    base=BASE/"evidence"
    raw=(base/"issued-plan.json").read_bytes()
    control=json.loads((base/"control.json").read_bytes())
    must(h(raw)==control["pins"]["issued_plan_sha256"],"issued plan does not match evidence")
    p=json.loads(raw)
    if phase=="exact":
        return [(r["tape"],["verify",r["command"][2]],p["checked_digest_evidence"][r["tape"]]) for r in p["exact_checks"]]
    return [(r["tape"],c[1:],None) for r in p["schedule"] if r["phase"]==phase for c in r["commands"]]

def check(phase,root,work):
    jobs=plans(phase)
    must(len(jobs)==(6 if phase=="exact" else 96),"wrong count")
    must((root/"window.exit").read_bytes()==b"0\n","collection not complete")
    must(h((work/"feed_perf").read_bytes())==(root/"binary.sha256").read_text().strip(),"executable changed")
    for suffix in ("stdout","stderr","exit"):
        must({x.name for x in root.glob(f"*.{suffix}") if x.name not in ("window.exit","affinity.stdout")}==
             {f"{i:03}.{suffix}" for i in range(len(jobs))},"missing or extra capture")
    for i,(case,_,reference) in enumerate(jobs):
        prefix=root/f"{i:03}"
        o=prefix.with_suffix(".stdout").read_bytes()
        err=prefix.with_suffix(".stderr").read_bytes()
        must(prefix.with_suffix(".exit").read_bytes()==b"0\n" and not err,"unsuccessful case: "+case)
        if phase=="exact":
            must(h(o)==reference["raw_sha"] and h(err)==reference["stderr_sha"],"exact digest differs: "+case)
        else: raw_clock(o,phase)
    print(f"{phase}: checked {len(jobs)} local captures")

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("phase",choices=("exact","build","query"))
    p.add_argument("--check",type=Path)
    p.add_argument("--work",type=Path)
    a=p.parse_args()
    if a.check is not None:
        must(a.work is not None,"need local executable directory")
        check(a.phase,a.check,a.work)
    else:
        must(a.work is None,"command listing does not need a work directory")
        rows=plans(a.phase)
        for i,(_,argv,_) in enumerate(rows):
            print(i,*argv,sep="\t")
if __name__=="__main__":main()
