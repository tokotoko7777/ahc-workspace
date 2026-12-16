#!/usr/bin/env python3
"""Run the official interactive judge and independently validate/legalize its transcript."""
import argparse
from math import isqrt
from collections import defaultdict
import csv
from hashlib import sha256
from pathlib import Path
import re
import resource
import subprocess
import time
from independent import score
from verify_path_certificate import mst

def verify_late(data, transcript, diagnostics):
    n,m,_,L,_=map(int,data.splitlines()[0].split())
    sz=list(map(int,data.splitlines()[1].split()))
    xy=[tuple(map(int,line.split())) for line in data.splitlines()[n+2:]]
    assert len(xy)==n and len(sz)==m
    q=transcript.splitlines()
    at=q.index(b'!')+1
    groups=[];roads=[]
    for k in sz:
        groups.append(list(map(int,q[at].split())))
        roads.append([tuple(map(int,s.split())) for s in q[at+1:at+k]])
        at+=k
    touched=set();gain=actions=ties=large=0
    for record in diagnostics.splitlines():
        if not record.startswith(b'LATEACTION '): continue
        _,*fields=record.split()
        a,b,enter,leave,k,why=map(int,fields)
        assert a!=b and a not in touched and b not in touched
        touched|={a,b}
        assert groups[a]==[leave] and len(groups[b])==k and k>=2 and enter in groups[b] and leave not in groups[b]
        old=[leave if v==enter else v for v in groups[b]]
        if k<=L:
            before=sum(x[2] for x in mst(old,xy))
            after=sum(x[2] for x in mst(groups[b],xy))
        else:
            def dist(u,v):return isqrt((xy[u][0]-xy[v][0])**2+(xy[u][1]-xy[v][1])**2)
            assert sum(enter in e for e in roads[b])==1
            before=sum(dist(leave if u==enter else u,leave if w==enter else w) for u,w in roads[b])
            after=sum(dist(u,w) for u,w in roads[b])
        assert after<=before,(a,b,enter,leave,k,why,before,after)
        gain+=before-after;actions+=1;ties+=before==after;large+=k>2
    return dict(late_gain=gain,late_actions=actions,late_ties=ties,late_larger=large)

def validate(data, arm, binary, tester):
    cc=resource.getrusage(resource.RUSAGE_CHILDREN)
    sent=time.monotonic()
    r=subprocess.run([tester,binary],input=data,capture_output=True,check=True,timeout=2.35)
    wall=time.monotonic()-sent
    after=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=(after.ru_utime+after.ru_stime)-(cc.ru_utime+cc.ru_stime)
    assert wall<2,(arm,wall,r.stderr[-2000:])
    official=re.findall(rb"^Score = (\d+)$",r.stderr,re.M)
    det=score(data,r.stdout)
    assert official==[str(det["score"]).encode()] and det["score"]>0,(arm,official,det,r.stderr)
    return dict(**det,**verify_late(data,r.stdout,r.stderr),wall=f'{wall:.7f}',cpu=f'{cpu:.7f}',output_sha=sha256(r.stdout).hexdigest(),
                diag=r.stderr.decode().strip().replace('\n','; '))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('tester',type=Path);p.add_argument('cases',type=Path)
    p.add_argument('meta',type=Path);p.add_argument('out',type=Path)
    p.add_argument('arms',nargs='+')
    p.add_argument('--shards',type=int,default=1);p.add_argument('--shard',type=int,default=0)
    p.add_argument('--matched',action='store_true')
    p.add_argument('--resume',action='store_true')
    x=p.parse_args()
    arms=[(k,Path(v).resolve()) for k,v in (q.split('=',1) for q in x.arms)]
    fields='file seed n m q l w arm score late_gain late_actions late_ties late_larger queries exact_small eligible_small decision_hash query_hash group_hash wall cpu input_sha output_sha diag'.split()
    existing={}
    if x.resume and x.out.is_file():
        with x.out.open(newline='') as prior:
            reader=csv.DictReader(prior)
            assert reader.fieldnames==fields
            for r in reader:
                key=(r['file'],r['arm'])
                assert key not in existing and all(v is not None for v in r.values())
                existing[key]=r
    with x.out.open('a' if existing else 'w',newline='') as out:
        w=csv.DictWriter(out,fieldnames=fields,lineterminator='\n')
        if not existing:w.writeheader()
        for j,row in enumerate(csv.DictReader(x.meta.open())):
            if j%x.shards!=x.shard:continue
            data=(x.cases/(row['file']+'.txt')).read_bytes()
            assert tuple(map(int,data.split(maxsplit=5)[:5]))==tuple(int(row[k]) for k in ('N','M','Q','L','W'))
            hashes=set()
            k=(j//2)%len(arms)
            for arm,exe in (arms[k:]+arms[:k])[::(1 if j%2==0 else -1)]:
                key=(row['file'],arm)
                if key in existing:
                    rec=existing[key]
                    assert rec['input_sha']==sha256(data).hexdigest() and rec['seed']==row['seed']
                    hashes.add(rec['decision_hash'])
                    continue
                ans=validate(data,arm,exe,x.tester.resolve())
                assert ans['exact_small']==ans['eligible_small'],(row['file'],arm,ans)
                hashes.add(ans['decision_hash'])
                w.writerow(dict(**ans,file=row['file'],seed=row['seed'],n=row['N'],m=row['M'],
                                q=row['Q'],l=row['L'],w=row['W'],arm=arm,input_sha=sha256(data).hexdigest()))
                out.flush()
            assert not x.matched or len(hashes)==1,j
            if j%60<x.shards:print(j,'OK',flush=True)
if __name__=='__main__':main()
