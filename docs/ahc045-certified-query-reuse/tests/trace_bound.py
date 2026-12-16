"""Fresh development diagnostics: solver first, then truth for local upper bounds only."""
import csv,hashlib,json,math,subprocess,sys
from pathlib import Path
from collections import defaultdict
from functools import lru_cache
from itertools import combinations
from independent import score
from verify_path_certificate import mst
root=Path(__file__).resolve().parent.parent
dest=root/'results/trace'
dest.mkdir(exist_ok=True)
out=[]
for split in sys.argv[1:]:
    d=root/'dev'/split
    for row in csv.DictReader((d/'meta.csv').open()):
        data=(d/'in'/(row['file']+'.txt')).read_bytes()
        r=subprocess.run([root/'official/tester',root/'bin/trace'],input=data,capture_output=True,check=True,timeout=2.8)
        check=score(data,r.stdout)
        assert any(f'Score = {check["score"]}'.encode()==x for x in r.stderr.splitlines())
        groups={};know={};candidates=defaultdict(list);probes=defaultdict(list);chosen={};used_s=set();qmeta=[];entered=[]
        for line in r.stderr.decode().splitlines():
            tag,*z=line.split()
            if tag=='D2GROUP':
                g,n,*v=map(int,z);groups[g]=tuple(v[:n]);know[g]=list(zip(v[n::2],v[n+1::2],strict=True))
            elif tag=='D2OFFER':
                A,B,u,w,why=map(int,z[:5]);candidates[B].append((A,u,w,why,float(z[5])))
            elif tag=='D2QUERY':
                A,B,u,v,w=map(int,z[:5]);probes[B].append((A,u,v,w,float(z[5])))
            elif tag=='D2META':qmeta=list(map(int,z))
            elif tag=='D2ENTER':entered=list(map(int,z))
            elif tag=='LATEACTION':
                A,B,u,w,n,why=map(int,z);assert B not in chosen
                chosen[B]=(A,u,w,why);used_s.add(A)
        # Parse coordinates only after the interactive solver is finished.
        N,M,Q,L,W=map(int,data.splitlines()[0].split())
        xy=[tuple(map(int,line.split())) for line in data.splitlines()[N+2:]]
        assert len(xy)==N
        @lru_cache(None)
        def tree(S):return tuple(mst(S,xy))
        @lru_cache(None)
        def length(S):return sum(v for _,_,v in tree(S))
        def dist(u,v):return math.isqrt((xy[u][0]-xy[v][0])**2+(xy[u][1]-xy[v][1])**2)
        counts=dict(groups=len(groups),known_groups=0,with_pair=0,pairs=0,compatible_free=0,
            absolute_upper=0,after_single_upper=0,relative_through_old=0,augment=0,aug_gain=0,
            simultaneous_fit=0,simultaneous_gain=0,new_q_pair_examined=0,new_q_pair_direct=0,
            new_q_pair_unseen=0,new_q_pair_upper=0,new_q_pair_caps=0)
        aug=[]
        for B,S in groups.items():
            base=length(tuple(sorted(S)))
            E=know[B]
            deg=defaultdict(int)
            for x,y in E:deg[x]+=1;deg[y]+=1
            anchors={u:v for x,y in E for u,v in [(x,y),(y,x)] if deg[u]==1}
            offers={k:w for k,w in sorted([((A,u,v),float(score)) for A,u,v,why,score in candidates[B]],key=lambda z:z[1])}
            for A,u,w in offers:
                assert w in anchors and dist(u,anchors[w])<=dist(w,anchors[w])
            if offers:counts['known_groups']+=1
            def eligible(j,k):
                A,u,w=j;X,s,t=k
                return A!=X and u!=s and w!=t and anchors[w] not in [w,t] and anchors[t] not in [w,t]
            def after(seq):
                change={w:u for A,u,w in seq}
                return length(tuple(sorted(change.get(v,v) for v in S)))
            single_gain=max([0]+[base-after([z]) for z in offers])
            strict=chosen[B][:3] if B in chosen else None
            current=base-after([strict]) if strict else 0
            best=0;op=0
            for j,k in combinations(offers,2):
                if not eligible(j,k):continue
                op+=1
                gain=base-after([j,k])
                assert gain>=0
                best=max(best,gain)
                if strict and strict in [j,k]:
                    other=k if j==strict else j
                    if other[0] not in used_s:
                        counts['compatible_free']+=1
                        dg=gain-current
                        if dg>0:aug.append((dg,B,*other))
            counts['pairs']+=op;counts['with_pair']+=bool(op)
            counts['absolute_upper']+=max(best,single_gain)
            counts['after_single_upper']+=max(0,best-single_gain)
            counts['relative_through_old']+=max(best,single_gain)-current
            if B in chosen and op:
                counts['simultaneous_fit']+=1
                counts['simultaneous_gain']+=max(best,current)-current
            possible=[]
            for j,k in combinations(probes[B],2):
                A,u,v,w,jp=j; H,x,y,z,kp=k
                if not eligible((A,u,w),(H,x,z)):continue
                ll=tuple(sorted({u,v,w,x,y,z}))
                if len(ll)>L:continue
                possible.append((jp+kp,j,k,ll))
            strong=0
            for _,j,k,ll in sorted(possible,reverse=True)[:4]:
                counts['new_q_pair_examined']+=1
                adj=defaultdict(list)
                for x,y,_ in tree(ll):adj[x].append(y);adj[y].append(x)
                def reaches(leaf,anchor,incoming):
                    par={anchor:None};queue=[anchor]
                    for v in queue:
                        for u in adj[v]:
                            if u not in par:par[u]=v;queue.append(u)
                    i=leaf
                    while par[i]!=anchor:i=par[i]
                    return i==incoming
                A,u,v,w,_=j;H,x,y,z,_=k
                if reaches(w,v,u) and reaches(z,y,x):
                    assert dist(v,u)<=dist(v,w) and dist(y,x)<=dist(y,z)
                    counts['new_q_pair_direct']+=1
                    counts['new_q_pair_unseen']+=((A,u,w) not in offers or (H,x,z) not in offers)
                    gain=base-after([(A,u,w),(H,x,z)])
                    assert gain>=0
                    strong=max(strong,gain)
            counts['new_q_pair_upper']+=max(strong,single_gain)-single_gain
            counts['new_q_pair_caps']+=strong>single_gain
        use_h=set();use_A=set()
        for g,B,A,*_ in sorted(aug,reverse=True):
            if B in use_h or A in use_A:continue
            use_h.add(B);use_A.add(A)
            counts['aug_gain']+=g
            counts['augment']+=1
        record=dict(split=split, seed=row['seed'],input_sha=hashlib.sha256(data).hexdigest(),
                    m=M,l=L,w=W,absolute=check['score'],queries=check['queries'],qmeta=qmeta,entered=entered,**counts)
        out.append(record)
        (dest/(row['seed']+'.json')).write_text(json.dumps(dict(record=record,trace=r.stderr.decode().splitlines(),out_hash=hashlib.sha256(r.stdout).hexdigest()),separators=(',',':'))+'\n')
        (dest/'summary.json').write_text(json.dumps(out,indent=2)+'\n')
        print(split,row['file'],counts['with_pair'],counts['aug_gain'],counts['new_q_pair_direct'],flush=True)
