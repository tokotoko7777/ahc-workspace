#!/usr/bin/env python3
"""Record same-offer selection and its post-hoc true MST floors. Solver never sees truth."""
import csv,hashlib,itertools,json,math,subprocess,sys
from pathlib import Path
from independent import score
tester,solver,dest=map(lambda s:Path(s).resolve(),sys.argv[1:4])
dest.mkdir(parents=True,exist_ok=True)
summary=[]
for fd in sys.argv[4:]:
    d=Path(fd)
    for row in csv.DictReader((d/'meta.csv').open()):
        sid=row['seed']; data=(d/'in'/(row['file']+'.txt')).read_bytes()
        r=subprocess.run([tester,solver],input=data,capture_output=True,check=True,timeout=2.35)
        checked=score(data,r.stdout)
        assert any(x==f"Score = {checked['score']}".encode() for x in r.stderr.splitlines())
        raw={}
        states={};offers=[];picks={}
        for line in r.stderr.decode().splitlines():
            tag,*f=line.split()
            if tag=='MEMBERS':
                i,*group=map(int,f);states[i]=group
            elif tag=='OFFER':offers.append(list(map(int,f)))
            elif tag=='PICK':name,*ids=f;picks[name]=list(map(int,ids))
            elif tag=='MATCH':raw['c']=list(map(int,f))
        if not picks:
            summary.append(dict(seed=sid,group=row['M'],skipped=True,absolute=checked['score']))
            continue
        # Only now parse true locations; this information has no route into the solver.
        n,m,*_=map(int,data.splitlines()[0].split())
        xy=[tuple(map(int,line.split())) for line in data.splitlines()[n+2:]]
        assert len(xy)==n and len(states)==m
        def mst(c):
            if len(c)<=1:return 0
            e=sorted((math.isqrt((xy[a][0]-xy[b][0])**2+(xy[a][1]-xy[b][1])**2),i,j)
               for i,a in enumerate(c) for j,b in enumerate(c[:i]))
            p=list(range(len(c)))
            def root(a):
                while p[a]!=a:a=p[a]
                return a
            total=0
            for w,a,b in e:
                a,b=root(a),root(b)
                if a!=b:p[a]=b;total+=w
            return total
        def true_gain(xs):
            delta=survivors=0
            for i in xs:
                A,B,a,b,c,d,na,nb,w=offers[i]
                before=mst(states[A])+mst(states[B])
                swap={a:b,b:a}
                if c>=0:swap.update({c:d,d:c})
                after=sum(mst([swap.get(u,u) for u in states[j]]) for j in (A,B))
                delta+=before-after
                survivors+=before!=after
            return delta,survivors
        z=dict(seed=sid,group=m,absolute=checked['score'],sha=hashlib.sha256(data).hexdigest(),
               **raw,arms={k:dict(model=sum(offers[i][-1] for i in ids),count=len(ids),true_gain=true_gain(ids)[0]) for k,ids in picks.items()})
        summary.append(z)
        (dest/(sid+'.json')).write_text(json.dumps(dict(row=row,checksum=z['sha'],states=states,offers=offers,picks=picks),separators=(',',':'))+'\n')
(dest/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
