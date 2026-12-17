"""Post-solver counterfactual: existing real replies only, no new official calls.
Selection below uses centres and the already observable trees. Read true weights
only to audit reply identities and the difference of feasible outputs afterwards.
"""
from pathlib import Path
import csv,gzip,json,itertools,hashlib,math,sys
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'tests'))
from verify_path_certificate import mst
from independent import score
R=Path.cwd()
def measure(path,r):
    split=path.stem.split('-',1)[1];f=r['file'];base=R/'dev'/split
    data=(base/'in'/(f+'.txt')).read_bytes()
    out=gzip.decompress((R/'raw'/path.stem/(f+'-triple.out.gz')).read_bytes())
    assert hashlib.sha256(data).hexdigest()==r['input_sha'] and hashlib.sha256(out).hexdigest()==r['output_sha']
    line=data.splitlines()
    n,m,_,L,w=map(int,line[0].split())
    sizes=list(map(int,line[1].split()));xy=[tuple(map(int,s.split())) for s in line[n+2:]]
    boxes=[tuple(map(int,s.split())) for s in line[2:n+2]]
    def nominal(e):
        a,b=e;x,y,z,w=boxes[a];u,v,i,j=boxes[b]
        return math.hypot((x+y-u-v)*.5,(z+w-i-j)*.5)
    t=out.splitlines();qn=t.index(b'!');qs=[set(map(int,r.split()[2:])) for r in t[:qn]]
    G=[];E=[];own={}
    j=qn+1
    for i,z in enumerate(sizes):
        G.append(set(map(int,t[j].split())));E.append([tuple(sorted(map(int,s.split()))) for s in t[j+1:j+z]]);j+=z
        for a in G[-1]:own[a]=i
    assert len(G)==m and len(own)==n and j==len(t)
    def parts(S,C):
        q={a:[] for a in S}
        for a,b in C:q[a].append(b);q[b].append(a)
        left=set(S);answer=[]
        while left:
            p=left.pop();stk=[p];pp={p}
            while stk:
                a=stk.pop()
                for v in q[a]:
                    if v in left:left.remove(v);stk.append(v);pp.add(v)
            answer.append(pp)
        return answer
    def cost_of(es):
        return sum(math.isqrt((xy[u][0]-xy[v][0])**2+(xy[u][1]-xy[v][1])**2) for u,v in es)
    exact=0;has=0;queries_considered=0;offers=[]
    oracle_calls=0
    for qi,S in enumerate(qs):
        owners=sorted({own[i] for i in S if G[own[i]]<=S})
        if len(owners)<3:continue
        # Recreate the judge's known reply. Its edge list, not its hidden
        # lengths, is used to form all possible moves and pick one per triple.
        reply=[(a,b) for a,b,_ in mst(S,xy)];oracle_calls+=1
        branches={tuple(H) for H in itertools.combinations(owners,3)}
        for A in sorted(branches):
            S0=set.union(*(G[i] for i in A))
            if len(S0)<4:continue
            queries_considered+=1
            C=[(u,v) for u,v in reply if u in S0 and v in S0]
            if len(C)+1!=len(S0):continue
            exact+=1
            ks=[sizes[i] for i in A];base=sum(nominal(e) for i in A for e in E[i])
            best=None
            for e,f in itertools.combinations(C,2):
                a,b=sorted(own[u] for u in e);c,d=sorted(own[u] for u in f)
                if a==b or c==d or (a,b)==(c,d):continue
                rem=[u for u in C if u not in (e,f)]
                z=parts(S0,rem);assert len(z)==3
                for P in itertools.permutations(z):
                    if [len(s) for s in P]!=ks or all(G[i]==s for i,s in zip(A,P)):continue
                    overlap=sum(len(G[i]&s) for i,s in zip(A,P))
                    v=base-sum(nominal(e) for e in rem)
                    rank=(v,overlap,-qi,tuple(tuple(sorted(s)) for s in P))
                    if best is None or rank>best[0]:best=(rank,A,P,rem)
            if best is not None:has+=1;offers.append(best)
    offers.sort(key=lambda t:t[0],reverse=True)
    used=set();gains=[];positive=0
    for v,A,P,T in offers:
        if not used.isdisjoint(A):continue
        used.update(A)
        assert sorted(len(U) for U in P)==sorted(sizes[i] for i in A)
        old=cost_of([e for i in A for e in E[i]])
        new=cost_of(T);assert new<=old
        gains.append(old-new);positive+=new<old
    assert score(data,out)['score']==int(r['score'])
    return dict(split=split,file=f,n=n,l=L,q=qn,oracle_calls=oracle_calls,offers=queries_considered,connected=exact,feasible=has,disjoint=len(gains),strict=positive,distance_saved=sum(gains))
rows=[]
for path in sorted((R/'results').glob('q3-v3_*.csv')):
    for row in csv.DictReader(path.open()):
        if row['arm']=='triple':rows.append(measure(path,row))
assert len(rows)==39
with open('results/passive-three-offline.csv','w') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
print({k:sum(z[k] for z in rows) for k in list(rows[0])[4:]})
