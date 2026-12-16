#!/usr/bin/env python3
import argparse, csv, pathlib, re, tempfile, subprocess, time, hashlib
from collections import deque
from statistics import median
def parse(case):
    lines=case.split()
    t,h,w,i0=map(int,lines[:4])
    adj=[[] for _ in range(h*w)]
    at=4
    def link(a,b):
        adj[a].append(b); adj[b].append(a)
    for i in range(h-1):
        row=lines[at];at+=1
        assert len(row)==w
        for j,b in enumerate(row):
            if b==48:link(i*w+j,(i+1)*w+j)
    for i in range(h):
        row=lines[at];at+=1
        assert len(row)==w-1
        for j,b in enumerate(row):
            if b==48:link(i*w+j,i*w+j+1)
    k=int(lines[at]);at+=1
    crops=list(zip(map(int,lines[at::2]),map(int,lines[at+1::2]),strict=True))
    assert len(crops)==k
    return t,h,w,i0*w,adj,crops

def replay(case,out):
    t,h,w,root,adj,crops=parse(case)
    n=h*w
    val=list(map(int,out.split()))
    assert val and len(val)==1+4*val[0] and 0<=val[0]<=len(crops)
    begins=[[] for _ in range(t+1)]
    ends=[[] for _ in range(t+1)]
    seen=set()
    area=early=0
    for k,r,c,p in zip(val[1::4],val[2::4],val[3::4],val[4::4],strict=True):
        assert 1<=k<=len(crops) and k not in seen and 0<=r<h and 0<=c<w
        s,d=crops[k-1]
        assert 1<=p<=s<d<=t
        begins[p].append((r*w+c,k))
        ends[d].append((r*w+c,k))
        seen.add(k)
        early+=p<s
        area+=d-s+1
    occ=[0]*n
    for day in range(1,t+1):
        # Build the free spanning tree *before* planting, then replay in decreasing
        # depth and explicitly verify each chosen path remains empty at that point.
        if begins[day]:
            depth=[-1]*n
            par=[-1]*n
            free=deque()
            if occ[root]==0:
                depth[root]=0;free.append(root)
            while free:
                v=free.popleft()
                for u in adj[v]:
                    if not occ[u] and depth[u]<0:
                        depth[u]=depth[v]+1; par[u]=v;free.append(u)
            for v,k in sorted(begins[day],key=lambda x:-depth[x[0]]):
                assert depth[v]>=0 and not occ[v],("plant",day,v,k)
                z=v
                while z!=root:
                    assert not occ[z]
                    z=par[z]
                assert not occ[root]
                occ[v]=k
        if ends[day]:
            due=dict(ends[day])
            assert len(due)==len(ends[day])
            for u,k in due.items():
                assert occ[u]==k
            # Open due cells one by one when the growing accessible component
            # reaches them. Existing crops that are not due can never be crossed.
            q=deque([root])
            visited=set()
            while q:
                v=q.popleft()
                if v in visited:continue
                visited.add(v)
                if occ[v]:
                    if v not in due:continue
                    assert due.pop(v)==occ[v]
                    occ[v]=0
                q.extend(adj[v])
            assert not due,("harvest",day,due)
    assert not any(occ)
    return 10**6*area//(t*h*w),area,early,len(seen)

def record(inputs, fn, binary, judge, tmp):
    inp=inputs/fn
    case=inp.read_bytes()
    start=time.monotonic()
    p=subprocess.run([binary],input=case,capture_output=True,check=True,timeout=2.5)
    seconds=time.monotonic()-start
    assert seconds<2,(inp,seconds,p.stderr)
    value,area,early,planted=replay(case,p.stdout)
    path=tmp/'out.txt'
    path.write_bytes(p.stdout)
    q=subprocess.run([judge,inp,path],cwd=tmp,capture_output=True,check=True,timeout=5)
    m=re.fullmatch(rb"Score = (\d+)\s*",q.stdout)
    assert m and int(m[1])==value,(inp,binary,value,q.stdout,q.stderr)
    m=re.search(rb'^GATE (\d+) (\d+) (\d+) (\d+)',p.stderr,re.M)
    if m:assert int(m[3])==area and not int(m[4]),(inp,binary,area,p.stderr)
    return dict(score=value,area=area,early=early,planted=planted,seconds=f'{seconds:.6f}',
                input_sha256=hashlib.sha256(case).hexdigest(),
                output_sha256=hashlib.sha256(p.stdout).hexdigest(),
                diagnostics=p.stderr.decode().strip().replace('\n',';'))
def main():
    p=argparse.ArgumentParser()
    p.add_argument('judge',type=pathlib.Path)
    p.add_argument('inputs',type=pathlib.Path)
    p.add_argument('seeds',type=pathlib.Path)
    p.add_argument('output',type=pathlib.Path)
    p.add_argument('binaries',nargs='+')
    p.add_argument('--shard',type=int,default=0)
    p.add_argument('--shards',type=int,default=1)
    a=p.parse_args()
    arms=[(k,pathlib.Path(v).resolve()) for k,v in (s.split('=',1) for s in a.binaries)]
    seeds=[int(s) for s in a.seeds.read_text().split()]
    fields='index seed arm score area early planted seconds input_sha256 output_sha256 diagnostics'.split()
    with a.output.open('w',newline='') as file, tempfile.TemporaryDirectory() as t:
        writer=csv.DictWriter(file,fieldnames=fields,lineterminator='\n');writer.writeheader()
        for j in range(a.shard,len(seeds),a.shards):
            for arm,binary in arms[::(-1 if j%2 else 1)]:
                r=record(a.inputs.resolve(),f'{j:04}.txt',binary,a.judge.resolve(),pathlib.Path(t))
                writer.writerow(dict(index=j,seed=seeds[j],arm=arm,**r))
                file.flush()
            if j%40<a.shards: print(f'{j} OK',flush=True)
if __name__=='__main__':main()
