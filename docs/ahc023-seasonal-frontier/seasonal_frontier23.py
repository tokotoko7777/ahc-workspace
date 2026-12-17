#!/usr/bin/env python3
"""Exact fixed-catalogue AHC023 optimization by learning real phase separators."""
import argparse, collections, dataclasses, functools, hashlib, heapq, itertools, json, random
from pathlib import Path

@dataclasses.dataclass(frozen=True,order=True)
class Job:
    id:int
    v:int
    p:int
    s:int
    d:int
    @property
    def value(self): return self.d-self.s+1

def bits(x):
    while x:
        b=x&-x;x^=b
        yield b.bit_length()-1

def read_case(data):
    x=data.split();t,h,w,i=map(int,x[:4]);at=4
    H=x[at:at+h-1];at+=h-1
    V=x[at:at+h];at+=h
    k=int(x[at]);at+=1
    stock=list(zip(map(int,x[at::2]),map(int,x[at+1::2]),strict=True))
    assert len(stock)==k
    east=[y*w+x for y in range(h) for x in range(w-1) if V[y][x]==ord('0')]
    south=[y*w+x for y in range(h-1) for x in range(w) if H[y][x]==ord('0')]
    return Grid(h,w,i*w,east,south),t,stock

class Grid:
    def __init__(self,h,w,root,east,south):
        self.h=h;self.w=w;self.n=h*w;self.root=root;self.rootbit=1<<root
        self.e=sum(1<<i for i in east);self.s=sum(1<<i for i in south)
        self.W=self.e<<1;self.N=self.s<<w
        self.all=(1<<self.n)-1
        self.adj=tuple(tuple(bits(self.near(1<<v))) for v in range(self.n))
        assert self.reach(0)==self.all
    def near(self,b):
        return ((b&self.e)<<1)|((b&self.W)>>1)|((b&self.s)<<self.w)|((b&self.N)>>self.w)
    def spread(self,seed,blocked):
        seen=0;fr=seed&~blocked
        while fr:
            seen|=fr;fr=self.near(fr)&~(seen|blocked)
        return seen
    def reach(self,blocked):return self.spread(self.rootbit,blocked)

def sequential_replay(g,t,plan):
    # Independent explicit chronological operation order, not the phase bitboard/cuts.
    if len({z.id for z in plan})!=len(plan):return False
    if not all(1<=z.p<=z.s<z.d<=t for z in plan):return False
    todoP=[[] for _ in range(t+1)];todoD=[[] for _ in range(t+1)]
    for z in plan:todoP[z.p].append(z);todoD[z.d].append(z)
    occ={}
    for day in range(1,t+1):
        if todoP[day]:
            rs={};order=[]
            if g.root not in occ:
                order=[g.root];rs[g.root]=0
            for p in order:
                for v in g.adj[p]:
                    if v not in occ and v not in rs:rs[v]=1+rs[p];order.append(v)
            if any(z.v not in rs for z in todoP[day]):return False
            for z in sorted(todoP[day],key=lambda z:-rs[z.v]):
                if z.v in occ:return False
                occ[z.v]=z.id
        if todoD[day]:
            due={z.v:z.id for z in todoD[day]}
            if len(due)!=len(todoD[day]) or any(occ.get(z.v)!=z.id for z in todoD[day]):return False
            queue=[g.root];seen={g.root}
            for p in queue:
                if p in occ:
                    if due.get(p)!=occ[p]:continue
                    del occ[p];del due[p]
                for v in g.adj[p]:
                    if v not in seen:seen.add(v);queue.append(v)
            if due:return False
    return not occ

# T references true phases 0..T: previous harvest complete, next planting not yet started.
# Type=(latest,harvest,allowed_locations,quantity). Empty allowed pruning not imposed.
def types_from_rows(rows):
    mult=collections.Counter(rows)
    return tuple((*p,n) for p,n in sorted(mult.items()))

@dataclasses.dataclass(frozen=True)
class Cal:
    b:int
    q:int
    stock:int
    score:int
    jobs:tuple

def calendar_options(types,n,t):
    # One chosen count per type in each cell, packed with radices qty+1.
    M=[1]
    for s,d,v,m in types:M.append(M[-1]*(m+1))
    def plus(a,b):
        c=a+b
        if c>=M[-1]:return None
        # Calendar has at most one use per individual type. Cross-cell stock is exact.
        for i,p in enumerate(types):
            if b//M[i]%(p[-1]+1) and (a//M[i]%(p[-1]+1))>=p[-1]:return None
        return c
    options=[]
    for v in range(n):
        output={}
        def gen(lo,p,oc,de,stock,value):
            assert oc&de==0
            output.setdefault((oc,de,stock),Cal(oc,de,stock,value,tuple(p)))
            for i,(s,d,allowed,_m) in enumerate(types):
                if not lo<=s or not allowed>>v&1:continue
                for j in range(lo,s+1):
                    b=(1<<d)-(1<<j)
                    gen(d+1,p+[(i,j)],oc|b,de|(1<<(j-1))|(1<<d),
                        stock+M[i],value+d-s+1)
        gen(1,[],0,0,0,0)
        options.append(tuple(sorted(output.values(),key=lambda z:(-z.score,z.stock,z.b,z.q))))
    return options,plus

def ordering(g):
    a=[g.root];done=1<<g.root
    W=[]
    def front(used):return used&g.near(g.all^used)
    W.append(front(done))
    while len(a)<g.n:
        # Preorder is valid even on disconnected processed prefix, but use adjacent additions.
        q=min(bits(g.near(done)&~done),
              key=lambda i:(front(done|(1<<i)).bit_count(),i))
        a.append(q);done|=1<<q;W.append(front(done))
    return a,W

def transition(g,t,v,current,next_f,z):
    res=[];adj=g.near(1<<v)
    for d,p0 in enumerate(current):
        closed=z.b>>d&1
        if not closed:
            u=1<<v
            seen=v==g.root
            asks=bool(z.q>>d&1)
            rest=[]
            for mask,root,need in p0:
                if mask&adj:
                    u|=mask;seen|=root;asks|=need
                else:rest.append((mask,root,need))
            p=rest+[(u,seen,asks and not seen)]
        else:
            assert not z.q>>d&1
            p=p0
        kept=[]
        for mask,root,need in p:
            u=mask&next_f
            if u:kept.append((u,root,need))
            elif need and not root:return None
        res.append(tuple(sorted(kept)))
    return tuple(res)

def decode(choice,types):
    start=[]
    for k,(s,d,v,m) in enumerate(types):
        for _ in range(m):start.append((k,len(start)))
    group=collections.defaultdict(list)
    for k,i in start:group[k].append(i)
    ans=[]
    for v,cal in choice:
        for k,p in cal.jobs:
            s,d,allowed,m=types[k]
            assert allowed>>v&1 and group[k]
            ans.append(Job(group[k].pop(),v,p,s,d))
    return ans

def frontier(g,t,types,options,plus,max_states,dominance=False):
    A,fr=ordering(g)
    poses=tuple(() for _ in range(t+1))
    prev={(0,poses):(0,())}
    widths=[]; transitions=[]; closed=[]; phase_counts=[]; profile_counts=[]; eliminated=[]
    for v,F in zip(A,fr):
        record={};memo={};buckets=collections.defaultdict(dict);cuts=0
        for (stock,pos),(score,witness) in prev.items():
            for k,e in enumerate(options[v]):
                nx=plus(stock,e.stock)
                if nx is None:continue
                key=pos,e.b,e.q
                if key not in memo: memo[key]=transition(g,t,v,pos,F,e)
                out=memo[key]
                if out is None:continue
                idx=(nx,out)
                if idx not in record:
                    if dominance:
                        topology=tuple(tuple((m,r) for m,r,n in line) for line in out)
                        demand=0; at=0
                        for line in out:
                            for m,r,n in line:
                                if n:demand|=1<<at
                                at+=1
                        antichain=buckets[nx,topology]
                        if any(q&demand==q for q in antichain):
                            cuts+=1
                            continue
                        for q,prev_state in list(antichain.items()):
                            if q&demand==demand:
                                del antichain[q];del record[prev_state];cuts+=1
                        antichain[demand]=idx
                    record[idx]=(score+e.score,witness+(k,))
                    if len(record)>max_states:
                        profiles={v for _,v in record}
                        return None,dict(state=widths+[len(record)],cap=True,transition=transitions+[len(memo)],
                             rejected_closed=closed+[sum(v is None for v in memo.values())],
                             profiles=profile_counts+[len(profiles)],
                             phase_counts=phase_counts+[[len({x[d] for x in profiles}) for d in range(t+1)]],
                             frontier=[x.bit_count() for x in fr],dominated=eliminated+[cuts])
                else:assert record[idx][0]==score+e.score
        assert record
        widths.append(len(record));transitions.append(len(memo));eliminated.append(cuts)
        closed.append(sum(v is None for v in memo.values()))
        profiles={v for _,v in record}
        profile_counts.append(len(profiles))
        phase_counts.append([len({s[d] for s in profiles}) for d in range(t+1)])
        prev=record
    w,cal=max(prev.values(),key=lambda x:x[0])
    ans=decode([(v,options[v][c]) for v,c in zip(A,cal)],types)
    assert sum(z.value for z in ans)==w and sequential_replay(g,t,ans)
    return (w,ans),dict(state=widths,transition=transitions,order=A,frontier=[x.bit_count() for x in fr],rejected_closed=closed,phase_counts=phase_counts,profiles=profile_counts,dominated=eliminated)

def brute(g,t,types,cap=1_000_000):
    # Independent per-crop placements, prune only by total remaining raw value and exact closed overlap.
    rows=[]
    for s,d,allow,m in types:
        for _ in range(m):rows.append((s,d,allow))
    seq=sorted(range(len(rows)),key=lambda i:(rows[i][0]-rows[i][1],rows[i][0],i))
    works=[]
    for i in seq:
        s,d,a=rows[i]
        works.append([((1<<(d+1))-(1<<p),Job(i,v,p,s,d)) for p in range(s,0,-1) for v in bits(a)])
    remaining=[0]*(len(seq)+1)
    for i in range(len(seq)-1,-1,-1):remaining[i]=remaining[i+1]+works[i][0][1].value
    mem=[0]*g.n;best=[];points=0;seen=0
    def rec(i,x,v):
        nonlocal best,points,seen
        if not (seen<cap and x+remaining[i]>points):return
        seen+=1
        if i==len(seq):
            if sequential_replay(g,t,v):best=v.copy();points=x
            return
        for m,z in works[i]:
            if not (m&mem[z.v]):
                mem[z.v]|=m
                rec(i+1,x+z.value,v+[z])
                mem[z.v]^=m
        rec(i+1,x,v)
    rec(0,0,[])
    return (None if seen>=cap else points),best,seen

def all_trees(g):
    E=[(0,e) for e in bits(g.e)]+[(1,e) for e in bits(g.s)]
    for a in itertools.combinations(E,g.n-1):
        x=[v for k,v in a if k==0];y=[v for k,v in a if k==1]
        try: z=Grid(g.h,g.w,g.root,x,y)
        except AssertionError: continue
        yield z

def pack_relax(t,types,cells):
    # Exact capacity-only relaxation with S the latest and a common pool.
    # Every day must fit. For the unrestricted masks this is sufficient (interval graph coloring).
    occ=[0]*(t+1);list_jobs=[]
    for s,d,a,m in types:
        for _ in range(m):list_jobs.append((s,d))
    best=0
    def rec(i,v):
        nonlocal best
        if i==len(list_jobs):best=max(best,v);return
        s,d=list_jobs[i]
        if all(occ[j]<cells for j in range(s,d+1)):
            for j in range(s,d+1):occ[j]+=1
            rec(i+1,v+d-s+1)
            for j in range(s,d+1):occ[j]-=1
        rec(i+1,v)
    rec(0,0)
    return best

def permanent(g,t,types):
    upper=0;bestmask=0
    for mask in range(1<<g.n):
        if not (mask&g.rootbit) or g.reach(g.all^mask)!=mask:continue
        serviced=g.near(mask)&~mask
        reduced=tuple((s,d,a&serviced,m) for s,d,a,m in types if a&serviced)
        options,plus=calendar_options(reduced,g.n,t)
        ans,meta=frontier(g,t,reduced,options,plus,50000)
        assert ans is not None
        if ans[0]>upper:upper=ans[0];bestmask=mask
    return upper,bestmask

def witness_case():
    # Square with the two entrances to the far cell 3 at cells 1 and 2.
    g=Grid(2,2,0,[0,2],[0,1]);t=8
    rows=[(1,4,1<<1),(5,8,1<<2),(1,2,1<<3),(3,6,1<<3)]
    types=types_from_rows(rows);options,plus=calendar_options(types,g.n,t)
    sol,meta=frontier(g,t,types,options,plus,100000)
    assert sol and sol[0]==14 and brute(g,t,types)[0]==14
    trees=[]
    for tree in all_trees(g):
        comp,info=frontier(tree,t,types,options,plus,100000)
        score,o,n=brute(tree,t,types)
        assert comp[0]==score
        trees.append(dict(e=list(bits(tree.e)),s=list(bits(tree.s)),score=score))
    p,m=permanent(g,t,types)
    assert max(z['score'] for z in trees)==12 and p==10
    layout=pack_relax(t,types,g.n)
    assert layout==14
    g2=[(z.v,z.p,z.s,z.d) for z in sorted(sol[1])]
    assert {(v,s,d) for v,p,s,d in g2}=={(1,1,4),(2,5,8),(3,1,2),(3,3,6)}
    return dict(types=types,score=sol[0],capacity_bound=layout,trees=trees,permanent=p,perm_cells=list(bits(m)),
                plan=g2,frontier=meta)

def random_graph(h,w,root,rng):
    e=[i for i in range(h*w) if i%w+1<w]
    s=[i for i in range(h*w-w)]
    for _ in range(rng.randrange(3)):
        target=rng.choice([q for q in [e,s] if q])
        j=rng.randrange(len(target));v=target.pop(j)
        try:Grid(h,w,root,e,s)
        except AssertionError:target.insert(j,v)
    return Grid(h,w,root,e,s)

def tiny(seednum=24):
    rng=random.Random(0x23D471)
    witness=witness_case()
    t0=t1=t2=nn=0
    rows=[]
    for i in range(seednum):
        h,w=(2,3) if i%6==0 else (2,2)
        g=random_graph(h,w,0,rng)
        t=rng.randrange(4,7);k=rng.randrange(4,7)
        stock=[]
        for j in range(k):
            d=rng.randrange(2,t+1);s=rng.randrange(1,d)
            stock.append((s,d,g.all))
        types=types_from_rows(stock)
        opt,plus=calendar_options(types,g.n,t)
        z,meta=frontier(g,t,types,opt,plus,100000)
        exact,path,n=brute(g,t,types,500000)
        if z is None or exact is None:
            rows.append(dict(i=i,unknown=True,raw=stock,total=exact,meta=meta));continue
        assert z[0]==exact;t0+=1;nn+=n
        dom,dm=frontier(g,t,types,opt,plus,100000,dominance=True)
        assert dom is not None and dom[0]==z[0]
        vals=[]
        for tree in all_trees(g):
            tr,mt=frontier(tree,t,types,opt,plus,100000)
            if tr is None:vals.append(None)
            else:vals.append(tr[0])
        perm,pm=permanent(g,t,types);up=pack_relax(t,types,g.n)
        assert up>=z[0]>=perm
        if None not in vals:
            t1+=1;t2+=z[0]>max(vals);assert z[0]>=max(vals)
        rows.append(dict(i=i,types=types,e=list(bits(g.e)),s=list(bits(g.s)),hw=[h,w],t=t,
               opt=z[0],tree_all=vals,perm=perm,capacity=up,max_states=max(meta['state']),dominated_max_states=max(dm['state']),
               removed_demand_states=sum(dm['dominated']),brute=n,
               plan=[dataclasses.astuple(z) for z in sorted(z[1])]))
    return dict(tiny=seednum,exact=t0,brute_nodes=nn,all_trees_exact=t1,strict_tree=t2,
                artificial=witness,rows=rows)

def count_single_cell(t,types):
    hist=[0]*(t+3)
    for lo in range(t+1,0,-1):
        hist[lo]=1+sum((s-lo+1)*hist[d+1] for s,d,a,m in types if s>=lo)
    return hist[1]

def unrestricted_stress():
    rng=random.Random(0x238232)
    g=Grid(2,2,0,[0,2],[0,1]);out=[]
    for layer in range(18):
        t=4+layer%3
        target=round(4*t*(1.15+0.6*rng.random()))
        raw=[];supply=0
        while supply<target:
            d=rng.randrange(2,t+1);s=rng.randrange(1,d)
            raw.append((s,d,g.all));supply+=d-s+1
        types=types_from_rows(raw)
        C,plus=calendar_options(types,g.n,t)
        f,meta=frontier(g,t,types,C,plus,40000)
        res=dict(i=layer,t=t,types=types,supply=supply,calendar=count_single_cell(t,types),
                 dynamic=None if f is None else f[0],topology=meta)
        df,dt=frontier(g,t,types,C,plus,40000,dominance=True)
        if f is not None:
            assert df is not None and df[0]==f[0]
            a,p,n=brute(g,t,types,170000)
            assert a is None or a==f[0]
            tc=[]
            for T in all_trees(g):
                q,d=frontier(T,t,types,C,plus,40000)
                assert q is None or q[0]<=f[0]
                tc.append(None if q is None else q[0])
            ro=permanent(g,t,types)
            upper=pack_relax(t,types,g.n)
            assert ro[0]<=f[0]<=upper
            res.update(independent=a,brute_nodes=n,fixed_trees=tc,perm=ro[0],capacity=upper,
                         answer=[dataclasses.astuple(z) for z in sorted(f[1])])
        res.update(dom_dynamic=None if df is None else df[0],dom_topology=dt)
        out.append(res)
        print(json.dumps(res,separators=(',',':')),flush=True)
    return out

def width_probe():
    out=[]
    def grid(h,w):
        return Grid(h,w,0,[i for i in range(h*w) if i%w+1<w],list(range(h*w-w)))
    for h,w,t in [(2,2,4),(2,3,4),(2,4,4),(3,3,4),(2,2,6),(2,3,6),(2,4,6),(3,3,6),(2,2,8),(2,3,8),(3,3,8)]:
        g=grid(h,w)
        raw=[(1,2),(1,t-1),(2,t),(t-1,t)]
        types=types_from_rows([(s,d,g.all) for s,d in raw for _ in range(h*w//2)])
        count=count_single_cell(t,types)
        C,plus=calendar_options(types,g.n,t);assert count==len(C[0])
        f,meta=frontier(g,t,types,C,plus,26000)
        df,dt=frontier(g,t,types,C,plus,26000,dominance=True)
        assert f is None or df is not None and f[0]==df[0]
        row=dict(h=h,w=w,t=t,calendar=count,types=types,
                 dynamic=None if f is None else f[0],topology=meta,
                 dom_dynamic=None if df is None else df[0],dom_topology=dt,
                 raw_supply=sum((d-s+1)*q for s,d,a,q in types))
        print(json.dumps(row,separators=(',',':')),flush=True)
        out.append(row)
    return out

def graph_shape(dat):
    def blocks(g):
        stack=[];allc=[];seen=[-1]*g.n;low=[-1]*g.n;time=0
        def visit(v,prev):
            nonlocal time
            seen[v]=low[v]=time;time+=1
            for u in g.adj[v]:
                if u==prev:continue
                if seen[u]<0:
                    stack.append((v,u));visit(u,v);low[v]=min(low[v],low[u])
                    if low[u]>=seen[v]:
                        z=set()
                        while stack:
                            a,b=stack.pop();z.add(a);z.add(b)
                            if (a,b)==(v,u):break
                        allc.append(z)
                elif seen[u]<seen[v]:
                    stack.append((v,u));low[v]=min(low[v],seen[u])
        visit(g.root,-1);assert not stack and min(seen)>=0
        return [len(s) for s in allc]
    for j in range(8):
        f=dat/'dev/dev2/in'/f'{j:04}.txt';g,t,rw=read_case(f.read_bytes())
        types=types_from_rows([(s,d,g.all) for s,d in rw])
        b=blocks(g);_,F=ordering(g)
        sweep=[]
        for transpose,rev0,rev1 in itertools.product(range(2),repeat=3):
            a=list(range(g.n))
            def key(i):
                y,z=divmod(i,g.w);v=((g.h-1-y if rev0 else y),(g.w-1-z if rev1 else z))
                return v[::-1] if transpose else v
            done=0;mx=0
            for v in sorted(a,key=key):
                done|=1<<v
                mx=max(mx,(done&g.near(g.all^done)).bit_count())
            sweep.append(mx)
        assert count_single_cell(t,types)>10**10
        print(json.dumps(dict(i=j,phys_width=min([max(x.bit_count() for x in F)]+sweep),
          biconnected_largest=max(b),small_block_count=sum(x<=8 for x in b),blocks=len(b),
          types=len(types),calendar_count=str(count_single_cell(t,types)),
          raw_supply=sum((d-s+1)*q for s,d,a,q in types)),separators=(',',':')),flush=True)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--samples',default=24,type=int)
    p.add_argument('--mode',choices=('plain','stress','width','official-shape'),default='plain')
    p.add_argument('--data',type=Path)
    a=p.parse_args()
    if a.mode=='stress':unrestricted_stress()
    elif a.mode=='width':width_probe()
    elif a.mode=='official-shape':graph_shape(a.data)
    else:print(json.dumps(tiny(a.samples),separators=(',',':')))
if __name__=='__main__': main()
