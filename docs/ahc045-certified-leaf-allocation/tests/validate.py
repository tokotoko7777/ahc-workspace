#!/usr/bin/env python3
"""Run the official interactive judge and independently validate/legalize its transcript."""
import argparse
from collections import defaultdict
import csv
from hashlib import sha256
from pathlib import Path
import re
import subprocess
import time
from independent import score

def validate(data, arm, binary, tester):
    sent=time.monotonic()
    r=subprocess.run([tester,binary],input=data,capture_output=True,check=True,timeout=2.35)
    wall=time.monotonic()-sent
    assert wall<2,(arm,wall,r.stderr[-2000:])
    official=re.findall(rb"^Score = (\d+)$",r.stderr,re.M)
    det=score(data,r.stdout)
    assert official==[str(det["score"]).encode()] and det["score"]>0,(arm,official,det,r.stderr)
    return dict(**det,wall=f'{wall:.7f}',output_sha=sha256(r.stdout).hexdigest(),
                diag=r.stderr.decode().strip().replace('\n','; '))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('tester',type=Path);p.add_argument('cases',type=Path)
    p.add_argument('meta',type=Path);p.add_argument('out',type=Path)
    p.add_argument('arms',nargs='+')
    p.add_argument('--shards',type=int,default=1);p.add_argument('--shard',type=int,default=0)
    p.add_argument('--matched',action='store_true')
    x=p.parse_args()
    arms=[(k,Path(v).resolve()) for k,v in (q.split('=',1) for q in x.arms)]
    fields='file seed n m q l w arm score queries exact_small eligible_small decision_hash query_hash group_hash wall input_sha output_sha diag'.split()
    with x.out.open('w',newline='') as out:
        w=csv.DictWriter(out,fieldnames=fields,lineterminator='\n');w.writeheader()
        for j,row in enumerate(csv.DictReader(x.meta.open())):
            if j%x.shards!=x.shard:continue
            data=(x.cases/(row['file']+'.txt')).read_bytes()
            assert tuple(map(int,data.split(maxsplit=5)[:5]))==tuple(int(row[k]) for k in ('N','M','Q','L','W'))
            hashes=set()
            k=(j//2)%len(arms)
            for arm,exe in (arms[k:]+arms[:k])[::(1 if j%2==0 else -1)]:
                ans=validate(data,arm,exe,x.tester.resolve())
                assert ans['exact_small']==ans['eligible_small'],(row['file'],arm,ans)
                hashes.add(ans['decision_hash'])
                w.writerow(dict(**ans,file=row['file'],seed=row['seed'],n=row['N'],m=row['M'],
                                q=row['Q'],l=row['L'],w=row['W'],arm=arm,input_sha=sha256(data).hexdigest()))
                out.flush()
            assert not x.matched or len(hashes)==1,j
            if j%60<x.shards:print(j,'OK',flush=True)
if __name__=='__main__':main()
