"""Strict live independent judge for output flushing, silence after 2, and feature parity."""
import csv
import os
from pathlib import Path
import selectors
import subprocess
import sys
import time
from validate import METRICS, Ledger, rows,load_case,official,replay


def live(exe,raw,diag):
    L=Ledger(raw,diag)
    first=f"{L.n} {L.w} {L.k} {L.c}\n"
    first+="".join(f"{p//L.n} {p%L.n}\n" for p in L.term)
    start=time.perf_counter()
    p=subprocess.Popen([exe],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,bufsize=0)
    feat=0
    try:
        with selectors.DefaultSelector() as sel:
            sel.register(p.stdout,selectors.EVENT_READ)
            p.stdin.write(first.encode())
            buf=b""
            while not L.done:
                while b"\n" not in buf:
                    remains=5-(time.perf_counter()-start)
                    assert remains>0 and sel.select(remains),"no flushed command before timeout"
                    part=os.read(p.stdout.fileno(),4096)
                    assert part,"early exit"
                    buf+=part
                line,buf=buf.split(b"\n",1)
                feat+=line.startswith(b"# power-feature ")
                r=L.feed(line)
                if r is not None: p.stdin.write(f"{r}\n".encode())
            # Keep stdin open here: if the solver reads again instead of exiting we time out.
            assert p.wait(timeout=max(0.02,5-(time.perf_counter()-start)))==0
            assert not (buf+p.stdout.read()).strip(),"extra stdout after 2"
            assert not p.stderr.read()
    finally:
        if p.poll() is None: p.kill()
        p.wait()
        for fd in (p.stdin,p.stdout,p.stderr): fd.close()
    sec=time.perf_counter()-start
    assert sec<5
    if diag: assert feat==len(L.episodes)>0
    return L,sec,feat


tester,casedir,bare,diag,out=(Path(s).resolve() for s in sys.argv[1:])
with out.open("w",newline="") as f:
    wr=csv.writer(f,lineterminator="\n")
    wr.writerow(("seed","c","water","houses","official_seconds","strict_seconds","features",*METRICS))
    for row in rows(casedir/"cases.csv"):
        if row["split"]!="smoke": continue
        raw=load_case(casedir,row)
        trace,cost,sec=official(tester,bare,raw)
        A=replay(raw,trace)
        B,strict,_=live(bare,raw,False)
        D,_,feat=live(diag,raw,True)
        assert cost==A.cost and A.summary()==B.summary()==D.summary() and A.paid==B.paid==D.paid
        wr.writerow((*[row[k] for k in ("seed","c","water","houses")],
                     f"{sec:.6f}",f"{strict:.6f}",feat,*A.summary()))
print("PASS strict protocol and independent numeric features",flush=True)
