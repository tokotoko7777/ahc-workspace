"""Bounded patch proposals over a preserved AHC056 parent; not a competition solver."""
from bisect import bisect_left
from collections import Counter, defaultdict
from dataclasses import dataclass
from hashlib import sha256
from heapq import merge
from itertools import chain
from oracle import Invalid, Program, OPP, check, compact, replay, semantic


class Reject(ValueError):
    pass


def allow(ok, reason):
    if not ok:
        raise Reject(reason)


@dataclass(frozen=True)
class Site:
    i: int
    live_paint: bool
    wall_mask: int


@dataclass(frozen=True)
class Recipe:
    kind: str
    site: Site
    params: tuple


@dataclass
class Parent:
    g: object
    p: Program
    trace: list

    def setup(self):
        g,p,trace=self.g,self.p,self.trace
        self.original_score=p.c+p.q
        self.text=p.text(g.n)
        self.hash=sha256(self.text).hexdigest()
        self.slack=g.t-len(trace)
        self.occ=defaultdict(list)
        self.writes=[[] for _ in p.board]
        self.write_times=[[] for _ in p.board]
        self.states=Counter()
        self.movers=set()
        self.movement_witnesses=defaultdict(list)
        self.sites=[]
        self.site_counts=Counter(total_internal_sites=len(trace)-1)
        for t,e in enumerate(trace):
            self.occ[e.k].append(t)
            self.writes[e.p].append(e.row[0])
            self.write_times[e.p].append(t)
            self.states[e.k[1]]+=1
            if e.end!=e.p:
                self.movers.add(e.k)
                self.movement_witnesses[e.k].append(t)
        for i in range(1,len(trace)):
            prev,e=trace[i-1],trace[i]
            if self.states[e.k[1]]!=1:
                self.site_counts["state_not_singleton"]+=1
                continue
            self.site_counts["singleton"]+=1
            if self.outside(prev.k,i):
                self.site_counts["entry_other_use"]+=1
                continue
            wt=self.write_times[e.p]
            after=bisect_left(wt,i+1)
            walls=sum((g.step(e.p,d)==e.p)<<d for d in range(4))
            self.sites.append(Site(i,after<len(wt),walls))
            self.site_counts["entry_mutable"]+=1
        self.ByEntry=defaultdict(list)
        self.ByExactExit=defaultdict(list)
        self.ByDeadExit=defaultdict(list)
        self.ByEither=defaultdict(list)
        self.ByFreeExit=defaultdict(list)
        for key in sorted(self.movers):
            a,s,d=p.rows[key]
            c,_=key
            b=(a,s)
            self.ByEntry[c,d].append(key)
            self.ByEither[c,d,b].append(key)
            if b not in self.occ:
                self.ByFreeExit[c,d].append(key)
            if b in p.rows:
                aa,ss,dd=p.rows[b]
                self.ByExactExit[c,d,dd,ss,aa].append(key)
                self.ByDeadExit[c,d,dd,ss].append(key)
        return self

    def outside(self,k,i):
        hits=self.occ.get(k,[])
        return bisect_left(hits,i-1) != 0 or bisect_left(hits,i+1)!=len(hits)

    def current_color(self,p,i):
        events=self.write_times[p]
        j=bisect_left(events,i)-1
        return self.p.board[p] if j<0 else self.writes[p][j]
    
    def donor_outside(self,key,i):
        hits=self.movement_witnesses.get(key,[])
        return bisect_left(hits,i-1)!=0 or bisect_left(hits,i+1)!=len(hits)


def recipes_old(p):
    for x in p.sites:
        qi=p.trace[x.i].k[1]
        for q in range(p.p.q):
            if q!=qi:
                yield Recipe("O",x,(q,))


def recipes_wall(p):
    if p.slack<1:
        return
    for x in p.sites:
        a,b=p.trace[x.i-1:x.i+1]
        c=b.k[0]
        color,state,direction=b.row
        for d in range(4):
            if not (x.wall_mask>>d)&1:
                continue
            exit_match=(p.ByExactExit.get((c,d,direction,state,color),[])
                        if x.live_paint else p.ByDeadExit.get((c,d,direction,state),[]))
            others=[p.ByFreeExit.get((c,d),[])]
            for key in sorted({a.k,b.k}):
                if not p.outside(key,x.i):
                    others.append(p.ByEither.get((c,d,key),[]))
            for g in merge(exit_match,*others):
                yield Recipe("W",x,(g,))


def recipes_s(p):
    if p.slack<1:
        return
    for x in p.sites:
        qi=p.trace[x.i].k[1]
        states=tuple(q for q in range(p.p.q) if q!=qi)
        if len(states)==0:
            continue
        for q in states:
            for a in range(p.p.c):
                for s in states:
                    yield Recipe("S",x,(q,a,s))


def recipes_r(p):
    if p.slack<2:
        return
    for x in p.sites:
        c,qi=p.trace[x.i].k
        for d in range(4):
            if (x.wall_mask>>d)&1:
                continue
            for g in p.ByEntry.get((c,d),[]):
                for s in range(p.p.q):
                    if s!=qi:
                        yield Recipe("R",x,(g,s))


def join_round_robin(*sequences):
    active=list(sequences)
    while active:
        nxt=[]
        for seq in active:
            try:
                yield next(seq)
                nxt.append(seq)
            except StopIteration:
                continue
        active=nxt


def propose(p,f):
    i=f.site.i
    prev,base=p.trace[i-1:i+1]
    ci,qi=base.k
    assert p.states[qi]==1 and not p.outside(prev.k,i)
    paints,state,d=base.row
    frozen=set(); edits={}; need_rows=defaultdict(list)
    protected_color=paints if f.site.live_paint else None
    extra=()
    backcell=None
    want=lambda k,a,s,direction: need_rows[k].append((a,s,direction))
    if f.kind=="O":
        q,=f.params
        exitkey=ci,q
    elif f.kind=="W":
        g,=f.params
        og=p.p.rows[g]
        q=g[1]
        allow(g[0]==ci and p.donor_outside(g,i),"wall_donor_context")
        allow(og[2]<4 and p.g.step(base.p,og[2])==base.p,"not_wall_at_site")
        allow(og[:2]!=g and og[1]!=qi,"wall_self_loop_or_retained_state")
        frozen.add(g)
        exitkey=og[:2]
        extra=((base.p,og[2],base.p,g),)
    elif f.kind=="S":
        q,a,s=f.params
        entry=ci,q
        exitkey=a,s
        allow(entry!=exitkey,"S_self_loop")
        want(entry,a,s,4)
        extra=((base.p,4,base.p,entry),)
    elif f.kind=="R":
        g,s=f.params
        og=p.p.rows[g]
        q=g[1]
        allow(g[0]==ci and p.donor_outside(g,i),"loop_donor_context")
        v=p.g.step(base.p,og[2])
        allow(og[2]<4 and v!=base.p and p.g.step(v,OPP[og[2]])==base.p,"bad_return_edge")
        allow(og[1]!=qi,"loop_retained_state")
        c_before=p.current_color(v,i)
        key=c_before,og[1]
        want(key,c_before,s,OPP[og[2]])
        frozen.add(g)
        exitkey=og[0],s
        backcell=v
        extra=((base.p,og[2],v,g),(v,OPP[og[2]],base.p,key))
    else:
        raise AssertionError("unknown recipe")
    allow(q!=qi and exitkey[1]!=qi,"state_not_removed_in_window")
    want(prev.k,prev.row[0],q,prev.row[2])
    want(exitkey,protected_color,state,d)
    for key,requests in need_rows.items():
        fixed=key in frozen or p.outside(key,i)
        out_states={r[1] for r in requests}
        out_dirs={r[2] for r in requests}
        out_colors={r[0] for r in requests if r[0] is not None}
        allow(len(out_states)==len(out_dirs)==1 and len(out_colors)<=1,"rule_reused_in_window_inconsistently")
        old=p.p.rows.get(key)
        ns,dd=next(iter(out_states)),next(iter(out_dirs))
        matches=old is not None and (ns,dd)==old[1:] and (not out_colors or old[0] in out_colors)
        if matches:
            continue
        allow(not fixed,"other_firing_or_borrowed_rule_locked")
        a=next(iter(out_colors)) if out_colors else (old[0] if old else 0)
        edits[key]=(a,ns,dd)
    allow(edits,"no_new_program")
    return tuple(sorted(edits.items())),extra,backcell


def patched(p,edits):
    newrows=p.p.rows.copy()
    newrows.update(edits)
    return Program(p.p.c,p.p.q,p.p.board,newrows)


def advance_geometry(old,new_events,i,extra):
    shift=len(extra)
    check(len(new_events)==len(old.trace)+shift,"unexpected_step_count")
    for k,e in enumerate(old.trace):
        j=k+(shift if k>=i else 0)
        en=new_events[j]
        check((e.p,e.end,e.row[2],e.g0,e.g1)==(en.p,en.end,en.row[2],en.g0,en.g1),"old_path_or_goals_changed")
        if k not in (i-1,i):
            check(e==en,"outside_firing_changed")
    for j,(frm,dirn,to,key) in enumerate(extra):
        e=new_events[i+j]
        check((e.p,e.row[2],e.end,e.k,e.g0,e.g1)==(frm,dirn,to,key,old.trace[i].g0,old.trace[i].g0),
              "inserted_firing_or_goal_mismatch")


def evaluate(p,f,changes):
    edits,extra,backcell=changes
    program=patched(p,edits)
    _,events=replay(p.g,program.text(p.g.n))
    advance_geometry(p,events,f.site.i,extra)
    compacted,translated=compact(p.g,program,events)
    check(compacted.c>=p.p.c and compacted.q>=p.p.q-1,"rigid_family_support_bound")
    check(semantic(events)==semantic(translated),"candidate_compaction_disagrees")
    return compacted,events


class Ledger:
    def __init__(self,p,arm,budget=32,reads=256):
        self.p,self.arm,self.bound,self.readbound=p,arm,budget,reads
        self.reads=0
        self.ok=0
        self.visited=set()
        self.allocated=[]
        self.kinds=Counter()
        self.reasons=Counter()
        self.legal_by_kind=Counter()
        self.best=p.p
        self.best_steps=len(p.trace)
        self.best_kind="BASE"
        self.best_i=-1
        self.case_details=[]

    def consume(self,generator,c_limit,r_limit):
        while len(self.allocated)<c_limit and self.reads<r_limit:
            try:
                recipe=next(generator)
            except StopIteration:
                return
            self.reads+=1
            self.kinds[recipe.kind]+=1
            try:
                change=propose(self.p,recipe)
            except Reject as e:
                self.reasons[str(e)]+=1
                continue
            key=change[0]
            if key in self.visited:
                self.reasons["duplicate_program_rows"]+=1
                continue
            self.visited.add(key)
            self.allocated.append(key)
            item={"mode":recipe.kind,"site":recipe.site.i,"reads_before":self.reads,
                  "index":len(self.allocated),"edited_rows":len(change[0]),"status":"UNKNOWN"}
            try:
                compacted,ev=evaluate(self.p,recipe,change)
            except (Invalid,ValueError,IndexError) as e:
                item["status"]="INVALID"
                item["invalid_reason"]=str(e)
                self.reasons["independent_replay_rejected"]+=1
            else:
                score=compacted.c+compacted.q
                item.update(status="LEGAL",score=score,C=compacted.c,Q=compacted.q,
                            steps=len(ev),inserted=len(change[1]),
                            donor_key_reused_in_motion=int(recipe.kind in ("W","R")))
                self.ok+=1
                self.legal_by_kind[recipe.kind]+=1
                if score<self.best.c+self.best.q:
                    self.best=compacted
                    self.best_kind=recipe.kind
                    self.best_i=recipe.site.i
                    self.best_steps=len(ev)
            self.case_details.append(item)

    def result(self):
        p=self.p
        out=self.best.text(p.g.n)
        _,ev=replay(p.g,out)
        check(len(ev)==self.best_steps and self.best.c+self.best.q<=p.original_score,"bad_monotone_fallback")
        if self.best_kind=="BASE":
            check(out==p.text,"changed_fallback_bytes")
        check(self.reads<=self.readbound and len(self.allocated)<=self.bound,"work_limit")
        assert len(self.allocated)==len(self.case_details)==len(self.visited)
        check(self.ok+sum(a["status"]=="INVALID" for a in self.case_details)==len(self.allocated),"proposal_accounting")
        return {"arm":self.arm,"base_score":p.original_score,
                "best_score":self.best.c+self.best.q,"best_C":self.best.c,"best_Q":self.best.q,
                "best_steps":self.best_steps,"best_kind":self.best_kind,"best_site":self.best_i,
                "best_sha256":sha256(out).hexdigest(),"readouts":self.reads,
                "allocated":len(self.allocated),"legal":self.ok,"failed":len(self.allocated)-self.ok,
                "candidate_cap_hit":len(self.allocated)==self.bound,
                "readout_cap_hit":self.reads==self.readbound,
                "proposals_by_kind":dict(self.kinds),"legal_by_kind":dict(self.legal_by_kind),
                "static_and_replay_rejections":dict(self.reasons)}, self.case_details


def search(p,arm,budget=32,reads=256):
    w=Ledger(p,arm,budget,reads)
    old=recipes_old(p)
    w.consume(old,min(8,budget),min(64,reads))
    if arm=="OLD":
        tail=old
    elif arm=="WALL":
        tail=chain(recipes_wall(p),old)
    elif arm=="S":
        tail=chain(recipes_s(p),old)
    elif arm=="RPLUS":
        sob=recipes_s(p)
        w.consume(sob,min(budget,len(w.allocated)+8),min(reads,w.reads+64))
        tail=join_round_robin(recipes_r(p),old,sob)
    else:
        raise AssertionError("unknown arm")
    w.consume(tail,budget,reads)
    return w.result()
