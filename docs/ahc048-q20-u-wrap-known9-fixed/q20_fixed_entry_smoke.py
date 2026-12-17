#!/usr/bin/env python3
"""Artificial-only smoke test for the Q20 actual-format entry; never opens inputs."""
import argparse
import hashlib
import json
import subprocess

from q20_u_fixed_known9 import decode_proof,check_material
from q20_u_wrap import Exact, candidate,Q
from q32_u_nearest import exhaustive


def req(ok,why):
    if not ok: raise AssertionError(why)


def sha(raw):return hashlib.sha256(raw).hexdigest()


def scal(x):return f"{x//100000}.{x%100000:05d}"


def data(p,y,T):
    lines=[f"20 {len(p)} {len(y)} {T} 50"]
    lines.extend(" ".join(map(scal,x)) for x in p+y)
    return ("\n".join(lines)+"\n").encode()


def choices(p,y,g):
    out=[]
    for x in y:
        _,ids,w=exhaustive(p,x,(g,)*len(p),g)[0]
        out.append(dict(zip(ids,(v*Q//g for v in w))))
    return out


def pure(p,y):
    def d(a,b):return sum((x-z)**2 for x,z in zip(a,b,strict=True))
    return [{min(range(len(p)),key=lambda i:(d(p[i],x),i)):Q} for x in y]


def exec_fixture(binary,p,y,g,T,status):
    z=subprocess.run([binary,"--grid",str(g)],input=data(p,y,T),
                     capture_output=True,timeout=8)
    req(z.returncode==0,("native smoke return code",z.returncode,z.stderr))
    m={"K":len(p),"H":len(y),"T":T,"D":50}
    h,w,c,stop,loads,trace=decode_proof(z.stderr,z.stdout,m,g)
    req(h["status"]==status,("native status",h))
    expected_tape=(choices(p,y,g) if status=="complete" else pure(p,y))
    py=candidate(len(p),expected_tape,T)
    req(z.stdout==py.raw() and loads==py.loads and trace==py.log,"native exact wall/tape/lot output")
    replay=Exact(z.stdout,trace,loads,len(p)).run()
    mat=check_material(replay,trace,len(p))
    req(sum(t["V"] for t in mat.values())==h["V"] and h["O"]==py.evidence()["O"],"smoke O/V")
    return {"status":status,"board_sha":sha(z.stdout),"diagnostic_sha":sha(z.stderr),
            "header":h,"work":w,"cap":c,"first_blocked_action":stop,"lot_crosses":replay.cross_record}


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--native",required=True)
    a=p.parse_args()
    b=a.native
    p0=((20000,0,0),(0,0,0))
    y0=((7000,0,0),(13000,0,0))
    p3=((20000,0,0),(0,20000,0),(0,0,20000))
    y3=((1000,1000,18000),(3000,3000,14000),(10000,7000,3000))
    rows={}
    for name,pal,ys,g,T,status in (
      ("same_Q10",p0,y0,10,24000,"complete"),("same_Q20",p0,y0,20,24000,"complete"),
      ("genuine_wrap",p3,y3,20,24000,"complete"),("fallback_at_O4",p0,y0,20,4,"operation_cap")):
        rows[name]=exec_fixture(b,pal,ys,g,T,status)
    req(rows["genuine_wrap"]["lot_crosses"]==[[1,2,3,2,12,4]],"does not prove real-entry true wrap")
    req(rows["fallback_at_O4"]["cap"]["O"]==4 and rows["fallback_at_O4"]["header"]["O"]==4,
        "real entry did not preserve completed old at native cap")
    valid=data(p0,y0,24000)
    malformed=valid.replace(b"0.07000",b"0.0700",1)
    req(malformed!=valid,"negative fixture must change bytes")
    bad=[
        (["--grid","16"],data(p0,y0,24000)),
        (["--grid","20"],malformed),
        (["--grid","20"],data(p0,y0,24000)+b"0.12345\n"),
    ]
    for args,bytes_ in bad:
        r=subprocess.run([b,*args], input=bytes_,capture_output=True,timeout=8)
        req(r.returncode==2 and not r.stdout and r.stderr.startswith(b"Q20_FIXED_ERROR "),
            "invalid input/grid printed candidate")
    print(json.dumps({"artificial_only":True,"positive_and_fallback":rows,"negative":len(bad)},
                     sort_keys=True,indent=2))


if __name__=="__main__":
    main()
