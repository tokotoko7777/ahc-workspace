"""Exact primal season model on a small core with singly attached tree branches."""
from collections import Counter
from itertools import product
from typing import NamedTuple

class Cal(NamedTuple):
    h: int
    a: int
    b: int
    used: tuple
    crops: tuple

def require(ok, why):
    if not ok:
        raise ValueError(why)

class Solver:
    def __init__(self, spec, shape, budget):
        self.spec, self.shape, self.budget = spec,shape,budget
        self.t=spec["months"]
        self.n=len(shape["points"])
        self.entry=shape["entry"]
        self.core=frozenset(shape["core"])
        self.gates=tuple(sorted(shape["cultivated_gates"]))
        self.types=sorted(set(tuple(x) for x in spec["stock"]))
        tmap={val:i for i,val in enumerate(self.types)}
        groups=[[] for _ in self.types]
        for idx,val in enumerate(spec["stock"]):
            groups[tmap[tuple(val)]].append(idx)
        self.ids=tuple(tuple(g) for g in groups)
        self.capacity=tuple(map(len,groups))
        self.zero=tuple(0 for _ in self.types)
        self.weights=tuple(d-s+1 for s,d in self.types)
        self.adj=[[] for _ in range(self.n)]
        for a,b in shape["edges"]:
            self.adj[a].append(b)
            self.adj[b].append(a)
        self.allowed=set(self.gates).union(*(set(b["cells"]) for b in shape["branches"]))
        self.calls=Counter()
        self.locals=self.local_cals()
        self.branches=[self.tree(b["root"], b["port"], set(b["cells"])) for b in shape["branches"]]

    def value(self, u):
        return sum(w*c for w,c in zip(self.weights,u,strict=True))

    def local_cals(self):
        acc=[]
        use=list(self.zero)
        seq=[]
        def walk(i,h,a,b,both):
            if i==len(self.types):
                acc.append(Cal(h,a,b,tuple(use),tuple(seq)))
                return
            walk(i+1,h,a,b,both)
            s,d=self.types[i]
            for p in range(1,s+1):
                occupation=(1<<(d+1))-(1<<p)
                if both&occupation:
                    continue
                use[i]=1
                seq.append((i,p))
                walk(i+1,h|(1<<d),a|(1<<(p-1)),b|(occupation^(1<<d)),both|occupation)
                seq.pop()
                use[i]=0
        walk(0,0,0,0,0)
        self.calls["local_calendars"]=len(acc)
        return acc

    def add(self, before, after, slot):
        self.calls["total_vector_attempts"]+=1
        if self.calls["total_vector_attempts"]>self.budget:
            raise RuntimeError("configured frontier vector limit")
        self.calls[slot]+=1
        trial=tuple(x+y for x,y in zip(before,after,strict=True))
        if any(a>b for a,b in zip(trial,self.capacity,strict=True)):
            self.calls["inventory_rejections"]+=1
            return None
        return trial

    @staticmethod
    def keep(table,key,placements):
        current=table.get(key)
        if current is None or placements<current:
            table[key]=placements

    def tree(self, at, source, cells):
        rests=[self.tree(v,at,cells) for v in sorted(self.adj[at]) if v in cells and v!=source]
        offers={}
        for choice in self.locals:
            plant=tuple((at,i,p) for i,p in choice.crops)
            openbit=choice.b
            sub={(choice.h,choice.a,choice.used):plant}
            for children in rests:
                new={}
                for (h,a,u), plans in sub.items():
                    for (hh,aa,v), child in children.items():
                        self.calls["tree_compatibility_checks"]+=1
                        if (hh|aa)&openbit:
                            self.calls["ancestor_blocked"]+=1
                            continue
                        w=self.add(u,v,"tree_vector_attempts")
                        if w is not None:
                            key=(h|hh,a|aa,w)
                            self.keep(new,key,tuple(sorted(plans+child)))
                sub=new
            for info,pl in sub.items():
                self.keep(offers,info,pl)
        self.calls["branch_internal_rows"]+=len(offers)
        return offers

    def reachable(self, block, valid):
        if block>>self.entry&1:
            return 0
        visited=1<<self.entry
        stack=[self.entry]
        while stack:
            u=stack.pop()
            for v in self.adj[u]:
                if v in valid and not (block|visited)>>v&1:
                    visited|=1<<v
                    stack.append(v)
        return visited

    def core_masks(self, choices):
        avail=[0 for _ in self.shape["branches"]]
        for t in range(self.t+1):
            mask=0
            for v,c in zip(self.gates,choices,strict=True):
                mask|=((c.b>>t)&1)<<v
            access=self.reachable(mask,self.core)
            self.calls["core_phase_checks"]+=1
            for v,c in zip(self.gates,choices,strict=True):
                if ((c.h|c.a)>>t&1) and not (access>>v&1):
                    self.calls["core_work_rejections"]+=1
                    return None
            for i,b in enumerate(self.shape["branches"]):
                avail[i]|=((access>>b["port"])&1)<<t
        return tuple(avail)

    def gate_signature(self,placements):
        return tuple(sorted((v,*self.types[i],p) for v,i,p in placements))

    def ids_for(self, placements):
        used=[0 for _ in self.types]
        out=[]
        for v,i,p in sorted(placements):
            require(used[i]<len(self.ids[i]),"true stock Id restoration")
            out.append((self.ids[i][used[i]],v,p))
            used[i]+=1
        require(len({r[0] for r in out})==len(out),"Id reused")
        return tuple(sorted(out))

    def independent_phase_check(self, placements):
        used=set()
        intervals=[0]*self.n
        h=[0]*self.n; a=h.copy(); b=h.copy()
        for pid,v,p in placements:
            if not(0<=pid<len(self.spec["stock"]) and pid not in used and v in self.allowed):
                return False
            s,d=self.spec["stock"][pid]
            if not 1<=p<=s:
                return False
            live=(1<<(d+1))-(1<<p)
            if intervals[v]&live:
                return False
            intervals[v]|=live
            h[v]|=1<<d
            a[v]|=1<<(p-1)
            b[v]|=live^(1<<d)
            used.add(pid)
        for t in range(self.t+1):
            closed=sum(((s>>t)&1)<<v for v,s in enumerate(b))
            reach=self.reachable(closed,range(self.n))
            jobs=sum((((x|y)>>t)&1)<<v for v,(x,y) in enumerate(zip(h,a,strict=True)))
            if jobs&~reach:
                return False
        return True

    def table_row(self, core_cals, u, signature):
        access=self.core_masks(core_cals)
        if access is None:
            return None
        roots=[tuple((count,pp) for (h,a,count),pp in offers.items() if not ((h|a)&~openbits))
               for offers,openbits in zip(self.branches,access,strict=True)]
        data={u:signature}
        alone=[]
        for branches in roots:
            sub={}
            for vu,plan in branches:
                w=self.add(u,vu,"isolated_projection")
                if w is not None:
                    self.keep(sub,w,plan)
            require(bool(sub),"empty branch always available")
            alone.append(max(self.value(w)-self.value(u) for w in sub))
            merged={}
            for prev,old in data.items():
                for count,pp in sub.items():
                    # sub counts include the real gate stock. Only add the incremental branch usage.
                    addition=tuple(s-g for s,g in zip(count,u,strict=True))
                    actual=self.add(prev,addition,"cross_branch_vector_attempts")
                    if actual is not None:
                        self.keep(merged,actual,tuple(sorted(old+pp)))
            data=merged
        require(bool(data),"empty branches must keep fixed gate")
        val=max(map(self.value,data))
        best=min(p for counts,p in data.items() if self.value(counts)==val)
        return dict(gate=self.gate_signature(signature), gate_value=self.value(u), isolated_gain=alone,
                    order_upper=self.value(u)+sum(alone), full_value=val, plan=self.ids_for(best),
                    port_timeline=access)

    def solve(self):
        table={}
        for cals in product(self.locals,repeat=len(self.gates)):
            self.calls["raw_core_calendar_products"]+=1
            usage=self.zero
            for c in cals:
                usage=self.add(usage,c.used,"core_inventory_attempts")
                if usage is None:
                    break
            if usage is None:
                continue
            selected=tuple(sorted((v,k,p) for v,c in zip(self.gates,cals,strict=True) for k,p in c.crops))
            row=self.table_row(cals,usage,selected)
            if row is not None:
                key=row["gate"]
                require(key not in table,"duplicate canonical gate plan")
                require(row["full_value"]<=row["order_upper"],"relaxation below strict optimum")
                table[key]=row
        assert () in table
        self.calls["legal_gate_keys"]=len(table)
        gate_top=max(x["gate_value"] for x in table.values())
        g=tuple(sorted(k for k,v in table.items() if v["gate_value"]==gate_top))
        branch_keys=[]
        branch_scores=[]
        for b in range(len(self.branches)):
            highest=max(x["gate_value"]+x["isolated_gain"][b] for x in table.values())
            branch_keys.append(tuple(sorted(k for k,x in table.items() if x["gate_value"]+x["isolated_gain"][b]==highest)))
            branch_scores.append(highest)
        strong=tuple(sorted(set([(),*g]).union(*map(set,branch_keys))))
        m=len(strong)
        no_joint=[()]+sorted((k for k in table if k), key=lambda k:(-table[k]["gate_value"],k))[:m-1]
        with_joint=[()]+sorted((k for k in table if k), key=lambda k:(-table[k]["order_upper"],k))[:m-1]
        require(len(set(no_joint))==len(set(with_joint))==m,"equal gate counts")
        candidates={"joint":tuple(sorted(table)),"open_only":((),),"gate_only_then_refill":g,
                    "best_single_then_refill":strong,"C0":tuple(sorted(no_joint)),"C1":tuple(sorted(with_joint))}
        choices={}
        for arm,keys in candidates.items():
            chosen=min(keys,key=lambda k:(-table[k]["full_value"],k))
            choices[arm]=dict(gate=chosen,value=table[chosen]["full_value"],plan=table[chosen]["plan"],
                              candidates=len(keys))
        return dict(table=table,arms=choices,keys=candidates,all_tied_singles=branch_keys,
                    isolated_single_scores=branch_scores,counters=dict(self.calls),m=m)
