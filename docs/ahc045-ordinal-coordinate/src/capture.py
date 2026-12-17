#!/usr/bin/env python3
import argparse,csv,hashlib,math,re,subprocess,time
from pathlib import Path
from independent import score
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path);p.add_argument('dest',type=Path);p.add_argument('--count',type=int)
p.add_argument('--prefix',type=int,default=112);p.add_argument('--reuse',type=Path)
q=p.parse_args()
ROOT=Path(__file__).resolve().parent.parent
src=q.cohort.resolve();out=q.dest.resolve();out.mkdir(parents=True)
H=lambda b:hashlib.sha256(b).hexdigest()
def kr(xy,S):
    p={j:j for j in S}
    def root(k):
        while p[k]!=k:
            p[k]=p[p[k]];k=p[k]
        return k
    def dist(x,y):return math.isqrt((xy[x][0]-xy[y][0])**2+(xy[x][1]-xy[y][1])**2)
    T=[]
    for w,i,j in sorted((dist(i,j),i,j)for i in S for j in S if i<j):
        u,v=root(i),root(j)
        if u!=v:T.append((i,j));p[u]=v
    return sorted(T)
with (out/'tape-meta.csv').open('w') as o:
    w=None
    for i,row in enumerate(csv.DictReader((src/'manifest.csv').open())):
        if q.count is not None and i>=q.count:break
        key=row['file'];inp=src/'in'/(key+'.txt')
        b=inp.read_bytes();assert H(b)==row['input_sha']
        n,m,Q,L,W=map(int,b.splitlines()[0].split());initial=b.splitlines()[:n+2]
        hidden=[tuple(map(int,g.split()))for g in b.splitlines()[n+2:]]
        assert n==800 and n==len(hidden)
        if q.reuse:
            old=q.reuse.resolve()
            ans=(old/f'{key}.raw').read_bytes()
            err=(old/f'{key}.official.log').read_bytes()
            wall=-1
        else:
            t=time.perf_counter()
            run=subprocess.run([ROOT/'build/tester',ROOT/'build/incumbent'],input=b,check=True,capture_output=True,timeout=4)
            ans,err=run.stdout,run.stderr
            wall=time.perf_counter()-t
        a=re.search(rb'^Score = ([0-9]+)$',err,re.M);assert a
        assert int(a[1])==score(b,ans)['score']>0
        first,final=ans.split(b'!\n',1)
        questions=[tuple(map(int,k.split()[2:]))for k in first.splitlines()]
        assert len(questions)<=Q
        asks=questions[:min(len(questions),q.prefix)]
        w5=[b'\n'.join(initial)+b'\n',f'{len(asks)}\n'.encode()]
        for c in asks:
            w5.append((' '.join(map(str,(len(c),*c)))+'\n').encode())
            w5.extend(f'{x} {y}\n'.encode()for x,y in kr(hidden,c))
        sizes=list(map(int,initial[1].split()))
        group=[]
        it=iter(final.splitlines())
        for s in sizes:
            G=next(it)
            assert len(G.split())==s
            group.append(G+b'\n')
            for j in range(s-1):next(it)
        w5+=group
        tape=b''.join(w5)
        # The worker's input contains only public problem fields, questions,
        # oracle answer edges, and the fixed final grouping. Never coordinates.
        (out/f'{key}.learn').write_bytes(tape)
        (out/f'{key}.raw').write_bytes(ans)
        (out/f'{key}.official.log').write_bytes(err)
        item=row|dict(selected_queries=len(asks),official_queries=len(questions),score=int(a[1]),wall_s=round(wall,8),tape_sha=H(tape))
        if w is None:w=csv.DictWriter(o,fieldnames=list(item),lineterminator='\n');w.writeheader()
        w.writerow(item);o.flush()
        print(key,len(asks),int(a[1]),flush=True)
