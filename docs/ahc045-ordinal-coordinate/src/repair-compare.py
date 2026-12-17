import argparse,csv,hashlib,math,os,re,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser()
p.add_argument('inputs',type=Path);p.add_argument('capture',type=Path);p.add_argument('dest',type=Path)
p.add_argument('--count',type=int,default=10);p.add_argument('--program',default='study-repair')
a=p.parse_args();src=a.inputs.resolve();cap=a.capture.resolve();dest=a.dest.resolve();dest.mkdir(parents=True)
def measure(n,xy,g,L,E):
    assert len(E)==sum(len(u)-1 for u in g)
    own=[-1]*n
    for h,C in enumerate(g):
        for v in C:
            assert own[v]==-1
            own[v]=h
    d=[0]*len(g)
    parent=list(range(n))
    def root(x):
        while parent[x]!=x:parent[x]=parent[parent[x]];x=parent[x]
        return x
    for u,v in E:
        assert 0<=u<n and 0<=v<n and own[u]==own[v]>=0
        x,y=root(u),root(v)
        assert x!=y
        parent[x]=y
        d[own[u]]+=math.isqrt((xy[u][0]-xy[v][0])**2+(xy[u][1]-xy[v][1])**2)
    assert all(len({root(x)for x in C})==1 for C in g)
    return sum(d),sum(d[i]for i in range(len(g))if len(g[i])>L)
with (dest/'repair.csv').open('w')as table:
 w=None
 for i,row in enumerate(csv.DictReader((cap/'tape-meta.csv').open())):
    if i>=a.count:break
    key=row['file'];b=(src/'in'/(key+'.txt')).read_bytes()
    assert hashlib.sha256(b).hexdigest()==row['input_sha']
    ln=b.splitlines();n,m,Q,L,W=map(int,ln[0].split());counts=list(map(int,ln[1].split()))
    xy=[tuple(map(int,r.split()))for r in ln[n+2:]]
    raw=(cap/(key+'.raw')).resolve()
    lines=iter(raw.read_bytes().split(b'!\n',1)[1].splitlines())
    groups=[];original=[]
    for x in counts:
       groups.append(tuple(map(int,next(lines).split())))
       for j in range(x-1):original.append(tuple(map(int,next(lines).split())))
    assert next(lines,None) is None
    original_full,original_big=measure(n,xy,groups,L,original)
    assert original_full==int(row['score'])
    inp=(cap/(key+'.learn')).read_bytes()
    assert hashlib.sha256(inp).hexdigest()==row['tape_sha']
    r=subprocess.run([ROOT/'build'/a.program],input=inp,check=True,capture_output=True,timeout=30,
                     env=os.environ|dict(AHC045_BASELINE_TREE=str(raw)))
    (dest/(key+'.samples')).write_bytes(r.stdout);(dest/(key+'.stderr')).write_bytes(r.stderr)
    it=iter(r.stdout.splitlines())
    data={}
    for first in it:
        tag,*tmp=first.split()
        if tag==b'MODE':
            name,k=tmp;role=name.decode()
            for j in range(int(k)*n):next(it)
            mark,sz,bad,loss=next(it).split();assert mark==b'ROADS'
            E=[tuple(map(int,next(it).split()))for _ in range(int(sz))]
            data[role]=(*measure(n,xy,groups,L,E),int(bad),int(loss),0,0)
        else:
            assert tag==b'MERGE'
            name,t,sz,proof,est,seen,bad=first.split()
            role=t.decode()
            E=[tuple(map(int,next(it).split()))for j in range(int(sz))]
            data[role]=(*measure(n,xy,groups,L,E),0,0,int(proof),int(est))
            if role.endswith('proof'):
                assert data[role][0]<=original_full and data[role][1]<=original_big
    for mode,v in data.items():
        res=row|dict(arm=mode,original_full=original_full,original_big=original_big)|dict(zip('score big bad_ord_keys ord_cost proof estimated'.split(),v,strict=True))
        if w is None:w=csv.DictWriter(table,fieldnames=list(res),lineterminator='\n');w.writeheader()
        w.writerow(res)
    table.flush()
    print(key,'published-plan',original_big,*[f'{r}:{v[1]}/{v[4]}/{v[5]}'for r,v in data.items()],flush=True)
