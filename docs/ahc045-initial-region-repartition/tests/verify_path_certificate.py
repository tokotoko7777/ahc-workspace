#!/usr/bin/env python3
"""Post-process generated tests. This file has no solver or query dependency."""
import csv,itertools,json,math,random
from pathlib import Path
import sys
def mst(ids,xy):
    p={a:a for a in ids}
    def root(a):
        if p[a]!=a:p[a]=root(p[a])
        return p[a]
    def w(a,b):return math.isqrt((xy[a][0]-xy[b][0])**2+(xy[a][1]-xy[b][1])**2)
    z=[]
    for length,a,b in sorted((w(a,b),a,b) for a,b in itertools.combinations(sorted(ids),2)):
        x,y=root(a),root(b)
        if x!=y:p[x]=y;z.append((a,b,length))
    return z
def test():
    r=random.Random(45725);actions=cases=equal=0
    for _ in range(35000):
        n=r.randrange(2,13);k=r.randrange(1,6)
        xy=[(r.randrange(25),r.randrange(25)) for _ in range(n+k)]
        ids=list(range(n));tree=mst(ids,xy);cases+=1
        for a,b,old in tree:
            # Either endpoint may be replaced only if it is a leaf before the move.
            for v,w in ((a,b),(b,a)):
                if sum(w in (u,t) for u,t,_ in tree)!=1:continue
                q=[v,w]+list(range(n,n+k))
                sub=mst(q,xy);adj={v:[] for v in q}
                for hi,lo,z in sub:
                    adj[hi].append((lo,z));adj[lo].append((hi,z))
                par={}
                def dfs(u,p):
                    for v,z in adj[u]:
                        if v!=p:par[v]=(u,z);dfs(v,u)
                dfs(v,-1)
                if par[w][0]==v:continue
                s=w
                while par[s][0]!=v:s=par[s][0]
                assert s>=n
                repl=par[s][1]
                assert repl<=old
                truth=sum(z for _,_,z in mst([s if i==w else i for i in ids],xy))
                assert truth<=sum(z for _,_,z in tree)
                equal+=truth==sum(z for _,_,z in tree)
                actions+=1
    # Deliberate floor/tie counterexample: canonical absence cannot imply strictly shorter.
    xy=[(0,0)]*3
    assert mst([0,1,2],xy)==[(0,1,0),(0,2,0)]
    assert mst([1,2],xy)[0][2]==mst([0,1],xy)[0][2]==0
    print(f'{cases} integer-coordinate test trees, {actions} certificate operations, {equal} tied random improvements; explicit zero-distance tie passed')
def actual(case_dir,result):
    cert={}
    cache={}
    for r in csv.DictReader(Path(result).open()):
        found=[x.split()[1:] for x in r['diag'].split('; ') if x.startswith('LATEACTION ')]
        if not found:continue
        arm=r['arm'];v=cert.setdefault(arm,dict(actions=0,pair=0,larger=0,tie=0,gain=0,groups=0,best=0))
        # CSV alone does not contain original/final group memberships.
        # The kernel runner below stores the reference and counterfactual patch for actual cases.
        v['groups']+=1
        for a,b,incoming,outgoing,size,why in (list(map(int,z)) for z in found):
            v['actions']+=1;v['pair']+=size==2;v['larger']+=size>2
    print(json.dumps(cert,indent=2))
if __name__=='__main__':
    if len(sys.argv)==1:test()
    else:actual(*sys.argv[1:])
