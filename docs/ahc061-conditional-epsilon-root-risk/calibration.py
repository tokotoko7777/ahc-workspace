#!/usr/bin/env python3
"""Score probability forecasts on an identical chronological public transcript."""
import argparse,csv,os,re,subprocess
from pathlib import Path
from benchmark import replay
def main():
    a=argparse.ArgumentParser()
    for k in ('tester','ref','cases','meta','old','new','dest'):a.add_argument(k,type=Path)
    x=a.parse_args()
    rows='case seed M U arm period observations nll brier top_hits'.split()
    with x.dest.open('w',newline='') as f:
        wr=csv.writer(f,lineterminator='\n');wr.writerow(rows)
        for r in csv.DictReader(x.meta.open()):
            raw=(x.cases/(r['file']+'.txt')).read_bytes()
            n,m,t,u=map(int,raw.split()[:4])
            out=subprocess.run([x.tester.resolve(),x.ref.resolve()],input=raw,check=True,capture_output=True,timeout=2.5,
                               env={**os.environ,'AHC061_TRACE':'1'})
            choices=[z.split() for z in re.findall(rb'^Turn (.+)$',out.stderr,re.M)]
            assert len(choices)==t and all(len(q)==m for q in choices)
            pts=replay(raw,[[int(a) for a in q] for q in choices])
            assert [str(pts).encode()]==re.findall(rb'^Score = (\d+)$',out.stderr,re.M)
            # Pass only initial public fields followed by chronological requested moves.
            pub=raw.split()[:4+n*n+2*m]
            indata=b' '.join(pub)+b'\n'+b'\n'.join(b' '.join(s) for s in choices)+b'\n'
            for label,exe in [('particle_eps',x.old),('analytic_eps',x.new)]:
                lines=subprocess.run([exe.resolve()],input=indata,check=True,capture_output=True,timeout=2.5).stdout.splitlines()
                assert len(lines)==3
                for i,z in enumerate(lines):
                    v=z.decode().split();assert len(v)==4
                    wr.writerow([r['file'],r['seed'],m,u,label,i,*v])
                f.flush()
if __name__=='__main__':main()
