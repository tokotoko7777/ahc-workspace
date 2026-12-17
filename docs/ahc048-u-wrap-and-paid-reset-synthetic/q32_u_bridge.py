#!/usr/bin/env python3
"""Artificial Q32 same-lane bridge, only small terminal pure residues on a path."""
import argparse
from fractions import Fraction
import hashlib
import json

from q32_u_physical import Planner, Replay, Rejected, Q, q, N, BUS, edge, require


def brute_path(ncells,r,a,m):
    """Enumerate a full fresh stock's path, old retained band, spare neighbor.

    This oracle does not change topology beyond the 18-cell path and ports.
    """
    count=(r+1)//2
    old=set(range(a,a+count))
    out=[]
    for first in range(ncells-q+1):
        stock=set(range(first,first+q))
        if old&stock: continue
        oleft=max(old)<min(stock)
        oright=min(old)>max(stock)
        if not(oleft or oright):continue
        adjacent=(min(stock)-1 if oleft else max(stock)+1)
        # Right/left stock issue is drawn from the outer gate; odd half is
        # produced by joining a single dry cell adjacent on the old side.
        if m%2 and (adjacent<0 or adjacent>=ncells or adjacent in old):
            continue
        gap=tuple(j for j in range(ncells) if j not in (old|stock))
        out.append((first,oleft,gap))
    return out


def formula(ncells,r,a,m):
    t=(r+1)//2
    return max(a,ncells-a-t)>=q and (m%2==0 or (t==1 and a in (0,ncells-1)))


def enumerate_space():
    out={}
    for r in range(1,5):
        cases=valid=even=odd=0
        for a in range(18-(r+1)//2+1):
            for m in range(1,32-r):  # d=r+m<=31 for a mixed serving
                truth=bool(brute_path(18,r,a,m))
                require(truth==formula(18,r,a,m),(r,a,m,"path existence"))
                cases+=1
                valid+=truth
                even+=truth and m%2==0
                odd+=truth and m%2==1
        out[r]={"states":cases,"can_draw":valid,"even_fresh":even,"odd_fresh":odd}
    require(sum(x["can_draw"] for x in out.values())==230,"combinatorial count")
    return out


class BridgePlan(Planner):
    def mirror_initial(self,k):
        require(not self.actions,"mirror must be initial")
        prior_right=self.gB[k];prior_left=self.gA[k]
        prior_cut=self.e(k,15)
        self.open.remove(prior_right)
        self.open.add(prior_left)
        self.open.add(prior_cut)
        self.paths[k]=tuple(reversed(self.paths[k]))
        self.gA[k],self.gB[k]=prior_right,prior_left
        self.open.remove(self.e(k,15))
        self.initial=set(self.open)

    def small_wrap(self,k,rec):
        s=self.state[k]
        r=s.stock()
        d=rec[k]
        m=d-r
        require(1<=r<=4 and 0<m and len(rec)>1 and d<32 and sum(rec.values())==32,
                "not a small-residue mixed wrap")
        n=(r+1)//2
        a=s.a
        require(formula(18,r,a,m),"no 16+spare adjacent fresh region in this pure suffix")
        across_old_left=a+n<=2
        across_old_right=a>=16
        require(across_old_left or across_old_right,"not a physically terminal two-cell guard")
        other=[(c,t) for c,t in sorted(rec.items()) if c!=k]
        for c,t in other:
            c0=self.state[c].stock()
            require(t<=(c0 or 32),"unrelated second wrap")
        if across_old_left:
            order=tuple(reversed(self.paths[k]))
            g_a,g_b=self.gB[k],self.gA[k]
        else:
            order=tuple(self.paths[k])
            g_a,g_b=self.gA[k],self.gB[k]
        old_cells=set(self.paths[k][a:a+n])
        fresh_cells=set(order[:16])
        require(not old_cells&fresh_cells and old_cells<=set(order[16:]),"old/new overlap")
        if m%2:
            require(old_cells=={order[17]},"fresh odd split's spare is not dry")
        for g in (g_a,g_b):
            if g in self.open:self.toggle(g,False,"wrap_setup_wall")
        self.paths[k]=order
        self.gA[k],self.gB[k]=g_a,g_b
        for j in range(16):
            e=self.e(k,j)
            want_open=j<15
            if (e in self.open)!=want_open:self.toggle(e,want_open,"wrap_setup_wall")
        if m%2 and self.e(k,16) in self.open:
            self.toggle(self.e(k,16),False,"wrap_setup_wall")
        fresh_index=len(self.actions)
        self.oper(order[0],1,"wrap_lot",k)
        s.a,s.b,s.h=0,15,False
        waiting=[]
        if m%2:
            self.toggle(self.e(k,14),False,"wrap_split_wall")
            self.toggle(self.e(k,15),True,"wrap_split_wall")
            self.toggle(self.e(k,15),False,"wrap_split_wall")
            s.b,s.h=14,True
        part=m//2
        if part>0:
            require(part<s.full(),"no fresh residue after a true small wrap")
            self.toggle(self.e(k,part-1),False,"wrap_front_wall")
            waiting.append((g_a,"wrap_front_wall"))
            s.a=part
        if self.e(k,16) not in self.open: waiting.append((self.e(k,16),"wrap_rear_wall"))
        waiting.append((g_b,"wrap_rear_wall"))
        for c,t in other:
            if not self.state[c].stock(): self.load(c)
        for c,t in other:
            waiting.extend(self.prepare_draw(c,t))
        begin_transfer=len(self.actions)
        for e,kind in waiting:self.toggle(e,True,kind)
        delivery=len(self.actions)
        self.oper(BUS,2,"serve")
        self.stats["mixed"]+=1
        require(s.stock()==32-m,"new stock amount")
        self.trace.append({"stock":[u.stock() for u in self.state],"half":[int(u.h) for u in self.state]})
        return {
            "color":k,"old_r":r,"fresh_delivery_m":m,"old_start_index":a,
            "orientation_reversed":across_old_left,"fresh_pour_index":fresh_index,
            "attach_index":begin_transfer,"delivery_index":delivery,
            "fresh_cells":sorted(fresh_cells),"old_cells":sorted(old_cells),
        }


class ExactWrap(Replay):
    def __init__(self,raw,recipes,K,watch):
        super().__init__(raw,recipes,K)
        self.watch=watch
        self.j=0
        self.injected=False

    def one(self,action):
        z=self.watch
        if self.j==z["fresh_pour_index"]:
            require(action[0]==1 and action[3]==z["color"],"fresh pour opcode/color")
            u=20*action[1]+action[2]
            idx=self.labels[u]
            require(set(self.groups[idx])==set(z["fresh_cells"]) and not self.mass[idx],
                    "fresh 16-cell lot not separate and dry")
            ids={self.labels[u] for u in z["old_cells"]}
            tint=Fraction(0)
            for i in ids:
                require(set(self.groups[i])<=set(z["old_cells"]) and self.mass[i].keys()=={z["color"]},
                        "old pure stock got connected/wider")
                tint+=self.mass[i][z["color"]]
            require(tint==z["old_r"] and self.stock[z["color"]]==tint,"wrong old stock at refill")
            self.injected=True
        if self.j==z["attach_index"]:
            require(not self.mass[self.labels[9]],"collector already wet before release")
        if z["attach_index"]<=self.j<z["delivery_index"]:
            require(action[0]==4,"refill after planned transfers began")
            u=20*action[1]+action[2];v=20*action[3]+action[4]
            require(v not in self.g[u],"closing after planned transfers began")
        if self.j==z["delivery_index"]:
            require(self.injected,"no new whole lot")
            # Existing independent Replay expects no wrap. Attribute one additional
            # full lot to the prior verified physical pour; all actual graph,
            # component purity, serving and conservation checks remain independent.
            self.stock[z["color"]]+=Q
            self.pure_loaded[z["color"]]+=1
        super().one(action)
        self.j+=1


def prefix_to_stock(r,start):
    seq=[]
    old_agent=None
    prior=0
    if start==1:
        seq.append({0:2,1:30})
        old_agent=1
        prior=2
    remain=32-(2 if start else 0)
    while remain>r:
        d={0:1}
        if old_agent is not None:
            d[old_agent]=prior
        if prior<31:
            new=1 if old_agent!=1 else 2
            d[new]=31-prior
            old_agent=new
        prior+=1
        seq.append(d)
        remain-=1
    return seq, next(c for c in (1,2) if c!=old_agent)


def will_probe(r,start,odd,mirror=False,extra_pure=False):
    p=BridgePlan(4)
    if mirror:p.mirror_initial(0)
    prefix,other=prefix_to_stock(r,start)
    for rec in prefix:p.do(rec)
    require(p.state[0].stock()==r and p.state[0].a==start,"not the intended reachable old state")
    if extra_pure:
        p.do({0:Q})
        prefix.append({0:Q})
        require(p.state[0].stock()==r,"prefix pure fallback modified inventory")
    m=5 if odd else 6
    rec={0:r+m,other:Q-r-m}
    prior=p.wire()
    allowed = formula(18,r,start,m)
    try: proof=p.small_wrap(0,rec)
    except Rejected as e:
        require(not allowed and prior==p.wire(),"unexpected failure or partial output mutation")
        return {"r":r,"a":start,"m":m,"mirrored":mirror,"pure_control":extra_pure,
                "status":"rejected_before_mutation","why":str(e)}
    require(allowed,"constructed outside path capacity proof")
    p.do({0:3,3:29})  # following ordinary q32 cup uses the reversed active lane
    rows=prefix+[rec,{0:3,3:29}]
    w=p.wire()
    replay=ExactWrap(w,rows,4,proof).run()
    require(replay.snapshots==p.trace,"reversed trajectory fails exact old/new mass audit")
    if extra_pure:require(replay.trace["independent_direct_with_lives"]>=1,"pure branch evidence")
    return {"r":r,"a":start,"m":m,"mirrored":mirror,"pure_control":extra_pure,"status":"physical_ok",
            "H":len(rows),"O":len(p.actions),"wire_sha":hashlib.sha256(w).hexdigest(),
            "bridge":{a:proof[a] for a in ("orientation_reversed","fresh_pour_index","attach_index","delivery_index")},
            "remaining_after_bridge":replay.snapshots[-2]["stock"][0],
            "remaining_after_normal_next":replay.snapshots[-1]["stock"][0]}


def main():
    argparse.ArgumentParser(description=__doc__).parse_args()
    cases=[]
    for r in range(1,5):
        for start in (0,1):
            for odd in (False,True):
                cases.append(will_probe(r,start,odd,extra_pure=(r==1 and start==0 and odd)))
    cases.extend((will_probe(1,0,True,mirror=True,extra_pure=True),
                  will_probe(4,0,False,mirror=True,extra_pure=True)))
    positive=sum(r["status"]=="physical_ok" for r in cases)
    require(positive==10,"positive fixture count")
    print(json.dumps({"artificial_only":True,"path_state_enumeration":enumerate_space(),
            "physical_probes":cases,"physical_pass":positive,"physical_negative":len(cases)-positive,
            "clock_or_scoring":False},sort_keys=True,indent=2))


if __name__=="__main__":
    main()
