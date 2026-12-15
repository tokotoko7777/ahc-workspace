#!/usr/bin/env python3
"""Verify official query responses by an independent, integer-distance Kruskal."""
import argparse,csv,subprocess,re,hashlib,sys
from itertools import combinations
from math import isqrt
from pathlib import Path
from independent import score

def expected(pos, query):
    ids=sorted(query)
    parent=list(range(len(ids)))
    def root(i):
        while parent[i]!=i:i=parent[i]
        return i
    def length(a,b):
        x,y=pos[a];u,v=pos[b]
        return isqrt((x-u)**2+(y-v)**2)
    tree=[]
    for d,a,b,i,j in sorted((length(ids[i],ids[j]),ids[i],ids[j],i,j)
                      for i,j in combinations(range(len(ids)),2)):
        ri,rj=root(i),root(j)
        if ri!=rj:
            parent[ri]=rj;tree.append((a,b))
    assert len(tree)==len(ids)-1
    return tuple(q for ab in sorted(tree) for q in ab)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('tester',type=Path);p.add_argument('solver',type=Path)
    p.add_argument('cases',type=Path);p.add_argument('meta',type=Path)
    p.add_argument('out',type=Path);p.add_argument('--count',type=int)
    a=p.parse_args()
    with a.out.open('w',newline='') as f:
        w=csv.writer(f,lineterminator='\n');w.writerow(['file','seed','who','query_edges','queries','score','sha','exact_group_trees'])
        total=0
        for j,r in enumerate(csv.DictReader(a.meta.open())):
            if a.count is not None and j>=a.count:break
            raw=(a.cases/(r['file']+'.txt')).read_bytes()
            n=int(raw.split(maxsplit=1)[0]);pos=[tuple(map(int,d.split())) for d in raw.splitlines()[-n:]]
            run=subprocess.run([a.tester.resolve(),sys.executable,Path(__file__).with_name("response_proxy.py").resolve(),a.solver.resolve()],input=raw,capture_output=True,check=True,timeout=2.8)
            trace=re.findall(rb'^DOT_QUERY (.*?)$',run.stderr,re.M)
            official=re.findall(rb'^Score = (\d+)$',run.stderr,re.M)
            actual=score(raw,run.stdout)
            assert official==[str(actual['score']).encode()]
            lines=run.stdout.splitlines()
            qs=lines[:lines.index(b'!')]
            assert len(qs)==len(trace)==actual['queries']
            edges=0
            for text,ans in zip(qs,trace,strict=True):
                assert expected(pos,map(int,text.split()[2:]))==tuple(map(int,ans.split())),(r['file'],text,ans)
                edges+=len(ans.split())//2
            asked={tuple(sorted(map(int,text.split()[2:]))) for text in qs}
            n,m,quota,L,W,*tokens=map(int,raw.split())
            counts=tokens[:m]
            at=lines.index(b'!')+1
            tested=0
            for nn in counts:
                group=tuple(sorted(map(int,lines[at].split())))
                roads=[]
                for text in lines[at+1:at+nn]:
                    u,v=sorted(map(int,text.split()));roads.append((u,v))
                at+=nn
                if 3<=nn<=L:
                    assert group in asked,(r['file'],group)
                    exact=expected(pos,group)
                    got=tuple(v for edge in sorted(roads) for v in edge)
                    assert exact==got,(r['file'],group,exact,got)
                    tested+=1
            w.writerow([r['file'],r['seed'],a.solver.name,edges,len(qs),actual['score'],hashlib.sha256(run.stdout).hexdigest(),tested])
            total+=len(qs)
        print('exact official responses checked:',total)
if __name__=='__main__':main()
