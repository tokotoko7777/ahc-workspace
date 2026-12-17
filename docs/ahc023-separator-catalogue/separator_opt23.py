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

def read_plan(data,g,stock):
    x=list(map(int,data.split()));assert len(x)==1+4*x[0] and x[0]>=0
    out=[]
    for id,y,z,p in zip(x[1::4],x[2::4],x[3::4],x[4::4],strict=True):
        s,d=stock[id-1]
        assert 0<=y<g.h and 0<=z<g.w
        out.append(Job(id-1,y*g.w+z,p,s,d))
    return tuple(sorted(out))

def write_plan(g,a):
    a=sorted(a)
    return (str(len(a))+'\n'+''.join(f'{z.id+1} {z.v//g.w} {z.v%g.w} {z.p}\n' for z in a)).encode()

def static_comp(a,b):
    return a.id==b.id or (a.v==b.v and max(a.p,b.p)<=min(a.d,b.d))

def old_state(t,n,old):
    od=[[-1]*n for _ in range(t+1)]
    blank=[0]*(t+1)
    occupied=[0]*(t+1)
    demand=[0]*(t+1)
    for j,z in enumerate(old):
        for d in range(z.p,z.d):
            assert od[d][z.v]==-1
            od[d][z.v]=j;blank[d]|=1<<z.v
        for d in range(z.p,z.d+1):
            assert not occupied[d]>>z.v&1
            occupied[d]|=1<<z.v
        demand[z.p-1]|=1<<z.v;demand[z.d]|=1<<z.v
    return od,blank,occupied,demand

class Model:
    def __init__(self,g,t,fixed,old,new):
        self.g=g;self.t=t;self.fixed=tuple(fixed);self.old=tuple(old);self.new=tuple(new)
        self.ops=self.old+self.new
        assert len(set(self.ops))==len(self.ops)
        self.a=len(self.old);self.m=len(self.ops);self.full=(1<<self.m)-1
        self.start=(1<<self.a)-1
        self.values=[x.value for x in self.ops];self.total=sum(self.values)
        self.baseline=sum(self.values[:self.a])
        self.base=sum(x.value for x in self.fixed)
        assert len({x.id for x in self.fixed})==len(self.fixed)
        self.bfixed,self.dfixed=old_state(t,g.n,fixed)[1::2]
        self.jobbit=[1<<z.v for z in self.ops]
        self.on=[0]*(t+1);self.at=[[] for _ in range(t+1)];self.dirty=set()
        self.conflicts=set()
        fids={x.id for x in self.fixed};byv=collections.defaultdict(list)
        for z in self.fixed:byv[z.v].append(z)
        for i,z in enumerate(self.ops):
            assert 1<=z.p<=z.s<z.d<=t
            if z.id in fids or any(static_comp(z,x) for x in byv[z.v]):
                self.conflicts.add(1<<i)
            for j in range(i):
                if static_comp(z,self.ops[j]):self.conflicts.add((1<<i)|(1<<j))
            self.at[z.p-1].append(i);self.at[z.d].append(i)
            for u in range(z.p,z.d):self.on[u]|=1<<i
            self.dirty.update(range(z.p-1,z.d+1))
        self.dirty=tuple(sorted(self.dirty))
        self.free=[{} for _ in range(t+1)]
    def places(self,mask):
        p=0
        for i in bits(mask):p|=self.jobbit[i]
        return p
    def reach(self,day,move):
        d=self.free[day]
        if move not in d:d[move]=self.g.reach(self.bfixed[day]|self.places(move))
        return d[move]
    def failed(self,mask):
        for d in self.dirty:
            wall=self.on[d]&mask
            need=self.dfixed[d]
            for z in self.at[d]:
                if mask>>z&1:need|=self.jobbit[z]
            if not need:continue
            passed=self.reach(d,wall)
            off=need&~passed
            if not off:continue
            x=next(bits(off))
            signal=0
            if not self.dfixed[d]>>x&1:
                j=next(z for z in self.at[d] if mask>>z&1 and self.ops[z].v==x)
                signal=1<<j
            boundary=self.g.near(passed) if passed else self.g.rootbit
            blockers=sum(1<<i for i in bits(wall) if self.jobbit[i]&boundary)
            assert not (self.reach(d,blockers)>>x&1),(d,x,blockers)
            # Remove irrelevant members, with fixed neighbors retained and all other candidates free.
            for i in bits(blockers):
                smaller=blockers^(1<<i)
                if not self.reach(d,smaller)>>x&1:blockers=smaller
            assert signal|blockers
            for i in bits(blockers):assert self.reach(d,blockers^(1<<i))>>x&1
            return d,x,signal,blockers
    def propagate_cut(self,b):
        """Certify transfers from the same blocker set only at phases where all survive."""
        out=set()
        for d in self.dirty:
            if self.on[d]&b!=b:continue
            passed=self.reach(d,b)
            if self.dfixed[d]&~passed:
                assert b
                out.add(b)
            else:
                for z in self.at[d]:
                    if not (self.jobbit[z]&passed):
                        out.add(b|(1<<z))
        return out

def optimize(M,cap=8000,transfer=True,limit=-1,fix=0,drop=0,learn=None):
    """Solve over just the fixed-placement catalogue; cap returns known lower/upper."""
    oldall=M.start;full=M.full&~drop
    assert fix&~full==0
    st=dict(pops=0,static=0,proofs=0,visited=0,transferred=0,alternatives=0)
    conflicts=set(M.conflicts) | (set(learn) if learn is not None else set())
    # Costs are fixed positive losses from all retained bits, not relative to incumbent.
    startloss=sum(M.values[i] for i in bits(M.full^full))
    heap=[(startloss,-full)]
    visited={full}
    best=M.start&full if fix&~(M.start&full)==0 else None
    if best is not None:
        assert all((best&c)!=c for c in conflicts) and M.failed(best) is None
    while heap and st['pops']<cap:
        cost,neg=heapq.heappop(heap);mask=-neg
        if limit>=0 and (oldall&~mask).bit_count()>limit:continue
        st['pops']+=1
        cut=next((x for x in sorted(conflicts,key=lambda x:(x.bit_count(),x)) if x&mask==x),0)
        if cut:st['static']+=1
        else:
            f=M.failed(mask)
            if f is None:
                st.update(visited=len(visited),loss=cost)
                if learn is not None:learn.update(conflicts)
                return mask,M.total-cost,M.total-cost,st,conflicts
            day,x,scheduled,block=f;cut=scheduled|block
            prior=len(conflicts);conflicts.add(cut)
            if transfer:conflicts.update(M.propagate_cut(block))
            st['transferred']+=len(conflicts)-prior-1
            st['proofs']+=1
            cut=min((z for z in conflicts if z&mask==z),key=lambda z:(z.bit_count(),z))
        # Every feasible subset of mask has to remove at least one member of this witness.
        cut&=~fix
        st['alternatives']+=cut.bit_count()
        for j in bits(cut):
            nxt=mask^(1<<j)
            if nxt in visited:continue
            if limit>=0 and (oldall&~nxt).bit_count()>limit:continue
            visited.add(nxt)
            heapq.heappush(heap,(cost+M.values[j],-nxt))
    v=None if best is None else sum(M.values[i] for i in bits(best))
    hi=max(v if v is not None else -1,M.total-heap[0][0]) if heap else v
    st['visited']=len(visited)
    if learn is not None:learn.update(conflicts)
    return best,v,hi,st,conflicts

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

def take(M,mask):return M.fixed+tuple(M.ops[i] for i in bits(mask))
def witness_costs(M,cap=8000):
    # Exact singleton placements, with all other proposals banned, then freeze those choices.
    forced={}
    for j in range(M.a,M.m):
        bit=1<<j
        z,v,hi,_,_=optimize(M,cap,True,fix=bit,drop=M.full^M.start^bit)
        if z is None and hi is not None:
            raise RuntimeError('cap for singleton')
        if z is not None:
            assert v==hi
            forced[j]=M.start&~z
    return forced

def frozen_witness(M,forced,cap=8000):
    bans=set()
    for j in range(M.a,M.m):
        if j not in forced:bans.add(1<<j);continue
        for o in bits(forced[j]):bans.add((1<<j)|(1<<o))
    return optimize(M,cap,True,learn=bans)

def genuine_units():
    g=Grid(3,2,2,[0,2,4],[0,1,2,3])
    m=Model(g,10,[],[Job(0,0,1,4,9),Job(1,4,1,4,9),Job(2,3,1,3,9)],
                    [Job(3,1,3,3,8),Job(4,5,3,3,8)])
    assert sequential_replay(g,10,take(m,m.start))
    direct=optimize(m,transfer=False);shared=optimize(m,transfer=True)
    frozen=frozen_witness(m,witness_costs(m))
    assert direct[1]==shared[1]==24 and frozen[1]==19
    assert sequential_replay(g,10,take(m,shared[0])) and shared[0]==27
    rng=random.Random(0x230DC0DE)
    allN=feas=queries=0
    for _ in range(168):
        h=w=3;t=6;root=rng.randrange(h)*w
        e=[i for i in range(h*w) if i%w+1<w]
        s=[i for i in range(h*w-w)]
        k=rng.randrange(3)
        for _ in range(k):
            target=rng.choice([e,s])
            j=rng.randrange(len(target));save=target.pop(j)
            try: Grid(h,w,root,e,s)
            except AssertionError: target.insert(j,save)
        g=Grid(h,w,root,e,s)
        todo=[]
        for id in range(rng.randrange(5,9)):
            d=rng.randrange(2,t+1);s=rng.randrange(1,d);p=rng.randrange(1,s+1)
            for v in rng.sample(range(9),1+(rng.randrange(4)==0)):
                todo.append(Job(id,v,p,s,d))
        rng.shuffle(todo)
        old=[]
        for z in todo:
            if sequential_replay(g,t,old+[z]):old.append(z)
        ix=rng.randrange(len(old)+1);fixed,mut=old[:ix],old[ix:]
        pool=[z for z in todo if z not in old]
        M=Model(g,t,fixed,mut,pool)
        valid=[]
        for mask in range(1<<M.m):
            p=take(M,mask)
            ok=sequential_replay(g,t,p)
            ref=not any(c&mask==c for c in M.conflicts) and M.failed(mask) is None
            assert ok==ref,(g.adj,p,M.failed(mask))
            allN+=1;feas+=ok
            if ok:valid.append((sum(M.values[j] for j in bits(mask)),mask))
        want=max(v for v,j in valid)
        for trans in (False,True):
            ans=optimize(M,transfer=trans)
            queries+=1
            assert ans[1]==ans[2]==want and (want,ans[0]) in valid
            assert all(all(c&v!=c for c in ans[4]) for _,v in valid)
        for k in (0,1,2):
            ok=max(v for v,j in valid if (M.start&~j).bit_count()<=k)
            got=optimize(M,limit=k)
            assert got[1]==got[2]==ok
    return dict(samples=168,brute_subsets=allN,feasible_subsets=feas,
                unrestricted_searches=queries,witness=dict(baseline=m.baseline,
                  frozen=frozen[1],optimum=shared[1],kept=[z.id for z in take(m,shared[0])],
                  no_transfer=direct[3],transfer=shared[3]))

def make_catalogues(g,t,stock,old,gate_n=6,crop_n=14,mutable_n=7):
    owner,blank,occupied,wanted=old_state(t,g.n,old)
    used={z.id for z in old}
    root=[g.reach(x) for x in blank]
    assert all(not d&~r for d,r in zip(wanted,root))
    gains=[];counts=collections.Counter()
    for d in range(t+1):
        r=root[d];b=blank[d]
        potential=(g.near(r)&b) if r else g.rootbit
        cache={}
        here={}
        for v in bits(potential):
            ii=owner[d][v]
            if ii<0:continue
            m=1<<v
            for w in bits(g.near(1<<v)&~(r|b|m)):
                if w not in cache:
                    c=g.spread(1<<w,b|r)
                    for q in bits(c):cache[q]=c
                m|=cache[w]
            # The connector's own occupied cell is handled separately by the calendar.
            if m.bit_count()<=1:continue
            here[ii]=m;counts[ii]+=m.bit_count()-1
            assert (r|m)==g.reach(b^(1<<v))
        gains.append(here)
    types=collections.defaultdict(list)
    for i,(s,d) in enumerate(stock):
        if i not in used and len(types[s,d])<2:types[s,d].append(i)
    free={}
    for s in range(1,t):
        f=g.all
        for e in range(s,t+1):
            f&=~occupied[e]
            if (s,e) in types:free[s,e]=f
    tally=dict(geometric_gates=len(counts),all_unused_types=len(types))
    def rank(i):
        return (-(counts[i]*256//old[i].value),-counts[i],old[i].id)
    ranked=sorted(counts,key=rank)
    catalog=[]
    for j in ranked[:gate_n]:
        cand=[]
        for (s,d),ids in types.items():
            a,b=gains[s-1].get(j,0),gains[d].get(j,0)
            if a|b==0:continue
            possible=(root[s-1]|a)&(root[d]|b)&(a|b)&free[s,d]
            if not possible:continue
            for v in itertools.islice(bits(possible),4):
                cand.append(Job(ids[0],v,s,s,d))
                if len(ids)>1:cand.append(Job(ids[1],v,s,s,d))
        # Early rank: length only; spread the same proposals across distinct cells and dates.
        cand.sort(key=lambda z:(-z.value,z.s,z.d,z.v,z.id))
        seen_id=collections.Counter();seen_v=collections.Counter();seen_type=collections.Counter()
        add=[]
        for z in cand:
            if seen_id[z.id]>=2 or seen_v[z.v]>=3 or seen_type[z.s,z.d]>=3:continue
            seen_id[z.id]+=1;seen_v[z.v]+=1;seen_type[z.s,z.d]+=1
            add.append(z)
            if len(add)>=crop_n:break
        if not add:continue
        opp=collections.Counter()
        for z in add:
            pbit=1<<z.v
            for d in [z.p-1,z.d]:
                if root[d]&pbit:continue
                for g0,b in gains[d].items():
                    if b&pbit:opp[g0]+=z.value
        mu=tuple([j]+sorted((i for i in opp if i!=j),key=lambda i:(-opp[i],rank(i)))[:mutable_n-1])
        catalog.append((j,mu,tuple(add),len(cand),len(opp)))
    return catalog,tally

def arm_flat(arm,M):
    mask,lo,hi,stats,_=arm
    return dict(lo=None if lo is None else lo-M.baseline,hi=None if hi is None else hi-M.baseline,
                kept=[] if mask is None else list(bits(mask)),**stats)
def eval_catalogue(g,t,old,bundle,cap):
    j,mu,new,total,opts=bundle
    mset=set(mu); fixed=[v for i,v in enumerate(old) if i not in mset]
    M=Model(g,t,fixed,[old[i] for i in mu],new)
    arm={}
    seed=optimize(M,cap,True,limit=1);arm['one']=arm_flat(seed,M)
    sol=optimize(M,cap,True);arm['joint']=arm_flat(sol,M)
    shadow=optimize(M,cap,False);arm['no_transfer']=arm_flat(shadow,M)
    if arm['joint']['lo']==arm['joint']['hi'] and arm['no_transfer']['lo']==arm['no_transfer']['hi']:
        assert sol[1]==shadow[1]
    # Keep adjudication conditional on a measured genuine advantage; never label an unmeasured control.
    fw=None
    if sol[1] is not None and seed[2] is not None and sol[1]>seed[2]:
        for l in [2,4]:
            arm['at_most_'+str(l)]=arm_flat(optimize(M,cap,True,limit=l),M)
        try:
            ws=witness_costs(M,cap)
        except RuntimeError:
            arm['frozen_witness']={'cap':True}
        else:
            fw=frozen_witness(M,ws,cap)
            arm['frozen_witness']=arm_flat(fw,M)
            arm['frozen_witness']['witnesses']={k:list(bits(v)) for k,v in ws.items()}
    for res in [seed,sol,shadow,fw]:
        if res is None or res[0] is None:continue
        sched=take(M,res[0])
        assert sequential_replay(g,t,sched)
        assert sum(z.value for z in sched)==M.base+res[1]
    return dict(anchor=old[j].id,mutable=[dataclasses.astuple(old[k]) for k in mu],
                new=[dataclasses.astuple(z) for z in new],
                full_catalogue=total,possible_anchors=opts,arms=arm),M,sol

def case_study(dat,file,cap):
    f=dat/'dev/dev2/in'/f'{file}.txt'
    o=dat/'raw-columns-timed'/f'{file}.graph.0.out'
    data=f.read_bytes(); result=o.read_bytes();g,t,c=read_case(data);old=read_plan(result,g,c)
    assert sequential_replay(g,t,old)
    clusters,tally=make_catalogues(g,t,c,old)
    init=sum(z.value for z in old)
    a=dict(case=file,input=hashlib.sha256(data).hexdigest(),base_output=hashlib.sha256(result).hexdigest(),
           old=init,old_score=10**6*init//(t*g.n),**tally)
    best_delta=0;best=old
    rec=[]
    for task in clusters:
        row,M,out=eval_catalogue(g,t,old,task,cap)
        rec.append(row)
        if out[1] is not None and out[1]-M.baseline>best_delta:
            best_delta=out[1]-M.baseline
            best=take(M,out[0])
    assert sequential_replay(g,t,best)
    S=tuple(sorted(set(old)-set(best)));R=tuple(sorted(set(best)-set(old)))
    score=10**6*(init+best_delta)//(t*g.n)
    a.update(clusters=rec, best=init+best_delta, best_score=score, best_delta=best_delta,
             n_removed=len(S),n_add=len(R), drop=[dataclasses.astuple(z) for z in S],
             add=[dataclasses.astuple(z) for z in R],
             output_sha=hashlib.sha256(write_plan(g,best)).hexdigest())
    return a

def diag(dat,case,cap):
    f=dat/'dev/dev2/in'/f'{case}.txt'
    o=dat/'raw-columns-timed'/f'{case}.graph.0.out'
    g,t,stock=read_case(f.read_bytes());old=read_plan(o.read_bytes(),g,stock)
    catalog,tl=make_catalogues(g,t,stock,old)
    out=[]
    for j,mu,new,N,alt in catalog:
        mset=set(mu)
        M=Model(g,t,[z for i,z in enumerate(old) if i not in mset],[old[i] for i in mu],new)
        n=collections.Counter();failph=collections.Counter();individual=[]
        for i in range(M.a,M.m):
            assert not any(c&(1<<i)==c for c in M.conflicts)
            a=M.failed(1<<i)
            if a is None:n['individually_feasible']+=1;individual.append(i)
            else:
                n['blocked_frozen' if a[2]==0 else 'blocked_own']+=1
                failph[a[0]]+=1
                assert a[3]==(1<<i)
        none=optimize(M,cap,drop=M.start);assert none[1]==none[2]
        raw=none[1]
        oldDem=M.dfixed
        M.dfixed=[0]*(M.t+1)
        relax=optimize(M,cap)
        assert relax[1]==relax[2]
        M.dfixed=oldDem
        if individual:
            demands=witness_costs(M,cap)
            assert set(demands)==set(individual)
            min_loss=min(sum(M.values[i] for i in bits(mask)) for mask in demands.values())
            best_single=max(M.values[i]-sum(M.values[j] for j in bits(mask)) for i,mask in demands.items())
        else:min_loss=best_single=None
        out.append(dict(anchor=old[j].id,n_new=len(new),n_old=len(mu),counts=dict(n),
                        max_new_when_all_open=raw,min_single_loss=min_loss,best_single=best_single,
                        upper_obj_without_old_work=relax[1]-M.baseline,
                        upper_outside=0 if min_loss is None else raw-min_loss,
                        blocked_at=sorted(failph.items())))
    return dict(case=case,clusters=out)

def extension_plans(g,t,stock,old,j,extend,number=4,max_released=2,verified=False):
    owner,blank,occupied,dem=old_state(t,g.n,old)
    gids={z.id for z in old}
    types={}
    for i,sd in enumerate(stock):
        if i not in gids:types.setdefault(sd,i)
    a=old[j];bit_a=1<<a.v
    aft=[g.reach(x) for x in blank]
    reach_area=0
    for d in range(a.p,a.d):
        passed=g.reach(blank[d]^bit_a)
        new=passed&~aft[d]
        reach_area|=new|g.near(new)
    if not reach_area:return [],[]
    lanes=collections.defaultdict(list)
    for z in old:lanes[z.v].append(z)
    allowed=[]
    for o,b in enumerate(old):
        if o==j or not (reach_area>>b.v&1) or a.d <= b.p-extend or b.d+extend <= a.p:continue
        if not extend and b.p==b.s:continue  # Strictly contained base replacements cannot beat a no-slack lane.
        allowed.append((-(b.s-b.p),b.value,b.id,o))
    allowed.sort()
    packages=[]
    need_cnt=collections.Counter((day,z.v) for z in old for day in (z.p-1,z.d)) if verified else {}
    for _,_,_,idx in allowed[:20]:
        job=old[idx];v=job.v;V=1<<v
        def drop(d,gate):
            z=blank[d]
            if job.p<=d<job.d:z&=~V
            if gate and a.p<=d<a.d:z&=~bit_a
            return bool(g.reach(z)&V)
        lo=max(1,job.p-extend);hi=min(t,job.d+extend)
        saved={}
        for d in range(lo-1,hi+1):saved[d]=(drop(d,0),drop(d,1))
        avail=[]
        if verified:
            unrestricted=[True]*(hi+1)
            for day in range(lo,hi):
                if job.p<=day<job.d:continue
                block=blank[day]
                if a.p<=day<a.d:block&=~bit_a
                need=dem[day]
                off=collections.Counter(z.v for z in (a,job) if day in (z.p-1,z.d))
                for c,m in off.items():
                    if m==need_cnt[day,c]:need&=~(1<<c)
                unrestricted[day]=not (need&~g.reach(block|V))
            bad_prefix=[0]
            for x in unrestricted:bad_prefix.append(bad_prefix[-1]+(not x))
        for s in range(lo,min(job.d,hi-1)+1):
            if not saved[s-1][1]:continue
            for d in range(max(s+1,job.p),hi+1):
                i=types.get((s,d))
                if i is None or not saved[d][1] or (saved[s-1][0] and saved[d][0]):continue
                if any(x!=job and max(x.p,s)<=min(x.d,d) for x in lanes[v]):continue
                z=Job(i,v,s,s,d)
                overlap=min(job.d,z.d)-max(job.p,z.p)+1
                if overlap*2<z.d-z.p+1:continue
                if verified and bad_prefix[d]!=bad_prefix[s]:continue
                # Exact target endpoints under deletion of j and idx. Non-target work handled only downstream.
                avail.append(z)
        avail.sort(key=lambda z:(-z.value,z.s,z.d,z.id))
        for z in avail[:10]:
            packages.append((z.value-job.value,(z,),idx))
        ss=sorted(avail,key=lambda z:(z.p,z.d,z.id))
        for x,z in itertools.combinations(ss,2):
            if x.d<z.p and x.id!=z.id:
                packages.append((x.value+z.value-job.value,(x,z),idx))
    packages.sort(key=lambda x:(-x[0],len(x[1]),x[1],x[2]))
    add=[];changed=[];descs=[]
    for v,zs,idx in packages:
        left=[z for z in zs if z not in add]
        if not left or len(left)+len(add)>number:continue
        if idx not in changed and len(changed)>=max_released:continue
        if idx not in changed:changed.append(idx)
        for z in left:
            add.append(z)
            descs.append((z,idx,old[idx].p<=z.p and z.d<=old[idx].d))
        if len(add)==number:break
    return descs,changed

def compare_ext(dat,case,cap):
    data=(dat/'dev/dev2/in'/f'{case}.txt').read_bytes()
    stable=(dat/'raw-columns-timed'/f'{case}.graph.0.out').read_bytes()
    g,t,stock=read_case(data);old=read_plan(stable,g,stock)
    bundles,_=make_catalogues(g,t,stock,old)
    results=[]
    for j,initial,new,_,_ in bundles:
      row=dict(anchor=old[j].id,n_original=len(new),extra={})
      for kind,extend,verify in [('inner',0,False),('edge',3,False),('safe_edge',3,True)]:
        pack,ext=extension_plans(g,t,stock,old,j,extend,verified=verify)
        pack=[(z,idx,contained) for z,idx,contained in pack if z not in new]
        if not pack:continue
        mu=tuple(list(initial)+[idx for idx in ext if idx not in initial])
        mset=set(mu)
        M=Model(g,t,[z for i,z in enumerate(old) if i not in mset],[old[i] for i in mu],
                tuple(new)+tuple(z for z,_,_ in pack))
        appendmask=sum(1<<(M.a+len(new)+i) for i in range(len(pack)))
        bad={1<<i for i in range(M.a,M.m) if M.failed(1<<i) is not None}
        shadow=optimize(M,cap,drop=appendmask,learn=bad.copy())
        sol=optimize(M,cap,learn=bad.copy())
        one=optimize(M,cap,limit=1,learn=bad.copy())
        two=optimize(M,cap,limit=2,learn=bad.copy())
        orig=optimize(M,cap,limit=4,learn=bad.copy())
        cnt=collections.Counter()
        for i,(z,neighbor,inside) in enumerate(pack):
            idx=M.a+len(new)+i
            choose=1<<idx
            fail=M.failed(choose)
            cnt['possible_after_open']+=fail is None
            cnt['frozen_failure']+=fail is not None and fail[2]==0
            cnt['own_failure']+=fail is not None and fail[2]!=0
            rem=(1<<mu.index(j))|(1<<mu.index(neighbor))
            choose|=M.start&~rem
            solo=not any(c&choose==c for c in M.conflicts) and M.failed(choose) is None
            cnt['possible_with_two_named_deletions']+=solo
            cnt['contained']+=inside
            if inside or verify:
                assert solo  # Dominance + proven target endpoints at catalogue creation.
        for outcome in (shadow,sol,one,two,orig):
            if outcome[0] is not None:assert sequential_replay(g,t,take(M,outcome[0]))
        row['extra'][kind]=dict(add=[(dataclasses.astuple(z),dataclasses.astuple(old[idx]),inside) for z,idx,inside in pack],
              anc=old[j].id,initial_unary_proofs=len(bad),mutable=[dataclasses.astuple(old[i]) for i in mu],counts=dict(cnt),
              shadow=arm_flat(shadow,M),one=arm_flat(one,M),two=arm_flat(two,M),four=arm_flat(orig,M),
              joint=arm_flat(sol,M),diff=dict(
                  off=[] if sol[0] is None else [dataclasses.astuple(z) for z in sorted(set(old)-set(take(M,sol[0])))],
                  on=[] if sol[0] is None else [dataclasses.astuple(z) for z in sorted(set(take(M,sol[0]))-set(old))]))
      results.append(row)
    return dict(case=case,old=sum(z.value for z in old),clusters=results)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('data',type=Path,nargs='?')
    p.add_argument('--mode',choices=['original','diagnosis','replacement'],default='original')
    p.add_argument('--start',type=int,default=0)
    p.add_argument('--cases',type=int,default=8)
    p.add_argument('--cap',type=int,default=2500)
    p.add_argument('--no-units',action='store_true')
    a=p.parse_args()
    if a.mode=='original' and not a.no_units:
        print(json.dumps({'synthetic':genuine_units()},separators=(',',':')),flush=True)
    if a.data is not None:
        f={'original':case_study,'diagnosis':diag,'replacement':compare_ext}[a.mode]
        for j in range(a.start,a.start+a.cases):
            print(json.dumps(f(a.data,f'{j:04}',a.cap),separators=(',',':')),flush=True)
if __name__=='__main__': main()
