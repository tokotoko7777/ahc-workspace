"""Fixed q19 tape -> standalone physical drawing. Research-only, no contest solver."""
from collections import defaultdict
from dataclasses import dataclass

Q=19
N=20

@dataclass(frozen=True)
class Draw:
    key:tuple
    before:int
    take:int
@dataclass(frozen=True)
class Gap:
    key:tuple
    u:int
    v:int
@dataclass(frozen=True)
class Plan:
    steps:tuple
    visits:dict
    gaps:tuple
    dropped:frozenset
    peak:int
    exhausted:int
    terminal:int

def plan(tape, lanes, colors):
    assert 1<=lanes<=N and colors>0
    used=[0]*colors;steps=[];visits=defaultdict(list)
    for t,row in enumerate(tape):
        assert len(row)==colors and all(isinstance(w,int) and 0<=w<=Q for w in row) and sum(row)==Q
        turn=[]
        for c,w in enumerate(row):
            while w:
                lot, phase=divmod(used[c],Q)
                left=Q-phase
                take=min(w,left)
                key=(c,lot);d=Draw(key,left,take)
                visits[key].append((t,d))
                turn.append(d);w-=take;used[c]+=take
        assert len({d.key for d in turn})==len(turn)
        steps.append(tuple(turn))
    gaps=tuple(Gap(k,u,v) for k,vs in sorted(visits.items()) for (u,_),(v,_) in zip(vs,vs[1:]) if v>u+1)
    starts=defaultdict(list)
    for i,g in enumerate(gaps):
        starts[g.u+1].append(i)
    active=set();dropped=set()
    for t,draws in enumerate(steps):
        if len(draws)>lanes:
            raise ValueError(f'turn {t}: {len(draws)} mandatory lots exceed {lanes} free-slot capacity')
        active={i for i in active if gaps[i].v>t}
        active.update(starts[t])
        while len(draws)+len(active)>lanes:
            bad=max(active,key=lambda i:(gaps[i].v,gaps[i].key,gaps[i].u))
            active.remove(bad);dropped.add(bad)
    capacity=[len(d) for d in steps]
    for i,g in enumerate(gaps):
        if i not in dropped:
            for t in range(g.u+1,g.v):capacity[t]+=1
    assert all(v<=lanes for v in capacity)
    end=[v[-1][1].before-v[-1][1].take for v in visits.values()]
    return Plan(tuple(steps),dict(visits),gaps,frozenset(dropped),max(capacity,default=0),
        sum(x==0 for x in end),sum(x>0 for x in end))

@dataclass
class Lane:
    row:int
    remaining:int
    inlet:bool

def render(tape, lanes, colors, max_ops=None):
    p=plan(tape,lanes,colors)
    H=len(tape); B=len(p.visits); C=sum(len(r) for r in p.steps)
    E=p.exhausted; R=p.terminal; S=len(p.dropped)
    predicted=H+2*B+2*C-E+2*R+7*S
    if max_ops is not None and predicted>max_ops:
        raise ValueError(f'candidate would emit {predicted} > {max_ops}, all or nothing')
    vv=[[1]*19 for _ in range(N)]
    for i in range(lanes):vv[i][1:]=[0]*18
    hh=[[0]+[1]*19 for _ in range(N-1)]
    ops=[];scratch={};free=set(range(lanes))
    next_use={(key,t):v for key,seen in p.visits.items() for (t,_),(v,_) in zip(seen,seen[1:])}
    dropped={(p.gaps[i].key,p.gaps[i].u) for i in p.dropped}
    spill=restore=first=terminal_units=0
    physical_peak=0;pending={};events=[]
    def wall(row,x):
        assert 0<=x<Q
        ops.append((4,row,x,row,x+1))
    def discard(row,pos):
        ops.append((3,row,pos))
    for t,draws in enumerate(p.steps):
        for d in draws:
            k=d.key
            if k not in scratch:
                assert free
                row=min(free);free.remove(row)
                m=Lane(row,d.before,False);scratch[k]=m
                # This row is detached, its whole path joined and empty.
                ops.append((1,row,1,k[0]))
                if d.before<Q:
                    j=Q-d.before
                    pour_at=len(ops)-1
                    assert pending.pop(k)==d.before
                    wall(row,j);discard(row,1)
                    events.append(dict(kind='restore',key=k,t=t,remaining=d.before,discard_at=len(ops)-1,pour_at=pour_at))
                    restore+=1
                else:first+=1
            m=scratch[k];assert m.remaining==d.before
            j=Q-d.before
            if d.take<d.before:
                wall(m.row,j+d.take) # cut pure density suffix first, before mixing.
            if j:
                wall(m.row,j) # join the draw fragment with the prefix/collector.
            if not m.inlet:
                wall(m.row,0);m.inlet=True
            m.remaining-=d.take
            physical_peak=max(physical_peak,len(scratch))
        ops.append((2,0,0)) # exactly Q units now; it is dry AFTER this line.
        for d in draws:
            k=d.key;m=scratch[k]
            future=(k,t) in next_use
            retire=(k,t) in dropped
            if future and not retire:
                assert m.remaining>0
                continue # keep dry prefix attached, pure suffix remains isolated.
            assert m.inlet
            wall(m.row,0)
            if m.remaining:
                discard(m.row,Q)
                wall(m.row,Q-m.remaining)
                if retire:
                    assert k not in pending
                    pending[k]=m.remaining;spill+=1
                    events.append(dict(kind='gap',key=k,t=t,remaining=m.remaining,discard_at=len(ops)-2))
                else:
                    terminal_units+=m.remaining
                    events.append(dict(kind='terminal',key=k,t=t,remaining=m.remaining,discard_at=len(ops)-2))
            else:assert not future and not retire
            free.add(m.row);del scratch[k]
    assert not scratch and not pending and len(free)==lanes
    assert physical_peak==p.peak and len(ops)==predicted and first==B and spill==S==restore
    meta=dict(H=H,B=B,C=C,E=E,R=R,spills=spill,reloads=restore,pours=B+S,
       predicted_ops=predicted,ops=len(ops),peak_slots=physical_peak,terminal_units=terminal_units,
       total_waste_units=Q*S+terminal_units, events=events)
    return vv,hh,ops,meta

def emit(vv,hh,ops):
    return ''.join(' '.join(map(str,line))+'\n' for line in [*vv,*hh,*ops])
