#!/usr/bin/env python3
"""Own synthetic topology only. Stage receipts and independent Floyd for every row."""
import argparse,shutil,subprocess
from pathlib import Path
from pipeline import full_synthetic,assert_chain,table,ARMS,BANDS
from stages import load_graph,snapshot,get,put,sha,INF,median2,freeze_roots,fixed_tape,Rng
from metrics import evaluate,jsonable,pack

def grid(path,nx,ny,D,tight,mode):
    n=nx*ny;middle=nx//2
    xy=[(285+51*x+(3*y+2*x)%7,302+49*y+(x+2*y)%9) for y in range(ny) for x in range(nx)]
    es=set()
    def link(x,y,u,v):
        a=y*nx+x;b=v*nx+u;es.add((min(a,b),max(a,b)))
    for y in range(ny):
        for x in range(nx):
            if y+1<ny:link(x,y,x,y+1)
            if x+1<nx and (x!=middle-1 or mode=='grid' or y in (0,ny-1)
                             or (mode=='seam' and y!=ny//2)):link(x,y,x+1,y)
            if x+1<nx and y+1<ny and (mode=='grid' or x!=middle-1):
                if (x+y)%2:link(x+1,y,x,y+1)
                else:link(x,y,x+1,y+1)
    edge=[]
    for u,v in sorted(es):
        p,q=xy[u],xy[v];dist=round(1000*((p[0]-q[0])**2+(p[1]-q[1])**2)**0.5)
        edge.append((u+1,v+1,dist+(u*89+v*97)%400))
    m=len(edge);K=(m+D-1)//D+(1 if tight else 4)
    with path.open('x') as f:
        f.write(f'{n} {m} {D} {K}\n')
        for t in [*edge,*xy]:f.write(' '.join(map(str,t))+'\n')
    return n,D

def floyd(g,when=None,ban=None):
    # Different data structure, traversal order and recurrence than the probe.
    n=g.n;d=[[INF]*n for _ in range(n)]
    for i in range(n):d[i][i]=0
    for i,(u,v,w) in enumerate(g.edge):
        if when is None or when[i]!=ban:d[u][v]=d[v][u]=min(d[u][v],w)
    for k,dk in enumerate(d):
        for i,di in enumerate(d):
            u=di[k]
            if u==INF:continue
            for j,v in enumerate(dk):
                x=u+v
                if x<di[j]:di[j]=x
    return d

def verify(inp,snap,out):
    assert_chain(inp,snap,out,True)
    r=get(out/'TRUTH_RECEIPT.json');assert r['truth_sha']==sha(out/'truth.csv')
    g=load_graph(inp);tag,*_=snapshot(snap,g)
    p=table(out/'predict.csv');q=table(out/'truth.csv')
    z=get(out/'roots.json')['roots'];tape=get(out/'tape.json')['candidates']
    base=[floyd(g,tag,d) for d in range(g.D)]
    full=floyd(g);n=g.n
    ps=sorted((full[a][b],a,b) for a in range(n) for b in range(a+1,n))
    xcut=median2(x for x,y in g.xy);ycut=median2(y for x,y in g.xy)
    labels={}
    for rank,(_,a,b) in enumerate(ps):
        band=0 if rank<len(ps)//3 else 1 if rank<2*len(ps)//3 else 2
        xa,ya=g.xy[a];xb,yb=g.xy[b]
        cut=(2*xa<=xcut)!=(2*xb<=xcut) or (2*ya<=ycut)!=(2*yb<=ycut)
        labels[a,b]=2*band+cut
    valid=invalid=0
    for a,b,e in zip(p,q,tape,strict=True):
        start,end=e['a'],e['b'];d0,d1=tag[start],tag[end]
        assert [d0,d1]==e['old_days'] and str(d0)==b['d0'] and str(d1)==b['d1']
        tz=tag[:];tz[start],tz[end]=tz[end],tz[start]
        expected=[floyd(g,tz,t) for t in (d0,d1)]
        legal=all(v!=INF for d in expected for r in d for v in r)
        assert legal==(a['legal']==b['legal']=='1')
        if not legal:
            invalid+=1
            assert a['A']==b['truth']==''
            continue
        valid+=1
        dd0,dd1=base[d0],base[d1]
        new0,new1=expected
        diff=[[x0+x1-y0-y1 for x0,x1,y0,y1 in zip(new0[i],new1[i],dd0[i],dd1[i],strict=True)] for i in range(n)]
        total=sum(map(sum,diff))
        assert total==int(b['truth'])
        hist=[0]*6
        for (u,v),k in labels.items():hist[k]+=2*diff[u][v]
        assert hist==[int(b[k]) for k in BANDS]
        for k in ARMS:assert sum(w*sum(diff[i]) for i,w in z[k])==int(a[k])
    return dict(legal=valid,disconnected=invalid,candidate_tape_sha=sha(out/'tape.json'),
      roots_sha=sha(out/'roots.json'),freeze_order=True,independent_floyd=True)

def forced_negative(probe,inp,snap,out):
    # Artificial negative only: keep the same lawful snapshot and choose a swap
    # that puts both of the only central two links in one closed day.
    from pipeline import record_score
    g=load_graph(inp);when,*_=snapshot(snap,g);xcut=median2(x for x,y in g.xy)
    links=[i for i,(a,b,w) in enumerate(g.edge) if (2*g.xy[a][0]<=xcut)!=(2*g.xy[b][0]<=xcut)]
    assert len(links)==2 and when[links[0]]!=when[links[1]]
    out.mkdir();freeze_roots(inp,snap,out)
    e=links[0];j=next(i for i in range(g.m) if i not in links and when[i]==when[links[1]])
    pairs=[(e,j)];seen={tuple(sorted((e,j)))}
    for a in range(g.m):
        for b in range(a+1,g.m):
            if when[a]==when[b] or (a,b) in seen:continue
            pairs.append((a,b));seen.add((a,b))
            if len(pairs)==12:break
        if len(pairs)==12:break
    assert len(pairs)==12
    z=[dict(id=i,a=a,b=b,old_days=[when[a],when[b]],layer='legacy' if i<6 else 'cut') for i,(a,b) in enumerate(pairs)]
    q=dict(candidates=z,receipt_sha=sha(out/'ROOT_RECEIPT.json'),artificial_forced_disconnect=True)
    put(out/'tape.json',q)
    (out/'tape.txt').write_text('12\n'+''.join(f"{v['a']} {v['b']} {0 if v['layer']=='legacy' else 1}\n" for v in z))
    receipts=get(out/'ROOT_RECEIPT.json');receipts.pop('stage')
    put(out/'TAPE_RECEIPT.json',dict(receipts,tape_sha=sha(out/'tape.json'),tape_table_sha=sha(out/'tape.txt'),
        no_predictions_computed=True,artificial_forced_disconnect=True))
    record_score(probe,inp,snap,out)
    o=verify(inp,snap,out);assert o['disconnected']>=1 and table(out/'truth.csv')[0]['legal']=='0'
    return o

def main():
    p=argparse.ArgumentParser();p.add_argument('observer',type=Path);p.add_argument('probe',type=Path);p.add_argument('out',type=Path)
    args=p.parse_args();obs=args.observer.resolve();probe=args.probe.resolve()
    O=args.out.resolve();O.mkdir(exist_ok=False)
    checks=[];runs=[]
    schemes=(('grid','natural',7,6,7,False,'grid'),('seam','natural',8,5,6,False,'seam'),
             ('tight','capacity',6,5,5,True,'grid'))
    for name,role,nx,ny,D,tight,mode in schemes:
        a=O/name;a.mkdir()
        inp,snap,out=a/'input.txt',a/'snapshot.txt',a/'stages'
        n,D0=grid(inp,nx,ny,D,tight,mode);assert D0==D
        with inp.open('rb') as f,snap.open('xb') as z,(a/'observer.stdout.note').open('xb') as e:
            subprocess.run([obs],stdin=f,stdout=z,stderr=e,check=True)
        full_synthetic(probe,inp,snap,out)
        result=verify(inp,snap,out);checks.append(dict(name=name,**result))
        runs.append((name,role,n,D,out))
    # Two cut links offer at most one unique swap: the real tape must STOP
    # without curve-fitting or proceeding to any score. Then independently
    # force a physically disconnecting swap as a labelled artificial negative.
    a=O/'two-link-negative';a.mkdir();inp=a/'input.txt';snap=a/'snapshot.txt'; q=a/'underpowered'
    grid(inp,8,5,6,False,'cut')
    with inp.open('rb') as f,snap.open('xb') as z,(a/'observer.stdout.note').open('xb') as e:
        subprocess.run([obs],stdin=f,stdout=z,stderr=e,check=True)
    q.mkdir();freeze_roots(inp,snap,q)
    try:fixed_tape(inp,snap,q/'ROOT_RECEIPT.json',q)
    except ValueError as e:
        assert 'cut tape too few' in str(e)
        put(q/'STOP_EXPECTED.json',dict(reason=str(e),no_scored_candidate=True))
    else:raise AssertionError('two-link exact underpower must be stopped')
    assert not (q/'predict.csv').exists() and not (q/'truth.csv').exists()
    checks.append(dict(name='forced_disconnect',**forced_negative(probe,inp,snap,O/'forced_disconnect')))
    # Receipt attack test on derived copy only. No old or sealed stream is edited.
    a=O/'grid';src=a/'stages';bad=O/'tamper_copy'
    shutil.copytree(src,bad)
    with (bad/'predict.csv').open('ab') as f:f.write(b'\n')
    try:assert_chain(a/'input.txt',a/'snapshot.txt',bad,True)
    except AssertionError:pass
    else:raise AssertionError('tampered predictions were accepted as a truth prerequisite')
    shutil.rmtree(bad)
    units=evaluate(runs)
    # Pure hand checks for failed thresholds and tie scoring.
    hand=[dict(id=0,legal=1,truth=-420,A=-400,Arot=50,B=-2,C=1),
          dict(id=1,legal=1,truth=430,A=-2,Arot=-7,B=2,C=1),
          dict(id=2,legal=0)]
    test=pack(hand,20,5,0)
    assert test['qualifying']==1 and test['arms']['C']['rank_penalty']==1 and test['arms']['C']['choice']==-1
    assert test['arms']['Arot']['rank_penalty']==2 and test['arms']['Arot']['false_accept']==1
    put(O/'SYNTHETIC_CHECKS.json',dict(checks=checks,metadata_only_roots=True,
       receipt_tamper_rejected=True,underpowered_tape_rejected=True,metric_qa_passed=True,artifact_scope='synthetic, not score nor wall time'))
    put(O/'METRIC_QA_ONLY.json',jsonable(units))
    for p0 in checks:print(p0['name'],p0['legal'],p0['disconnected'],'whole Floyd and weighted hypotheses match (QA)')
if __name__=='__main__':main()
