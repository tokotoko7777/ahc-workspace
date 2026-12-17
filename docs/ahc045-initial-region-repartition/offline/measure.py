#!/usr/bin/env python3
"""Independent post-solver diagnostic. True coordinates never enter a candidate."""
from pathlib import Path
import sys,subprocess,collections,math,json,csv
p=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(p/'tests'))
from verify_path_certificate import mst
from independent import score
split=sys.argv[1]
d=p/'results'/split
def edges_cost(T,xy):
    return sum(math.isqrt((xy[u][0]-xy[v][0])**2+(xy[u][1]-xy[v][1])**2) for u,v in T)
with (d/'decomposition.jsonl').open('w') as out:
    for base in map(json.loads,(d/'baseline.jsonl').open()):
        f=p/'dev'/split/'in'/(base['file']+'.txt')
        tr=d/(base['file']+'.out')
        data=f.read_bytes();raw=tr.read_bytes();assert score(data,raw)['score']==base["score"]
        n,m,q,l,w,*rest=map(int,data.split())
        sizes=rest[:m]
        coords=list(zip(rest[m+n*4::2],rest[m+n*4+1::2],strict=True))
        assert len(coords)==n
        t=subprocess.run([p/'bin/offline_truth',f,tr],capture_output=True,check=True,text=True,timeout=25)
        lines=t.stdout.splitlines()
        mn,fixed,pre,swaps,blocks,feasible,attempts,changed,repart,work=map(int,lines[0].split())
        assert len(lines)==m+2
        C=list(map(int,lines[1].split()))
        areas=[list(map(int,x.split())) for x in lines[2:]]
        assert list(map(len,areas))==sizes and sorted(u for A in areas for u in A)==list(range(n))
        tree0=mst(range(n),coords)
        assert len(tree0)==n-1
        assert mn==sum(z for a,b,z in tree0[:n-m])
        trace=raw.splitlines();pos=trace.index(b'!')+1
        sizes_sum=collections.defaultdict(lambda:[0,0,0,0,0])
        before_ind=[];after_ind=[]
        count_changed=0
        owner0={};owner1={}
        for i,(k,D) in enumerate(zip(sizes,areas,strict=True)):
            A=tuple(map(int,trace[pos].split()))
            E=[tuple(map(int,trace[pos+j].split())) for j in range(1,k)]
            pos+=k
            bk=edges_cost(E,coords)
            fc=sum(z for u,v,z in mst(A,coords)); ic=sum(z for u,v,z in mst(D,coords))
            assert fc==C[i] and fc<=bk
            before_ind.append(bk);after_ind.append(ic)
            assert len(A)==len(set(A))==k
            for a in A:owner0[a]=i
            for a in D:owner1[a]=i
            count_changed+=set(A)!=set(D)
            label="1" if k==1 else "2_4" if k<=4 else "5_15" if k<=15 else "16_39" if k<40 else "40_plus"
            row=sizes_sum[label]
            for j,z in enumerate([1,k,bk,fc,ic]):row[j]+=z
        assert pos==len(trace) and fixed==sum(C) and feasible==sum(after_ind)
        assert sum(before_ind)==base["score"]
        assert mn<=feasible<=fixed<=base["score"]
        out.write(json.dumps(dict(split=split,n=n,m=m,l=l,w=w,seed=base['seed'],file=base['file'],
              incumbent=base["score"],fixed_mst=fixed,repartition_feasible=feasible,mst_relaxed_min=mn,
              from_construction=pre,after_single=swaps,after_region=blocks,groups_changed=count_changed,
              cities_changed=sum(owner0[a]!=owner1[a] for a in range(n)),attempts=attempts,accepted=changed,
              regions_accepted=repart,prim_work=work,group_size_bands=sizes_sum))+'\n')
        out.flush()
