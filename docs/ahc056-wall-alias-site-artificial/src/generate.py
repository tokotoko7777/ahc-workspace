"""Generate only the finite registered artificial goal catalogue, before compiling."""
import hashlib,itertools,json,sys
from collections import deque
from pathlib import Path

DIR=(( -1,0),(1,0),(0,-1),(0,1))
V=tuple((r,c) for r in range(3) for c in range(3))
def id(p):return 3*p[0]+p[1]
def edge(a,b):return tuple(sorted((id(a),id(b))))
def chain(a):return [edge(p,q) for p,q in zip(a,a[1:])]
def patterns():
    yield ("h-tree",(1,0),chain([(1,c) for c in range(3)])+
           sum([chain([(r,c) for r in range(3)]) for c in range(3)],[]))
    yield ("outer-ring",(0,0),chain([(0,0),(0,1),(0,2),(1,2),(2,2),(2,1),(2,0),(1,0),(0,0)])
           +[edge((1,0),(1,1))])
    yield ("elbow-tree",(1,1),chain([(0,0),(0,1),(0,2),(1,2),(2,2),(2,1),(2,0),(1,0)])
           +[edge((2,1),(1,1))])
def type_signature(s,e):
    a=[[r,c] for r,c in V]
    xs=[]
    for perm in (False,True):
        for sr in (-1,1):
            for sc in (-1,1):
                z=[(sr*(c if perm else r),sc*(r if perm else c)) for r,c in a]
                a0=min(r for r,c in z);b0=min(c for r,c in z)
                z=tuple(id((r-a0,c-b0)) for r,c in z)
                xs.append(tuple(sorted(tuple(sorted((z[u],z[v]))) for u,v in e)))
    return min(xs)
def prep(ee):
    e=frozenset(map(tuple,ee))
    a=[[None]*4 for i in V]
    for i,(r,c) in enumerate(V):
        for j,(dr,dc) in enumerate(DIR):
            q=r+dr,c+dc
            if q in V and edge((r,c),q) in e:
                a[i][j]=id(q)
    def diag(t):
        vals=[-1]*9;vals[t]=0
        q=deque([t])
        while q:
            p=q.popleft()
            for r in a[p]:
                if r is not None and vals[r]<0:
                    vals[r]=vals[p]+1;q.append(r)
        assert min(vals)>=0
        return vals
    d=[diag(j) for j in range(9)]
    return a,d
def getpath(a,d,u,v):
    out=[]
    while u!=v:
        j,u=next((i,p) for i,p in enumerate(a[u]) if p is not None and d[v][p]==d[v][u]-1)
        out.append(j)
    return tuple(out)
def alternatives(e,start,go,slack,base,parts):
    a,d=prep(e)
    arms=[set(),set()]
    pref=0
    for leg,(u,v) in enumerate(zip(go,go[1:])):
        chunk=parts[leg]
        suf=pref+len(chunk)
        for bucket,extra in enumerate((0,2)):
            if extra>slack:continue
            def walk(p,r,t):
                if d[v][p]>r:return
                if p==v:
                    if r==0:
                        z=(*base[:pref],*t,*base[suf:])
                        if z!=base:arms[bucket].add(z)
                    return
                if r<=0:return
                for i,n in enumerate(a[p]):
                    if n is not None:walk(n,r-1,(*t,i))
            walk(u,len(chunk)+extra,())
        pref=suf
    x,y=map(sorted,arms)
    out=[]
    scan=list(itertools.zip_longest(x,y)) if slack==2 else [(k,None)for k in x]
    for pair in scan:
        out.extend(i for i in pair if i is not None)
        if len(out)>=6:break
    return out[:6],[len(x),len(y)]
def generate(dst):
    data=[];inventory={};canonical=set()
    for name,s,ee in patterns():
        e=sorted(ee)
        sg=type_signature(s,e)
        assert sg not in canonical;canonical.add(sg)
        a,d=prep(e)
        S=id(s)
        buckets=[[],[]]
        info={"pool":336,"rejected_X":0,"rejected_repeat":0}
        for dest in itertools.permutations(set(range(9))-{S},3):
            go=(S,*dest)
            parts=[getpath(a,d,u,v) for u,v in zip(go,go[1:])]
            base=sum(parts,())
            x=len(base)
            if not (5<=x<=12):
                info["rejected_X"]+=1;continue
            p=S;depart={}
            for j in base:
                depart.setdefault(p,set()).add(j)
                p=a[p][j]
            if all(len(g)<2 for g in depart.values()):
                info["rejected_repeat"]+=1;continue
            text="wall-candidate-v1:"+name+":"+";".join(f"{r},{c}" for r,c in (divmod(n,3) for n in dest))
            sha=hashlib.sha256(text.encode()).hexdigest()
            buckets[int(x>=9)].append((sha,go,base,parts))
        info["qualified"]=[len(z)for z in buckets]
        info["selected"]=[]
        for bin,vals in enumerate(buckets):
            opt=sorted(vals)[:8]
            info["selected"].append(len(opt))
            for k,(digest,go,base,parts) in enumerate(opt):
                for slack in (1,2):
                    alt,np=alternatives(e,S,go,slack,base,parts)
                    nm=f"{name}_{bin}_{k:02d}_s{slack}"
                    data.append({"name":nm,"shape":name,"bucket":bin,"selection_sha":digest,"edges":e,
                                 "goals":go,"classic":base,"X":len(base),"T":len(base)+slack,
                                 "slack":slack,"alt":alt,"unique_alt_by_type":np,
                                 "leg_lengths":[len(x)for x in parts]})
        assert sum(info["qualified"])+info["rejected_X"]+info["rejected_repeat"]==336
        inventory[name]=info
    root=Path(dst);root.mkdir()
    (root/"CASES.json").write_text(json.dumps(data,sort_keys=True,separators=(",",":"))+"\n")
    (root/"INVENTORY.json").write_text(json.dumps(inventory,sort_keys=True,indent=2)+"\n")
    with (root/"synthetic.in").open("w") as f:
        print(len(data),file=f)
        for x in data:
            vals=(x["name"],len(x["edges"]),len(x["goals"]),x["X"],x["T"],len(x["alt"]),
                 *sum([list(e) for e in x["edges"]],[]),*x["goals"],*x["classic"],
                 *sum([[len(z),*z]for z in x["alt"]],[]))
            print(*vals,file=f)
if __name__=="__main__":
    assert len(sys.argv)==2
    generate(sys.argv[1])
