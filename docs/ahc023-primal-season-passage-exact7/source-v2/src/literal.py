"""Independent all-real-ID reference. Simulate actual operation order, not phase masks."""
from collections import deque

class Literal:
    def __init__(self,case,shape,node_cap):
        self.T=case["months"]
        self.plants=case["stock"]
        self.R=shape["entry"]
        self.C=set(shape["cultivated_gates"])
        self.sites=sorted(self.C|{v for b in shape["branches"] for v in b["cells"]})
        self.n=len(shape["points"])
        self.zone={v:j for j,b in enumerate(shape["branches"]) for v in b["cells"]}
        self.zones=len(shape["branches"])
        self.graph=[[] for _ in range(self.n)]
        for v,w in shape["edges"]:
            self.graph[v].append(w)
            self.graph[w].append(v)
        self.node_cap=node_cap
        self.states=0;self.calls=0;self.scan=0;self.leaves=0;self.feasible=0
        self.overlaps=0
        self.real_check=0

    def touch(self,aim,seeded):
        self.calls+=1
        if self.R in seeded and aim!=self.R:
            return False
        q=deque([self.R])
        visited={self.R}
        while q:
            v=q.popleft()
            if v==aim:
                return True
            for w in self.graph[v]:
                self.scan+=1
                if not w in visited and (w==aim or w not in seeded):
                    visited.add(w)
                    q.append(w)
        return False

    def calendar(self,assign,return_order=False):
        self.real_check+=1
        taking=[False]*len(self.plants)
        seasons=[set() for _ in range(self.n)]
        plan=[dict(plant=[],harvest=[]) for _ in range(self.T+1)]
        for idi,v,p in assign:
            if not (isinstance(idi,int) and 0<=idi<len(self.plants) and v in self.sites and not taking[idi]):
                return None
            taking[idi]=True
            s,d=self.plants[idi]
            if not 1<=p<=s:
                return None
            occ=set(range(p,d+1))
            if seasons[v].intersection(occ):
                return None
            seasons[v].update(occ)
            plan[p]["plant"].append((idi,v))
            plan[d]["harvest"].append((idi,v))
        def order(pending,occupied,planting,failed):
            self.states+=1
            if self.states>self.node_cap:
                raise RuntimeError("literal operation state cap")
            if not pending:
                return ()
            if pending in failed:
                # For this phase of this plan, pending uniquely specifies the live cells.
                return None
            for k,(idi,v) in enumerate(pending):
                if (planting and v in occupied) or (not planting and v not in occupied):
                    continue
                if not self.touch(v,occupied):
                    continue
                follow=occupied|{v} if planting else occupied-{v}
                fill=order(pending[:k]+pending[k+1:],follow,planting,failed)
                if fill is not None:
                    return ((idi,v),)+fill
            failed.add(pending)
            return None
        stock=set()
        track=[]
        for month in range(1,self.T+1):
            for action in ("plant","harvest"):
                steps=tuple(sorted(plan[month][action]))
                if steps:
                    seq=order(steps,stock,action=="plant",set())
                    if seq is None:
                        return None
                    for idi,v in seq:
                        if action=="plant":
                            stock.add(v)
                        else:
                            stock.remove(v)
                        if return_order:
                            track.append([month,action,idi,v])
        assert not stock
        return tuple(track) if return_order else True

    def score(self,assign):
        return sum(self.plants[i][1]-self.plants[i][0]+1 for i,_,_ in assign)

    def gate_key(self,assign):
        return tuple(sorted((v,self.plants[i][0],self.plants[i][1],p)
                            for i,v,p in assign if v in self.C))

    def all_counts(self,leaf_cap):
        bound=1
        for s,_ in self.plants:
            bound*=1+len(self.sites)*s
        if not bound<=leaf_cap:
            raise RuntimeError("declared raw artificial leaves upper bound exceeded")
        data={}
        plan=[]
        # Only closed-interval overlap is pruned before the literal simulator.
        last_work=[set() for _ in range(self.n)]
        def enumerate_all(k):
            if k==len(self.plants):
                self.leaves+=1
                if self.leaves>leaf_cap:
                    raise RuntimeError("literal leaf cap")
                if self.calendar(plan) is None:
                    return
                self.feasible+=1
                value=self.score(plan)
                k0=self.gate_key(plan)
                location={self.zone[v] for _,v,_ in plan if v not in self.C}
                row=data.setdefault(k0,dict(standalone=-1,whole=-1,on=[-1]*self.zones,plan=None))
                chosen=tuple(plan)
                if value>row["whole"] or (value==row["whole"] and chosen<row["plan"]):
                    row.update(whole=value,plan=chosen)
                if not location:
                    row["standalone"]=max(value,row["standalone"])
                for b in range(self.zones):
                    if location.issubset({b}):
                        row["on"][b]=max(value,row["on"][b])
                return
            enumerate_all(k+1)
            s,d=self.plants[k]
            for v in self.sites:
                for p in range(1,s+1):
                    dates=set(range(p,d+1))
                    if last_work[v]&dates:
                        self.overlaps+=1
                        continue
                    last_work[v].update(dates)
                    plan.append((k,v,p))
                    enumerate_all(k+1)
                    plan.pop()
                    last_work[v].difference_update(dates)
        enumerate_all(0)
        return self.finish(data,bound)

    def finish(self,data,bound):
        rows={}
        for gate,val in data.items():
            score=val["standalone"]
            if score<0 or any(x<score for x in val["on"]):
                raise ValueError("independently missing idle choice")
            independent=[x-score for x in val["on"]]
            rows[gate]=dict(gate=gate,gate_value=score,isolated_gain=independent,
                            order_upper=sum(val["on"])-(self.zones-1)*score,
                            full_value=val["whole"],plan=val["plan"])
        if () not in rows:
            raise ValueError("old empty gate missing from reference")
        top_gates=max(v["standalone"] for v in data.values())
        g=[k for k,v in data.items() if v["standalone"]==top_gates]
        best_singles=[]
        best_scores=[]
        s={(),*g}
        for j in range(self.zones):
            high=max(d["on"][j] for d in data.values())
            matching=[k for k,v in data.items() if v["on"][j]==high]
            s.update(matching)
            best_singles.append(tuple(sorted(matching)))
            best_scores.append(high)
        m=len(s)
        def shortlist(metric):
            order=[]
            # Iterate exact integer priority buckets descending; no source sharing with messages.
            priorities={rows[k][metric] for k in rows if k}
            for value in sorted(priorities,reverse=True):
                order.extend(sorted(k for k,x in rows.items() if k and x[metric]==value))
            return {(),*order[:m-1]}
        eligible={"joint":set(data),"open_only":{()},"gate_only_then_refill":set(g),
                  "best_single_then_refill":s,"C0":shortlist("gate_value"),"C1":shortlist("order_upper")}
        arms={}
        for arm,keys in eligible.items():
            top=max(rows[k]["full_value"] for k in keys)
            first=sorted(k for k in keys if rows[k]["full_value"]==top)[0]
            arms[arm]=dict(gate=first,value=top,plan=rows[first]["plan"],candidates=len(keys))
        return dict(table=rows,arms=arms,keys={k:tuple(sorted(v)) for k,v in eligible.items()},
                    all_tied_singles=best_singles,isolated_single_scores=best_scores,m=m,
                    counters=dict(raw_placement_bound=bound,closed_interval_leaves=self.leaves,
                    legal_leaves=self.feasible,overlap_prunes=self.overlaps,literal_states=self.states,
                    literal_bfs_calls=self.calls,literal_bfs_adjacencies=self.scan))

    def reachable_at(self,assign,t,valid):
        """Witness-only: explicitly materialize after-H and verify ports on the little core.
        The exhaustive truth above never calls this helper or relies on a phase theorem."""
        occupied={v for i,v,p in assign if p<=t and self.plants[i][1]>t and v in valid}
        if self.R in occupied:
            return set()
        seen={self.R}
        q=[self.R]
        for cur in q:
            for w in self.graph[cur]:
                if w in valid and w not in seen and w not in occupied:
                    q.append(w);seen.add(w)
        return seen
