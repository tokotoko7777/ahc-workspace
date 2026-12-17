#!/usr/bin/env python3
"""QA build only. Artificial cutoff/boundary contracts; never invokes an official tool."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess


def need(ok,why):
    if not ok:
        raise AssertionError(why)


def synthetic(K,T):
    # 1,000 repeated colour requests on a synthetic monochrome instance.
    return (f"20 {K} 1000 {T} 10\n"+"0.00000 0.00000 0.00000\n"*(1000+K)).encode()


def tool(exe,args,s=b""):
    x=subprocess.run([str(exe),*args],input=s,capture_output=True,timeout=20)
    need(x.returncode==0,("artificial returncode",x.returncode,x.stderr[-2000:]))
    return x.stdout,x.stderr


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--base",type=Path,required=True)
    p.add_argument("--qa",type=Path,required=True)
    p.add_argument("--also-live-boundary-fixture",action="store_true")
    a=p.parse_args()
    qa=a.qa.resolve(strict=True);base=a.base.resolve(strict=True)
    unit,stderr=tool(qa,["q20-live-unit"])
    need(b"SYNTHETIC_ONLY" in unit and b"strict=1 shadow_kept=1 tie_kept=1 cap_kept=1" in unit and
         {p.split()[1] for p in unit.splitlines() if p.startswith(b"CUT ")}==
             {b"setup",b"search3",b"search4",b"physical-render",b"output-commit"},
         ("cut simulation incomplete",unit,stderr))
    out={}
    for k,t in ((14,24000),(15,23999),(20,23999)):
        raw=synthetic(k,t)
        a0,_=tool(base,["q16-portfolio","4"],raw)
        a1,e=tool(qa,["q16-portfolio","4"],raw)
        z,b=tool(qa,["q20-shadow","4"],raw)
        w,c=tool(qa,["q20-portfolio","4"],raw)
        need(a0 and a0==a1==z==w and all(b"Q20LIVE" not in v for v in (e,b,c)),
             "off-candidate route changed under fixed work")
        out[f"{k}/{t}"]=hashlib.sha256(a0).hexdigest()
    if a.also_live_boundary_fixture:
        # This only checks that opt-in enters/exits on both endpoints and that
        # a cost tie keeps the old output; wall time is not a speed evaluation.
        for k in (15,20):
            raw=synthetic(k,24000)
            for mode in ("q20-shadow","q20-portfolio"):
                result,log=tool(qa,[mode,"0"],raw)
                need(result and b"Q20LIVE arm=" in log and b"chosen=0" in log,
                     ("active plumbing",k,mode))
    print(json.dumps({"artificial_only":True,"speed_tested":False,"boundaries":out,
                      "cut_log":unit.decode("ascii")},sort_keys=True))


if __name__=="__main__":
    main()
