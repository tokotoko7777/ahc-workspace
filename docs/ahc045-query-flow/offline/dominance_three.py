"""After scoring, audit additional safe equal-quota cuts on existing replies.
Compare different evidence rules on the same observed tapes. No solver reads
this program, and no result here is a published score or the true optimum.
"""
import csv,gzip,hashlib,itertools,json,math,sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'tests'))
from verify_path_certificate import mst
R=Path.cwd()
edge=lambda u,v:(u,v) if u<v else (v,u)
def dominates(new,old,leq):
    found={}
    def aug(b,seen):
        for a in old:
            if a in seen or not leq(b,a):continue
            seen.add(a)
            if a not in found or aug(found[a],seen):
                found[a]=b;return True
        return False
    return all(aug(b,set()) for b in new)
def study(P,r):
    split=P.stem.split('-',1)[1];k=r['file'];root=Path('dev')/split
    I=(root/'in'/(k+'.txt')).read_bytes()
    O=gzip.decompress((Path('raw')/P.stem/(k+'-triple.out.gz')).read_bytes())
    assert hashlib.sha256(I).hexdigest()==r['input_sha'] and hashlib.sha256(O).hexdigest()==r['output_sha']
    lines=I.splitlines();n,m,_,L,_=map(int,lines[0].split())
    size=list(map(int,lines[1].split()))
    pos=[tuple(map(int,t.split())) for t in lines[n+2:]]
    box=[tuple(map(int,t.split())) for t in lines[2:2+n]]
    seq=O.splitlines();q=seq.index(b'!')
    S=[set(map(int,t.split()[2:])) for t in seq[:q]]
    G=[];T=[];own={}
    off=q+1
    for h,z in enumerate(size):
        u=set(map(int,seq[off].split()));G.append(u)
        T.append({edge(*map(int,text.split())) for text in seq[off+1:off+z]})
        for v in u:own[v]=h
        off+=z
    triples=[];snips={}
    for i,U in enumerate(S):
        whole=sorted(h for h in {own[u] for u in U} if G[h]<=U)
        if len(whole)<3:continue
        ans={(u,v) for u,v,_ in mst(U,pos)}
        snips[i]=ans
        for ids in itertools.combinations(whole,3):
            P=set.union(*(G[b] for b in ids))
            A={e for e in ans if set(e)<=P}
            if len(P)>=4 and len(A)+1==len(P):
                triples.append((i,ids,P,A))
    if not triples:return dict(split=split,file=k,eligible=0,extra=0,strict=0,spare=0,saving=0)
    all_old=set.union(*(T[h] for _,B,_,_ in triples for h in B))
    idx=defaultdict(set)
    for a,b in all_old:idx[a].add(b)
    seen=defaultdict(set)
    for j,V in enumerate(S):
        interested=[(a,b) for a in V for b in V&idx[a]]
        if not interested:continue
        A=snips.get(j)
        if A is None:A={(u,v) for u,v,_ in mst(V,pos)}
        links=defaultdict(list)
        for a,b in A:links[a].append(b);links[b].append(a)
        for a,b in interested:
            if (a,b) in A:continue
            todo=[(a,-1,())]
            for u,p,path in todo:
                if u==b:seen[a,b].update(path);break
                for v in links[u]:
                    if v!=p:todo.append((v,u,path+(edge(u,v),)))
    def nominal(P):
        u,v=P;b=box[u];c=box[v]
        return math.hypot((b[0]+b[1]-c[0]-c[1])*.5,(b[2]+b[3]-c[2]-c[3])*.5)
    def order(P,Q):
        if P==Q or P in seen[Q]:return True
        a,b=map(lambda x:box[x],P);c,d=map(lambda x:box[x],Q)
        X=max(a[1]-b[0],b[1]-a[0]);Y=max(a[3]-b[2],b[3]-a[2])
        u=max(0,c[0]-d[1],d[0]-c[1]);v=max(0,c[2]-d[3],d[2]-c[3])
        return math.isqrt(X*X+Y*Y)<=math.isqrt(u*u+v*v)
    def dist(P):
        a,b=map(lambda u:pos[u],P)
        return math.isqrt((a[0]-b[0])**2+(a[1]-b[1])**2)
    count=0;certain=0;good=0;offers=[]
    for j,H,U,E in triples:
        F=set.union(*(T[h] for h in H))
        target=sorted(size[h] for h in H)
        choice=None
        for x,y in itertools.combinations(sorted(E),2):
            a,b=sorted(own[u] for u in x);c,d=sorted(own[u] for u in y)
            if a!=b and c!=d and (a,b)!=(c,d):continue  # previous simple proof
            M=E-{x,y}
            if M==F:continue
            adj=defaultdict(list)
            for a,b in M:adj[a].append(b);adj[b].append(a)
            left=set(U);have=[]
            while left:
                u=left.pop();walk=[u]
                for v in walk:
                    for p in adj[v]:
                        if p in left:left.remove(p);walk.append(p)
                have.append(len(walk))
            if sorted(have)!=target:continue
            count+=1
            old=F-M;new=M-F
            assert len(old)==len(new)
            if not dominates(sorted(new),sorted(old),order):continue
            certain+=1
            proxy=sum(map(nominal,old))-sum(map(nominal,new))
            savings=sum(map(dist,old))-sum(map(dist,new))
            assert savings>=0
            good+=savings>0
            rank=(proxy,-j,tuple(sorted(M)))
            if choice is None or rank>choice[0]:choice=(rank,savings,H)
        if choice is not None:offers.append(choice)
    used=set();saving=0;w=0;number=0
    for _,v,H in sorted(offers,reverse=True):
        if not used.isdisjoint(H):continue
        used.update(H);saving+=v;w+=v>0;number+=1
    return dict(split=split,file=k,eligible=count,extra=certain,strict=good,spare=number,saving=saving)
out=[]
for p in sorted(Path('results').glob('q3-v3_*.csv')):
    for r in csv.DictReader(p.open()):
        if r['arm']=='triple':out.append(study(p,r))
assert len(out)==39
with open('results/dominance-three-offline.csv','w') as f:
    w=csv.DictWriter(f,fieldnames=list(out[0]),lineterminator='\n');w.writeheader();w.writerows(out)
print({k:sum(o[k] for o in out) for k in list(out[0])[2:]})
