import argparse,csv,hashlib,math,random,re,subprocess,statistics
from pathlib import Path
root=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser()
p.add_argument('inputs',type=Path);p.add_argument('capture',type=Path);p.add_argument('dest',type=Path)
p.add_argument('--moves',type=int,default=1600);p.add_argument('--limit',type=int,default=99)
a=p.parse_args()
I=a.inputs.resolve();C=a.capture.resolve();D=a.dest.resolve();D.mkdir(parents=True)
hashb=lambda v:hashlib.sha256(v).hexdigest()
modes=('base','extra-gradient','reject','axis')
def exact(x,y):
 return math.isqrt((x[0]-y[0])**2+(x[1]-y[1])**2)
def oracle(g,truth):
    if len(g)<2:return 0
    used=[False]*len(g)
    dist=[1<<30]*len(g);dist[0]=0
    z=0
    for _ in g:
       u=min((i for i in range(len(g))if not used[i]),key=dist.__getitem__)
       z+=dist[u];used[u]=True
       for i,v in enumerate(g):
         if not used[i]:dist[i]=min(dist[i],exact(truth[v],truth[g[u]]))
    return z
def partition(tape):
    lines=tape.splitlines()
    n,m,Q,L,W=map(int,lines[0].split())
    size=list(map(int,lines[1].split()))
    boxes=[tuple(map(int,l.split())) for l in lines[2:2+n]]
    q=int(lines[2+n]);at=n+3
    observed=set()
    for _ in range(q):
        k,*ids=map(int,lines[at].split())
        assert k==len(ids)
        observed.update((u,v) if u<v else (v,u) for u in ids for v in ids if u<v)
        at+=k
    groups=[list(map(int,t.split()))for t in lines[at:]]
    assert len(groups)==m and all(len(x)==k for x,k in zip(groups,size,strict=True))
    public=[((a+b)*0.5,(c+d)*0.5) for a,b,c,d in boxes]
    pool={}
    M=[0]*n
    for i,v in enumerate(groups):
      for u in v:M[u]=i
      if len(v)<=L:continue
      for u in v:
        nx,ny=public[u]
        dist=sorted(((nx-public[x][0])**2+(ny-public[x][1])**2,x)
                     for x in v if x!=u and (min(x,u),max(x,u)) not in observed)[:18]
        for _,x in dist:pool[min(x,u),max(x,u)]=1
    legal=sorted(pool)
    r=random.Random(2209137)
    r.shuffle(legal)
    return n,L,boxes,groups,M,legal[:2470],len(observed)
with (D/'results.csv').open('w') as f:
  writer=None
  for i,row in enumerate(csv.DictReader((C/'tape-meta.csv').open())):
    if i>=a.limit:break
    idx=row['file'];fp=I/'in'/(idx+'.txt');game=fp.read_bytes()
    assert hashb(game)==row['input_sha']
    tape=(C/(idx+'.learn')).read_bytes()
    assert hashb(tape)==row['tape_sha']
    n,L,boxes,groups,M,near,seen=partition(tape)
    truth=[tuple(map(int,t.split()))for t in game.splitlines()[n+2:]]
    assert n==len(truth)
    large=[i for i,g in enumerate(groups) if len(g)>L]
    exactbig=sum(oracle(groups[i],truth) for i in large)
    exactall=sum(oracle(g,truth) for g in groups)
    sr=subprocess.run([root/'build/study'],input=tape,timeout=20,check=True,capture_output=True,
                      env=__import__('os').environ|dict(AHC045_AXIS_MOVES=str(a.moves)))
    (D/f'{idx}.samples').write_bytes(sr.stdout);(D/f'{idx}.stderr').write_bytes(sr.stderr)
    z=iter(sr.stdout.splitlines());rows={}
    info=re.search(rb'^INPUT (.*)$',sr.stderr,re.M)
    assert info
    train,roads,ineq=map(int,info[1].split());assert train==int(row['selected_queries'])
    for role in modes:
        words=next(z).split();assert words[:2]==[b'MODE',role.encode()]
        N=int(words[2]);assert N==8
        particles=[[tuple(map(int,next(z).split()))for _ in range(n)]for _ in range(N)]
        tag,*vals=next(z).split();assert tag==b'ROADS';K,bad,loss=map(int,vals)
        roads=[tuple(sorted(map(int,next(z).split())))for _ in range(K)]
        assert K==sum(len(g)-1 for g in groups)==len(set(roads))
        fnd=list(range(n));connect=lambda v: v==fnd[v] and v or v
        def leader(v):
            while fnd[v]!=v:fnd[v]=fnd[fnd[v]];v=fnd[v]
            return v
        costs=[0]*len(groups)
        for u,v in roads:
            assert 0<=u<v<n and M[u]==M[v]
            x,y=leader(u),leader(v);assert x!=y;fnd[x]=y
            costs[M[u]]+=exact(truth[u],truth[v])
        assert all(len({leader(i) for i in g})==1 for g in groups)
        squared=0;covers=0
        for u,(tx,ty) in enumerate(truth):
            lx,rx,ly,ry=boxes[u]
            col=[q[u]for q in particles]
            assert all(lx<=x<=rx and ly<=y<=ry for x,y in col)
            for z2,t in zip(zip(*col,strict=True),(tx,ty),strict=True):
                lo,hi=min(z2),max(z2)
                covers+=lo<=t<=hi
                squared+=(statistics.mean(z2)-t)**2
        diff=[statistics.mean(exact(v[u],v[w])for v in particles)-exact(truth[u],truth[w])for u,w in near]
        large_cost=sum(costs[i]for i in large)
        more=dict.fromkeys('tries proposal accepted reject_active scanned lengths single before_bad after_bad before_loss after_loss'.split(),-1)
        raw=re.search(fr'^STEPS {role} (.*)$'.encode(),sr.stderr,re.M)
        if raw:more=dict(zip(more.keys(),map(int,raw[1].split()),strict=True))
        rows[role]=row|dict(arm=role,legal=True,train=train,comparisons=ineq,seen_pairs=seen,
                      nlarge=sum(len(groups[i])for i in large),eval_edges=len(near),
                      constraints_violated=bad,constraint_error_sum=loss,
                      xy_rmse=round(math.sqrt(squared/(2*n)),6),
                      coordinate_range_coverage=round(covers/(2*n),6),
                      unseen_mae=round(statistics.mean(map(abs,diff)),6)if diff else None,
                      unseen_signed=round(statistics.mean(diff),6)if diff else None,
                      all_cost=sum(costs),large_cost=large_cost,big_optimum=exactbig,all_optimum=exactall)|more
        assert large_cost>=exactbig>=0
    assert next(z,None) is None
    for r in rows.values():
        if writer is None:writer=csv.DictWriter(f,fieldnames=list(r),lineterminator='\n');writer.writeheader()
        writer.writerow(r)
    f.flush()
    print(idx,*[f'{k}:{x["large_cost"]}/{x["constraints_violated"]}/{x["unseen_mae"]}'for k,x in rows.items()],flush=True)
