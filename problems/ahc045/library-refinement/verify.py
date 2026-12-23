#!/usr/bin/env python3
"""Official lock-step queries plus independent transcript and exact length check."""
import argparse
import hashlib
import math
from pathlib import Path
import re
import subprocess
import time
import csv
import tempfile


def score(case, transcript):
    n,m,limit,maximum,width,*data=map(int,case.split())
    counts=data[:m]
    xy=list(zip(data[m+4*n::2],data[m+4*n+1::2],strict=True))
    if len(xy)!=n:
        raise ValueError("bad generated instance")
    lines=iter(transcript.splitlines())
    query=[]
    for text in lines:
        if text==b"!":
            break
        tag,qty,*rest=text.split()
        qty=int(qty)
        cities=tuple(map(int,rest))
        if (tag!=b"?" or len(cities)!=qty or not 2<=qty<=maximum or
                len(set(cities))!=qty or any(not 0<=v<n for v in cities)):
            raise ValueError("invalid question")
        query.append(cities)
    else:
        raise ValueError("missing final-answer marker")
    if len(query)>limit:
        raise ValueError("too many queries")
    group=[]
    assigned=set()
    total=0
    for count in counts:
        cities=tuple(map(int,next(lines).split()))
        members=set(cities)
        if (len(cities)!=count or len(members)!=count or
                assigned & members or any(not 0<=v<n for v in members)):
            raise ValueError("invalid city group")
        group.append(cities)
        assigned.update(members)
        parent={v:v for v in cities}
        def find(x):
            while x!=parent[x]:
                x=parent[x]
            return x
        roads=[]
        for _ in range(count-1):
            a,b=map(int,next(lines).split())
            roads.append(tuple(sorted((a,b))))
            if a not in parent or b not in parent or find(a)==find(b):
                raise ValueError("invalid tree road or cycle")
            parent[find(a)]=find(b)
            x,y=xy[a]; r,c=xy[b]
            total+=math.isqrt((x-r)**2+(y-c)**2)
        if 3<=count<=maximum:
            ids=sorted(cities)
            identity={v:v for v in ids}
            def root(x):
                while identity[x]!=x:x=identity[x]
                return x
            def distance(a,b):
                x,y=xy[a];u,v=xy[b]
                return math.isqrt((x-u)**2+(y-v)**2)
            want=[]
            for d,a,b in sorted((distance(a,b),a,b) for i,a in enumerate(ids) for b in ids[i+1:]):
                x,y=root(a),root(b)
                if x!=y:
                    identity[x]=y
                    want.append((a,b))
            if sorted(want)!=sorted(roads):
                raise ValueError("small-group exact recertification failed")
    if next(lines,None) is not None or len(assigned)!=n:
        raise ValueError("trailing output or missing city")
    queried={tuple(sorted(g)) for g in query}
    eligible=[tuple(sorted(g)) for g in group if 3<=len(g)<=maximum]
    return {"score":total,"queries":len(query),
            "exact_small":sum(z in queried for z in eligible),"eligible_small":len(eligible),
            "decision_hash":hashlib.sha256(repr((query,group)).encode()).hexdigest(),
            "query_hash":hashlib.sha256(repr(query).encode()).hexdigest(),
            "group_hash":hashlib.sha256(repr(group).encode()).hexdigest()}


def main():
    root=Path(__file__).resolve().parent
    parser=argparse.ArgumentParser(description='AHC045 公式ツール経由で再実行し、対話・木・総長を独立検査する')
    parser.add_argument('gen',type=Path)
    parser.add_argument('tester',type=Path)
    parser.add_argument('solver',type=Path)
    parser.add_argument('--limit',type=int,default=60)
    parser.add_argument('--mode',choices=['previous','protected','improved'],default='improved')
    a=parser.parse_args()
    if not 1<=a.limit<=60: parser.error('--limit must be 1..60')
    expected={row['id']:row for row in csv.DictReader((root/'results.csv').open())
              if row['arm']==a.mode}
    with tempfile.TemporaryDirectory() as tmp:
        dst=Path(tmp)
        seedfile=dst/'selected.txt'
        seeds=(root/'seeds.txt').read_text().splitlines()[:a.limit]
        seedfile.write_text(''.join(s+'\n' for s in seeds))
        subprocess.run([a.gen.resolve(),seedfile,'-d',dst/'in'],check=True)
        total=exact=0
        maximum=0.
        for i,seed in enumerate(seeds):
            key=f'{i:04}'
            record=expected[key]
            data=(dst/'in'/(key+'.txt')).read_bytes()
            if str(seed)!=record['seed'] or hashlib.sha256(data).hexdigest()!=record['input_sha']:
                raise ValueError(f'{key}: input mismatch')
            start=time.monotonic()
            proc=subprocess.run([a.tester.resolve(),a.solver.resolve()],input=data,
                                capture_output=True,check=True,timeout=5)
            wall=time.monotonic()-start
            result=re.search(rb'^Score = (\d+)\s*$',proc.stderr,re.M)
            if not result or int(result[1])<=0:
                raise ValueError(proc.stderr[-1000:])
            row=score(data,proc.stdout)
            if row['score']!=int(result[1]): raise ValueError('scorer mismatch')
            if row['queries']>400: raise ValueError('query count')
            total+=row['score']
            maximum=max(maximum,wall)
            same=hashlib.sha256(proc.stdout).hexdigest()==record['out_sha']
            exact+=same
            print(key, 'distance',row['score'],'queries',row['queries'],
                  f'{wall:.4f}s','identical' if same else 'different transcript')
        print('valid',len(seeds),'total',total,'max_wall',round(maximum,6),'identical',exact)

if __name__=='__main__':
    main()
