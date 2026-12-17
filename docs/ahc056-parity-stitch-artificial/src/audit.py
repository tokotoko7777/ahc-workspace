"""Independent coordinate replay, exact bounded fixture subsets, and aggregate."""
import collections,itertools,json,sys
from pathlib import Path
from copy import deepcopy

D=((-1,0),(1,0),(0,-1),(0,1))
W=5

def xy(k): return divmod(k,W)
def rep(x): return W*x[0]+x[1]

def dist(e,a,b):
    d={a:0}
    q=collections.deque([a])
    while q:
        v=q.popleft()
        if v==b:return d[v]
        for x in e[v]:
            if x not in d:
                d[x]=d[v]+1;q.append(x)
    return None

def structure(f):
    name,vs,goal,ds,m=f
    adj=collections.defaultdict(set)
    for a,b in vs:
        assert 0<=a<25 and 0<=b<25 and abs(xy(a)[0]-xy(b)[0])+abs(xy(a)[1]-xy(b)[1])==1
        adj[xy(a)].add(xy(b));adj[xy(b)].add(xy(a))
    goal=list(map(xy,goal))
    assert len(set(goal))==len(goal)
    cost=sum(dist(adj,a,b) for a,b in zip(goal,goal[1:]))
    assert len(ds)==cost
    cursor=1
    path=[goal[0]]
    for j in ds:
        r,c=path[-1]
        dr,dc=D[j]
        at=(r+dr,c+dc)
        assert at in adj[path[-1]]
        assert cursor < len(goal)
        if at==goal[cursor]:cursor+=1
        path.append(at)
    assert cursor==len(goal) and path[-1]==goal[-1]
    return adj,goal,path

def literal(f,tl,p):
    x,nq,init,rs=p
    adj,go,ps=tl
    assert x>0 and nq>0 and len(init)==25 and all(0<=i<x for i in init)
    dct={}
    for c,q,nc,nn,d in rs:
        assert 0<=c<x and 0<=nc<x and 0<=q<nq and 0<=nn<nq and 0<=d<4
        assert (c,q) not in dct
        dct[c,q]=(nc,nn,d)
    dots={xy(i):v for i,v in enumerate(init)}
    q=0
    now=ps[0]
    past=[]
    actual=[]
    for j,expected in enumerate(f[3]):
        assert ps[j]==now
        key=dots[now],q
        c2,q2,d=dct[key]
        assert expected==d
        past.append(key)
        actual.append((now,c2,q2,d))
        dots[now]=c2;q=q2
        dr,dc=D[d]
        nr=(now[0]+dr,now[1]+dc)
        assert nr in adj[now]
        now=nr
    assert now==ps[-1]==go[-1]
    for i,(a,nc,nq,d) in enumerate(actual):
        if i+1<len(actual):assert nq==past[i+1][1]
        nxt=next((j for j in range(i+1,len(actual)) if actual[j][0]==a),None)
        if nxt is not None:assert nc==past[nxt][0]
    return past

def partitions(k):
    if not k:
        yield ()
    else:
        q=[0]
        def rec():
            if len(q)==k:yield tuple(q);return
            for x in range(max(q)+2):
                q.append(x);yield from rec();q.pop()
        yield from rec()

def matching_refs(xs,ys):
    # Separate implementation: partitions of the disjoint union with
    # no collision INSIDE either bank. Not candidate matching DFS.
    for z in partitions(len(xs)+len(ys)):
        a=z[:len(xs)];b=z[len(xs):]
        if len(set(a))==len(a) and len(set(b))==len(b):
            yield dict(zip(xs,a)),dict(zip(ys,b))

def replay_try(f,tl,cs,qs):
    _,goal,path=tl
    Q0=qs[0]
    def z(x):return Q0 if x==0 else 0 if x==Q0 else x
    qs=tuple(map(z,qs))
    C=max(cs)+1;Q=max(qs)+1
    rules={}
    init={}
    cells=path[:-1]
    for i,(c,q) in enumerate(zip(cs,qs)):
        cell=cells[i]
        init.setdefault(cell,c)
        j=next((j for j in range(i+1,len(cells)) if cells[j]==cell),None)
        c2=cs[j] if j is not None else None
        q2=qs[i+1] if i+1<len(qs) else None
        k=c,q
        v=(c2,q2,f[3][i])
        if k in rules:
            last=rules[k]
            if any(a is not None and b is not None and a!=b for a,b in zip(v,last)):
                return None
            v=tuple(x if x is not None else y for x,y in zip(v,last))
        rules[k]=v
    raw=[C,Q,[init.get(xy(i),0) for i in range(25)],
         [[c,q,0 if a is None else a,0 if s is None else s,d] for (c,q),(a,s,d) in rules.items()]]
    literal(f,tl,raw)
    return C+Q

def exact_ref(f,tl,past, mode):
    cs,qs=zip(*past)
    if mode=="global":
        assert set(cs)==set(range(max(cs)+1)) and set(qs)==set(range(max(qs)+1))
        aa=list(partitions(max(cs)+1));bb=list(partitions(max(qs)+1))
        def make(x,y):return [x[c] for c in cs],[y[q] for q in qs]
    else:
        a,b=(sorted(set(cs[i::2])) for i in (0,1))
        x,y=(sorted(set(qs[i::2])) for i in (0,1))
        assert len(a)+len(b)<=6 and len(x)+len(y)<=6
        aa=list(matching_refs(a,b));bb=list(matching_refs(x,y))
        def make(x,y):return [x[i&1][c] for i,c in enumerate(cs)],[y[i&1][q] for i,q in enumerate(qs)]
    n=0;best=10**9
    for pp,qq in itertools.product(aa,bb):
        c,q=make(pp,qq)
        ans=replay_try(f,tl,c,q)
        n+=1
        if ans is not None:best=min(best,ans)
    assert best<10**9
    return best,n

def schedule_ref(f,tl,s):
    m=len(f[3]);q=[(i*2//m if s=="block" else i%2) for i in range(m)]
    best=10**9;n=0
    for z in partitions(m):
        s0=replay_try(f,tl,z,q)
        if s0 is not None:best=min(s0,best)
        n+=1
    return (best,n)

def manual_guards(f,tl,pr):
    path=literal(f,tl,pr)
    first=path[0];last=path[-1]
    last_only=path.count(last)==1
    k=next(j for j,x in enumerate(pr[3]) if tuple(x[:2])==last)
    h=next(j for j,x in enumerate(pr[3]) if tuple(x[:2])==first)
    ok=deepcopy(pr)
    ok[3][k][2]=(ok[3][k][2]+1)%ok[0]
    if last_only:ok[3][k][3]=(ok[3][k][3]+1)%ok[1]
    literal(f,tl,ok) # paint always unread in these two paths; next state only if terminal-only key
    bad=[]
    if not last_only:
        bad_state=deepcopy(pr)
        bad_state[3][k][3]=(bad_state[3][k][3]+1)%bad_state[1]
        bad.append(bad_state) # terminal event doesn't release this key's earlier next-state demand
    b=deepcopy(pr);del b[3][k];bad.append(b) # observed undefined rule
    b=deepcopy(pr);b[3][h][4]=4;bad.append(b) # stationary forbidden in this model
    b=deepcopy(pr);b[3][h][4]=(b[3][h][4]+1)%4;bad.append(b)
    for x in bad:
        try:literal(f,tl,x)
        except (AssertionError,KeyError):pass
        else:raise AssertionError("independent guard accepted invalid program")
    return 1+len(bad)

def prog_cost(p):return p[0]+p[1]

def audit(trace_file,output,save_dir):
    fix=json.loads(Path(trace_file).read_text())
    area=Path(save_dir);area.mkdir()
    numeric=[]
    keep=collections.Counter()
    all_bounds=collections.Counter()
    original_count=unique_cases=independent_checks=brute_nodes=checked_guards=sched_brute=0
    winners=[]
    with open(output) as inp:
        for f,line in itertools.zip_longest(fix,inp):
            assert f is not None and line is not None
            ray=structure(f)
            row=json.loads(line)
            nm=f[0]
            board=nm.split("_")[0]
            m=len(f[3])
            assert nm==row["name"]
            unique_cases+=1
            which=board.startswith("manual") or (m<=5 and keep[board]<6)
            if which:keep[board]+=1
            for g,prog in row["arms"].items():
                literal(f,ray,prog);original_count+=1
            if which:
                for ar,mode in (("P2_exact","period"),("B2_exact","block")):
                    z,t=schedule_ref(f,ray,mode)
                    assert z==prog_cost(row["arms"][ar]),(board,ar,z)
                    brute_nodes+=t;sched_brute+=1
            old_arm="F Q1 P2 B2 P2_exact B2_exact G PC PQ".split()
            old=min(prog_cost(row["arms"][o]) for o in old_arm)
            new=prog_cost(row["arms"]["D"])
            cf=bool(row["p2proof"][0] and row["b2proof"][0] and all(p["gproof"][0] for p in row["parents"]))
            df=all(p["dproof"][0] for p in row["parents"])
            for q in ("p2proof","b2proof"):
                all_bounds[q+"_nodes"]+=row[q][1]
                all_bounds[q+"_checks"]+=row[q][2]
            for h in list(row["parents"])+([row["hand"]] if "hand" in row else []):
                a=literal(f,ray,h["raw"])
                for k in ("g","d","pc","pq"):
                    literal(f,ray,h[k]);original_count+=1
                original_count+=1
                for q in ("gproof","dproof"):
                    assert h[q][1]<=8192
                    all_bounds[q+"_nodes"]+=h[q][1]
                    all_bounds[q+"_checks"]+=h[q][2]
                    all_bounds[q+"_n_full"]+=bool(h[q][0])
                if which:
                    ncols=sum(len(set(z[0] for z in a[i::2])) for i in (0,1))
                    nstates=sum(len(set(z[1] for z in a[i::2])) for i in (0,1))
                    if ncols<=6 and nstates<=6:
                        for k,mode in (("d","phase"),("g","global")):
                            zz,tests=exact_ref(f,ray,a,mode)
                            assert h[k+"proof"][0] and zz==prog_cost(h[k]),(nm,k,zz,h)
                            independent_checks+=1
                            brute_nodes+=tests
            if board.startswith("manual"):
                hand=row["hand"]
                checked_guards+=manual_guards(f,ray,hand["d"])
                for s in ("g","d"):
                    prog=row["budget0"][s]
                    assert prog_cost(prog)==prog_cost(hand["raw"])
                    literal(f,ray,prog)
                    original_count+=1
                if board=="manual7":
                    assert [prog_cost(hand[k]) for k in ("raw","g","pc","pq","d")]==[6,6,6,6,5]
                    assert list(hand["d"][:2])==[2,3] and prog_cost(row["arms"]["B2"])==5 and prog_cost(row["arms"]["P2"])==6
                if board=="manual8":
                    assert [prog_cost(hand[k]) for k in ("raw","g","pc","pq","d")]==[5,5,5,4,4]
                    assert prog_cost(row["arms"]["P2"])==4
            verdict="win" if new<old and cf else "uncertified" if new<old else "none"
            if verdict=="win":
                winners.append({"fixture":f,"result":row,"old_cost":old,"new_cost":new})
            numeric.append({"name":nm,"board":board,"X":m,"old":old,"D":new,"verdict":verdict,
                "headroom":sum(h["lb"]<prog_cost(h["raw"]) for h in row["parents"]),
                "arms":{k:prog_cost(p) for k,p in row["arms"].items()},"old_full":cf,"D_full":df,
                "parent_count":len(row["parents"]),"compile_count":row["compiled"]})
    assert unique_cases==len(fix) and len(keep)==7 and set(keep.values())=={1,6}
    def col(seq):
       d=[a["D"]-a["old"] for a in seq]
       return {"n":len(d),"old":sum(a["old"] for a in seq),"D":sum(a["D"] for a in seq),
               "delta":sum(d),"worst_raw":max(d),"best_raw":min(d),
               "max_raw_improvement_excluded":sum(d)-min(0,min(d)),
               "headroom_cases":sum(x["headroom"]>0 for x in seq),
               "counts":dict(collections.Counter(x["verdict"] for x in seq)),
               "old_full":sum(x["old_full"] for x in seq),"D_full":sum(x["D_full"] for x in seq)}
    audit={"n":len(numeric),"paths_legal_shortest":True,"independently_replayed_programs":original_count,
           "independent_optima":independent_checks,"reference_partitions":brute_nodes,
           "schedule_independent_optima":sched_brute,"manual_terminal_or_invalid_guards":checked_guards,
           "whole":col(numeric),"by_board":{k:col([x for x in numeric if x["board"]==k]) for k in keep},
           "on_bounds":dict(all_bounds)}
    assert set(keep)==set(x["board"] for x in numeric)
    for name,z in (("cases",numeric),("witnesses",winners),("summary",audit)):
        (area/(name+".json")).write_text(json.dumps(z,indent=2,sort_keys=True)+"\n")
    print(json.dumps(audit,sort_keys=True))

if __name__=="__main__":
    assert len(sys.argv)==4
    audit(*sys.argv[1:])
