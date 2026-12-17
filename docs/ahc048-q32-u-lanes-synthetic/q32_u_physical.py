#!/usr/bin/env python3
"""Artificial-only AHC048 Q32 two-ended pure-color U-lanes; no scorer/solver."""
from collections import Counter, deque
from fractions import Fraction
import argparse
import hashlib
import json

N=20
BUS_COL=9
Q=32
q=16
BUS=BUS_COL


class Rejected(RuntimeError):
    pass


def require(ok, label):
    if not ok:
        raise Rejected(label)


def xy(r,c):
    return r*N+c


def edge(u,v):
    r,c=divmod(u,N)
    s,d=divmod(v,N)
    require(abs(r-s)+abs(c-d)==1,"edge not a Manhattan neighbor")
    return min(u,v),max(u,v)


def layout():
    paths=[]
    gA,gB=[],[]
    edges={edge(xy(r,BUS_COL),xy(r+1,BUS_COL)) for r in range(N-1)}
    for r in range(0,N,2):
        for cols in (tuple(range(8,-1,-1)),tuple(range(10,19))):
            path=tuple(xy(r,c) for c in cols)+tuple(xy(r+1,c) for c in reversed(cols))
            path_edge=tuple(edge(a,b) for a,b in zip(path,path[1:]))
            start=edge(xy(r,BUS_COL),path[0])
            end=edge(xy(r+1,BUS_COL),path[-1])
            edges.update(e for j,e in enumerate(path_edge) if j!=q-1)
            edges.add(end)
            gA.append(start)
            gB.append(end)
            paths.append(path)
    require(len(paths)==20 and all(len(p)==18 for p in paths),"number and size of paths")
    require(len({x for p in paths for x in p})==360 and len(set(gA+gB))==40,"disjoint lane ports")
    require(len(edges)==359,"initial walls arithmetic invariant")
    return paths,gA,gB,edges


class Lane:
    def __init__(self):
        self.a=0
        self.b=-1
        self.h=False

    def full(self):
        return max(0,self.b-self.a+1)

    def stock(self):
        return 2*self.full()+int(self.h)


def canonical_recipe(rec,K):
    require(isinstance(rec,dict) and 1<=len(rec)<=3,"bad support")
    require(all(type(k) is int and 0<=k<K and type(n) is int and 1<=n<=Q
                for k,n in rec.items()) and sum(rec.values())==Q,"bad weights")
    return dict(sorted(rec.items()))


class Planner:
    def __init__(self,K,defect=None):
        require(1<=K<=N,"color domain")
        self.K=K
        self.paths,self.gA,self.gB,self.initial=layout()
        self.open=set(self.initial)
        self.state=[Lane() for _ in range(K)]
        self.actions=[]
        self.trace=[]
        self.stats=Counter()
        self.initialized=set()
        self.defect=defect

    def oper(self,i,op,stamp,b=-1):
        r,c=divmod(i,N)
        if op==1:
            self.actions.append((1,r,c,b))
        else:
            require(op==2,"unexpected direct action")
            self.actions.append((2,r,c))
        self.stats[stamp]+=1

    def toggle(self,e,want,stamp):
        require((e in self.open)!=want,("redundant controlled toggle",e,stamp))
        if want: self.open.add(e)
        else: self.open.remove(e)
        a,b=e
        self.actions.append((4,*divmod(a,N),*divmod(b,N)))
        self.stats[stamp]+=1

    def e(self,k,i):
        p=self.paths[k]
        require(0<=i<len(p)-1,("path edge",i))
        return edge(p[i],p[i+1])

    def load(self,k):
        s=self.state[k]
        require(s.stock()==0,"cannot load a nonempty pure batch")
        before=len(self.actions)
        if self.gA[k] in self.open: self.toggle(self.gA[k],False,"reset_wall")
        boundary=self.e(k,q-1)
        if boundary in self.open: self.toggle(boundary,False,"reset_wall")
        for j in range(len(self.paths[k])-1):
            e=self.e(k,j)
            if e!=boundary and e not in self.open:
                self.toggle(e,True,"reset_wall")
        require(len(self.actions)-before<=(3 if k in self.initialized else 0),"reset exceeds wall bound")
        if k in self.initialized: self.stats["recharge"]+=1
        self.initialized.add(k)
        self.oper(self.paths[k][0],1,"mixed_pour",k)
        self.state[k]=Lane()
        self.state[k].b=q-1

    def prepare_draw(self,k,demand):
        s=self.state[k]
        part,parity=divmod(demand,2)
        attach=[]
        if parity:
            self.stats["odd_visits"]+=1
            if s.h:
                j=s.b+1  # release previously isolated half; keep its inner wall closed
                attach.append((self.e(k,j),"right_release_wall"))
                self.stats["half_releases"]+=1
                s.h=False
            else:
                # Two dry end cells guarantee j+2 exists, even at full capacity.
                j=s.b
                require(s.a<=j and j+2<len(self.paths[k]),"no full cell and dry splitting neighbor")
                if self.defect!="unisolated_split":
                    self.toggle(self.e(k,j+1),False,"right_create_wall")
                if s.a<j:
                    self.toggle(self.e(k,j-1),False,"right_create_wall")
                self.toggle(self.e(k,j),True,"right_create_wall")
                self.toggle(self.e(k,j),False,"right_create_wall")
                if self.defect!="unisolated_split":
                    attach.append((self.e(k,j+1),"right_create_wall"))
                s.b-=1
                s.h=True
                self.stats["half_creates"]+=1
        require(0<=part<=s.full(),"whole draw exceeds stock")
        if part:
            self.stats["whole_visits"]+=1
            j=s.a+part-1
            if j<s.b: self.toggle(self.e(k,j),False,"left_wall")
            if s.a>0:
                attach.append((self.e(k,s.a-1),"left_wall"))
            else:
                attach.append((self.gA[k],"left_wall"))
            s.a+=part
        return attach

    def do(self,rec):
        rec=canonical_recipe(rec,self.K)
        before=[s.stock() for s in self.state]
        if len(rec)==1:
            self.stats["direct"]+=1
            self.stats["direct_with_live_stock"]+=int(any(before))
            k=next(iter(rec))
            self.oper(BUS,1,"direct_pour",k)
        else:
            for k,d in rec.items():
                need=before[k] or Q
                require(d<=need,f"no-wrap: color={k}, demand={d}, ready={before[k]}")
            for k in rec:
                if not before[k]:
                    self.load(k)
            waiting=[]
            for k,d in rec.items():
                add=self.prepare_draw(k,d)
                if self.defect=="eager_draw":
                    for e,stamp in add: self.toggle(e,True,stamp)
                else:
                    waiting.extend(add)
            for e,stamp in waiting:
                self.toggle(e,True,stamp)
            self.stats["mixed"]+=1
        self.oper(BUS,2,"serve")
        after=[s.stock() for s in self.state]
        predicted=before[:]
        if len(rec)>1:
            for k,d in rec.items(): predicted[k]=(predicted[k] or Q)-d
        require(after==predicted,"symbolic stock differs")
        self.trace.append({"stock":after,"half":[int(s.h) for s in self.state]})
        self.stats["ready_one_seen"]+=int(1 in after)
        self.stats["stock_max_live"]=max(self.stats["stock_max_live"],sum(x>0 for x in after))

    def bounds(self):
        a=self.stats
        H=len(self.trace); M=a["mixed"]
        V=a["mixed_pour"]+a["direct_pour"]
        walls=a["reset_wall"]+a["left_wall"]+a["right_create_wall"]+a["right_release_wall"]
        need_end=sum(s.h for s in self.state)
        remain=sum(s.stock() for s in self.state)
        require(a["half_creates"]-a["half_releases"]==need_end<=self.K,"half count telescope")
        require(a["odd_visits"]==a["half_creates"]+a["half_releases"]<=2*M,"odd visit parity")
        require(a["mixed_pour"]-M>=0 and (V-H)*Q==remain and (0<=V-H<self.K),
                "material and exact conservation")
        require(a["reset_wall"]<=3*a["recharge"]<=3*M,"reset whole bound")
        require(a["left_wall"]<=2*a["whole_visits"]<=6*M,"left whole wall bound")
        require(a["right_create_wall"]<=5*a["half_creates"] and
                a["right_release_wall"]==a["half_releases"] and
                a["right_create_wall"]+a["right_release_wall"]<=6*M+2*self.K,
                "right wall bound")
        require(len(self.actions)==H+V+walls<=2*H+15*M+3*self.K,"full action budget")
        return {"V":V,"H":H,"M":M,"walls":walls,"ops":len(self.actions),
                "conservative_O":2*H+15*M+3*self.K,"end_units":remain}

    def wire(self):
        rows=[]
        for r in range(N):
            rows.append(" ".join(str(int(edge(xy(r,c),xy(r,c+1)) not in self.initial))
                                 for c in range(N-1)))
        for r in range(N-1):
            rows.append(" ".join(str(int(edge(xy(r,c),xy(r+1,c)) not in self.initial))
                                 for c in range(N)))
        rows.extend(" ".join(map(str,a)) for a in self.actions)
        return ("\n".join(rows)+"\n").encode("ascii")


def independent_owner():
    # Derived separately from rectangles, not the planner's port map:
    # even color owns left 2x9 rectangle, odd color owns right 2x9.
    answer={}
    for m in range(N*N):
        r,c=divmod(m,N)
        if 0<=c<=8: answer[m]=2*(r//2)
        if 10<=c<=18: answer[m]=2*(r//2)+1
    return answer


class Replay:
    def __init__(self,raw,recipes,K):
        rows=[tuple(map(int,line.split())) for line in raw.splitlines()]
        require(len(rows)>=39,"short board")
        # Build graph from independently parsed horizontal/vertical wall arrays.
        self.g=[set() for _ in range(400)]
        for r,row in enumerate(rows[:20]):
            require(len(row)==19,"horizontal wall width")
            for c,v in enumerate(row):
                require(v in (0,1),"wall value")
                if v==0: self.link(r*20+c,r*20+c+1)
        for r,row in enumerate(rows[20:39]):
            require(len(row)==20,"vertical wall width")
            for c,v in enumerate(row):
                require(v in (0,1),"wall value")
                if v==0: self.link(r*20+c,(r+1)*20+c)
        self.labels,self.groups=self.flood()
        self.mass=[{} for _ in self.groups]
        self.ops=rows[39:]
        self.expected=recipes
        self.K=K
        self.literal_pours=Counter()
        self.output_mass=Counter()
        self.stock=[0]*K
        self.pure_loaded=Counter()
        self.owner=independent_owner()
        self.i=0
        self.snapshots=[]
        self.trace=Counter()

    def link(self,u,v):
        self.g[u].add(v); self.g[v].add(u)

    def flood(self):
        labels=[-1]*400
        groups=[]
        for u in range(400):
            if labels[u]>=0: continue
            c=len(groups)
            labels[u]=c
            queue=deque([u])
            group=[]
            while queue:
                v=queue.popleft()
                group.append(v)
                for w in self.g[v]:
                    if labels[w]<0:
                        labels[w]=c
                        queue.append(w)
            groups.append(group)
        require(sum(map(len,groups))==400,"graph missed a cell")
        return labels,groups

    def recompute(self):
        old_groups,old_masses=self.groups,self.mass
        self.labels,self.groups=self.flood()
        self.mass=[{} for _ in self.groups]
        # General connected-well semantics: after an edge split, a uniform old
        # well contributes equal mass per square to each new component.
        for points,aliquot in zip(old_groups,old_masses,strict=True):
            if not aliquot: continue
            share=Counter(self.labels[cell] for cell in points)
            for j,ct in share.items():
                dst=self.mass[j]
                dil=Fraction(ct,len(points))
                for color,volume in aliquot.items():
                    dst[color]=dst.get(color,0)+volume*dil

    @staticmethod
    def cell(i,j):
        require(0<=i<20 and 0<=j<20,"action cell outside board")
        return 20*i+j

    def one(self,action):
        op=action[0]
        arity={1:4,2:3,4:5}
        require(op in arity and len(action)==arity[op],"action type/arity")
        u=self.cell(*action[1:3])
        j=self.labels[u]
        if op==4:
            v=self.cell(*action[3:5])
            r,c=divmod(u,20)
            t,d=divmod(v,20)
            require(abs(t-r)+abs(d-c)==1,"toggle not a Manhattan neighbor")
            if v in self.g[u]:
                self.g[u].remove(v); self.g[v].remove(u)
            else:
                self.link(u,v)
            self.recompute()
            return
        if op==1:
            k=action[3]
            require(0<=k<self.K,"invalid pure tube")
            require(not self.mass[j] and Q*len(self.groups[j])>=Q,
                    "pour should enter empty full-capacity well")
            self.mass[j]={k:Fraction(Q)}
            self.literal_pours[k]+=1
            return
        require(self.i<len(self.expected),"too many deliveries")
        target=self.expected[self.i]
        delivered=self.mass[j]
        require(sum(delivered.values())==Q and delivered==target,
                f"delivery mismatch at index {self.i}: {delivered} != {target}")
        self.mass[j]={}
        for k,v in target.items(): self.output_mass[k]+=v
        old=self.stock[:]
        if len(target)==1:
            self.pure_loaded[next(iter(target))]+=1
            self.trace["independent_direct_with_lives"]+=int(any(old))
        else:
            for k,v in target.items():
                available=self.stock[k]
                if available==0:
                    available=Q
                    self.pure_loaded[k]+=1
                require(v<=available,"independent no-wrap stock")
                self.stock[k]=available-v
        rem=Counter()
        half=[0]*self.K
        for component,amt in zip(self.groups,self.mass,strict=True):
            if not amt: continue
            require(len(amt)==1,"mixed residue after serving")
            k,v=next(iter(amt.items()))
            require(all(self.owner.get(x)==k for x in component),"pure stock in a wrong rectangle/collector")
            require(0<v<=Q*len(component),"volume/capacity")
            density=v/len(component)
            require(density==2 or (density==1 and len(component)==1),"unexpected pure density")
            if density==1: half[k]+=1
            rem[k]+=v
        require(all(half[k]<=1 and half[k]==self.stock[k]%2 for k in range(self.K)),
                "half stock parity mismatch")
        require([rem[k] for k in range(self.K)]==self.stock,"independent retained stock differs")
        require(self.literal_pours==self.pure_loaded and
                all(self.literal_pours[k]*Q==self.output_mass[k]+rem[k] for k in range(self.K)),
                "source injection/delivery/residue conservation")
        self.snapshots.append({"stock":self.stock[:],"half":half})
        self.i+=1

    def run(self):
        for a in self.ops: self.one(a)
        require(self.i==len(self.expected),"missing deliveries")
        return self


def a_only_half(repeat=False):
    out=[]
    small=1
    prior=None
    for _ in range(Q):
        row={0:1}
        if prior is not None:
            row[prior]=small-1
        if small<Q:
            chosen=1 if prior!=1 else 2
            row[chosen]=Q-small
            prior=chosen
        out.append(row)
        small+=1
    if repeat:
        out.extend(({2:Q},{0:1,1:31}))
    return out


def fixtures():
    dense=[]
    for i in range(0,20,2):
        dense.append({i:13,i+1:19})
    dense.append({17:32})  # all twenty colors remain live during a direct serving
    for i in range(0,20,2):
        dense.append({i:19,i+1:13})
    dense.extend(({0:32},{18:17,19:15},{18:15,19:17}))
    return [
        ("odd_pair_cycles",2,[{0:x,1:32-x} for x in (3,29,1,31,15,17,9,23)]),
        ("half_held_through_even",3,[{0:5,1:27},{0:6,1:2,2:24},{0:21,1:3,2:8},
                                        {0:16,2:16},{0:16,2:16}]),
        ("right_only_then_reload",3,a_only_half(True)),
        ("all_twenty_retained",20,dense),
        ("empty_and_pure_bypass",3,[{0:32},{0:16,1:16},{0:32},{0:16,1:16},
                                     {2:32},{0:15,1:17},{0:17,1:15}]),
    ]


def vectors():
    """Deterministic independent ready-cap, direct-safe variety, no external data."""
    out=[]
    ready=[0]*20
    for i in range(30):
        if i%7==0:
            out.append({(i*13+3)%20:32})
            continue
        r=sorted(range(20),key=lambda k:((i*131+k*61)%197,k))
        row={}
        for j,k in enumerate(r[:3]):
            cap=ready[k] or Q
            left=Q-sum(row.values())
            take=min(cap,left,1+((i*17+k*23)%13) if j==0 else left)
            if take:
                row[k]=take
        if len(row)<2 or sum(row.values())!=Q:
            out.append({r[0]:Q})
            continue
        for k,t in row.items():
            ready[k]=(ready[k] or Q)-t
        out.append(row)
    return out


def build(K,rows,defect=None):
    p=Planner(K,defect)
    for rec in rows: p.do(rec)
    return p


def test_wrap():
    p=build(2,[{0:16,1:16}])
    before=p.wire()
    s=[a.stock() for a in p.state]
    try: p.do({0:17,1:15})
    except Rejected as ex:
        require(str(ex)=="no-wrap: color=0, demand=17, ready=16","wrong no-wrap failure")
        require(p.wire()==before and [a.stock() for a in p.state]==s,"failed draw mutated completed plan")
        return str(ex)
    raise Rejected("impossible no-wrap was accepted")


def audit(name,K,rows):
    p=build(K,rows)
    numbers=p.bounds()
    wire=p.wire()
    b=Replay(wire,rows,K).run()
    require(p.trace==b.snapshots,"physical draw/retain/reload trace differs")
    require(p.stats["direct_with_live_stock"]==b.trace["independent_direct_with_lives"],"direct bypass trace differs")
    if name=="right_only_then_reload":
        require([q["stock"][0] for q in b.snapshots[:32]]==list(range(31,-1,-1)),
                "32 consecutive half withdrawals not witnessed")
        require(b.snapshots[32]["stock"][0]==0 and b.snapshots[33]["stock"][0]==31,
                "pure bypass/next odd refill from zero not witnessed")
        require(p.gA[0] not in p.open and b.literal_pours[0]==2,"right-only exhausted and refilled")
    if name=="half_held_through_even":
        require(b.snapshots[0]["half"]==b.snapshots[1]["half"]==[1,1,0] and
                b.snapshots[2]["stock"]==[0,0,0],"even quantity perturbed a held half")
    if name=="all_twenty_retained":
        require(p.stats["stock_max_live"]==20 and
                b.snapshots[9]==b.snapshots[10] and p.stats["direct_with_live_stock"]==1,
                "direct draw with 20 live pure colors wasn't tested")
    return {"case":name,"K":K,"proof":numbers,"counters":dict(p.stats),
            "last_stock":b.snapshots[-1]["stock"],
            "trace_sha256":hashlib.sha256(json.dumps(b.snapshots,sort_keys=True).encode()).hexdigest(),
            "operation_sha256":hashlib.sha256(wire).hexdigest()}


def defect_audit():
    choices=[("eager_draw","split second color after first reaches the collector"),
             ("unisolated_split","omit isolation of the tail neighbor from the collector")]
    out=[]
    for bug,description in choices:
        rows=[{0:1,1:31}]
        p=build(2,rows,bug)
        try: Replay(p.wire(),rows,2).run()
        except Rejected as ex:
            require(str(ex).startswith("delivery mismatch at index 0"),"unrelated negative proof")
            out.append({"fault":bug,"reason":description,"replay_rejected":str(ex)})
        else: raise Rejected(f"artificial invalid physics passed: {bug}")
    return out


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-fixture",default="")
    args=parser.parse_args()
    r=fixtures()+[("mixed_caps_and_bypass",20,vectors())]
    if args.emit_fixture:
        name,K,rows=next(x for x in r if x[0]==args.emit_fixture)
        print(build(K,rows).wire().decode("ascii"),end="")
        return
    n=[audit(name,K,rows) for name,K,rows in r]
    print(json.dumps({"fixture":"artificial only","board":20,"subunit_denominator":32,
                      "tested":[x["case"] for x in n],"case_results":n,
                      "negative_no_wrap":test_wrap(),"negative_replay":defect_audit(),
                      "delivered_total":sum(x["proof"]["H"] for x in n),
                      "clock_or_real_inputs":False,"operation_upper_H1000_K20":17060},
                     ensure_ascii=True,sort_keys=True,indent=2))


if __name__=="__main__":
    main()
