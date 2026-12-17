"""Mechanical QA for a public opening-only decision. No scoring or real input."""
from collections import defaultdict
from dataclasses import replace
import json

from branch_gate import Geometry, first_directions, plan_failure, ray_edits, signed_visibility
from literal_stage import (
    board_cells, literal_distance, literal_neighbours, literal_rays, make_order,
    reference_first, reference_step, snapshot,
)
from open_only import inspect


P_GRID = ("#S#","#.#","mp.","x#.","q..","w#F")
N_GRID = ("##S##","##.##","qmp..","####.","####.","####F")


def shape(negative,mirror):
    terrain = N_GRID if negative else P_GRID
    w=len(terrain[0])
    def f(v):
        return (v[0],w-1-v[1]) if mirror else v
    xy={c:f((r,s)) for r,row in enumerate(terrain) for s,c in enumerate(row) if c not in "#."}
    true_wall = "#q" if negative else "#x"
    opened=frozenset(f((r,c)) for r,row in enumerate(terrain) for c,x in enumerate(row) if x not in true_wall)
    start,flower=xy["S"],xy["F"]
    if negative:
        trunk=tuple(f(x) for x in ((0,2),(1,2),(2,2),(2,3),(2,4),(3,4),(4,4),(5,4)))
        second=f((4,4))
    else:
        trunk=tuple(f(x) for x in ((0,1),(1,1),(2,1),(2,2),(3,2),(4,2),(5,2)))
        second=xy["w"]
    return Geometry(len(terrain),w,start,flower,opened,trunk),xy,second,f


def oracle(g,p,known,ground):
    scans=literal_rays(g,p,ground)
    seen=known|frozenset(scans)
    allowed=board_cells(g)-(seen-ground)
    eligible=frozenset(q for q in allowed-seen if literal_distance(g,p,q,allowed) is not None)
    labels={h:reference_first(g,p,h,allowed) for h in eligible}
    return scans,seen,eligible,labels


def public_law(g,p,seen,ground,old):
    z=seen|frozenset(v for v,_ in signed_visibility(g,ground,p))
    first=first_directions(g,p,z-ground)
    assert g.flower not in z
    es=frozenset(first.keys()-z)
    possible=es if old-es else old
    return z,es,{v:first[v] for v in es},possible


def prior_exact(g,log):
    # Accepted history is referee-only enumerator. No candidate function
    # receives the real hidden target or any order.
    h=frozenset({None})
    histories={()}
    for s,edits,new in log:
        p=s.public()
        n=new.public()
        real=s.real-set(edits)
        ray,z,e,labels=oracle(g,p.p,p.seen,real)
        dz,de,dlabels,dh=public_law(g,p.p,p.seen,real,h)
        assert (z,e,labels)==(dz,de,dlabels)
        assert n.seen==z and n.fresh==tuple(v for v in ray if v not in p.seen)
        permitted=set()
        for seq in histories:
            if seq and seq[-1] in e:
                permitted.add(seq)
            else:
                assert not (set(seq)&e)
                permitted |= {seq+(q,) for q in e}
        assert 0<len(permitted)<=4096 and dh=={s[-1] for s in permitted}
        h=frozenset(q for q in dh if labels[q]==n.p)
        histories={s for s in permitted if labels[s[-1]]==n.p}
        assert h and h=={s[-1] for s in histories}
    return h


def ancestors(g,p,tape,planned):
    s=snapshot(g)
    hist=[]
    for depth in range(4):
        if s.p==p:
            return s,hist
        xp=ray_edits(g,s.public(),s.real,planned)
        n,_=reference_step(g,s,tape,xp)
        hist.append((s,xp,n))
        s=n
    raise AssertionError("missed the prelisted observation vertex")


def compare_prefix(g,old,nextv,a,b,la,lb):
    assert len(la)==len(lb)==2
    for k in range(2):
        assert la[k][0].projected_with_hidden()==lb[k][0].projected_with_hidden()
        assert la[k][1]==lb[k][1]==()
        assert la[k][2].projected_with_hidden()==lb[k][2].projected_with_hidden()
    assert a.projected_with_hidden()==b.projected_with_hidden()
    assert a.real==b.real==g.initial
    assert nextv not in a.k and nextv not in b.k
    assert old not in a.k


def assert_shape(g,op):
    for board in (g.initial,op):
        assert all(literal_distance(g,g.start,v,board) is not None for v in board)
        assert sum(q in board for p in board for q in literal_neighbours(g,*p))==2*(len(board)-1)
        assert literal_distance(g,g.start,g.flower,board)==len(g.trunk)-1


def test_guards(g,s,base,alt,plausible,m):
    try:
        inspect(g,s.public(),s.real-{m},base,alt,plausible)
    except ValueError as e:
        assert "already planted" in str(e)
    else:
        raise AssertionError("unseen physical planting was reopened")
    try:
        inspect(g,s.public(),s.real,alt,base,plausible)
    except ValueError as e:
        assert "closes a previously planned open" in str(e)
    else:
        raise AssertionError("lost old planned open admitted")
    d=inspect(g,s.public(),s.real,base,base,plausible)
    assert d.reason=="no-signed-ray-change"
    assert plan_failure(g,s.public(),s.real,alt) is None


def test_one(negative,mirror,initial_target,variant):
    g,xy,second,f=shape(negative,mirror)
    q,m,p=xy["q"],xy["m"],xy["p"]
    base,alt=g.initial-{m},g.initial
    assert_shape(g,base)
    tape=make_order(g,(initial_target,),variant)
    s,la=ancestors(g,p,tape,base)
    se,le=ancestors(g,p,tape,alt)
    compare_prefix(g,m,q,s,se,la,le)
    H=prior_exact(g,la)
    assert q in H and second in H
    dec=inspect(g,s.public(),s.real,base,alt,H)
    a,k0,e0,d0=oracle(g,p,s.k,base)
    b,k1,e1,d1=oracle(g,p,s.k,alt)
    keep=H&e0
    assert q in keep and second in keep
    assert dec.old_open_removed==base-alt==frozenset()
    assert (dec.old_known,dec.new_known,dec.eligible_old,dec.eligible_new)==(k0,k1,e0,e1)
    assert all(dec.labels_old[h]==d0[h] for h in e0) and all(dec.labels_new[h]==d1[h] for h in e1)
    assert dec.kept_old_potential==keep
    assert dec.added_unknown_sight==k1-k0 and dec.removed_unknown_sight==k0-k1
    assert dec.lost_by_confirmation==keep&k1
    assert dec.lost_by_reachability==(keep-k1)-e1 and dec.lost_true_open==(keep&base)-alt==frozenset()
    x0=ray_edits(g,s.public(),s.real,base)
    xe=ray_edits(g,se.public(),se.real,alt)
    assert x0==(m,) and xe==()
    s0,_=reference_step(g,s,tape,x0)
    e,_=reference_step(g,se,tape,xe)
    dl=alt if dec.reason=="protected" else base
    mov=ray_edits(g,s.public(),s.real,dl)
    d,_=reference_step(g,s,tape,mov)
    assert dec.old_known==s0.k and dec.new_known==e.k
    assert dec.added_unknown_sight==e.k-s0.k
    assert {v for v in a if v not in s.k}==set(s0.fresh)
    assert {v for v in b if v not in se.k}==set(e.fresh)
    old_right=f((2,2)) if not negative else f((2,3))
    if not negative:
        assert dec.reason=="protected" and d.real==e.real==alt
        assert not dec.added_unknown_sight and not dec.removed_unknown_sight
        assert not dec.lost_by_confirmation and not dec.lost_by_reachability
        assert d0[q]==d0[second]==old_right and d1[q]==d1[second]==m
        allowed0=board_cells(g)-(k0-base)
        allowed1=board_cells(g)-(k1-alt)
        assert [literal_distance(g,p,h,allowed0) for h in (q,second)]==[5,6]
        assert [literal_distance(g,p,h,allowed1) for h in (q,second)]==[3,4]
        assert s0.p==old_right and e.p==d.p==m
        assert s0.target==e.target==d.target==initial_target and s0.cursor==e.cursor==d.cursor
        assert e.projected_with_hidden()==d.projected_with_hidden()
        d2,_=reference_step(g,d,tape,())
        e2,_=reference_step(g,e,tape,())
        assert e2.projected_with_hidden()==d2.projected_with_hidden()
        assert xy["x"] in e2.fresh and xy["x"] not in e2.real
        assert d2.real==e2.real==alt
    else:
        assert dec.reason=="unknown-sight-changed"
        assert dec.added_unknown_sight=={q} and not dec.removed_unknown_sight
        assert dec.lost_by_confirmation=={q}
        assert dec.lost_by_reachability=={f((0,0)),f((1,0))}
        assert d.projected_with_hidden()==s0.projected_with_hidden() and d.real==s0.real
        assert s0.target==initial_target
        if initial_target==q:
            assert e.target!=q and e.cursor>s0.cursor
        else:
            assert e.target==initial_target and e.cursor==s0.cursor
    test_guards(g,s,base,alt,H,m)
    decision_key=s.public(),s.real,dec.reason,dec.added_unknown_sight,dec.lost_by_confirmation,dec.lost_by_reachability
    return decision_key,dict(terrain="negative" if negative else "positive",mirror=mirror,
        old_open_removed=len(dec.old_open_removed),unknown_sight_added=len(dec.added_unknown_sight),
        unknown_sight_removed=len(dec.removed_unknown_sight),
        held_old=len(keep),lost_confirmation=sorted(dec.lost_by_confirmation),
        lost_provisional_reach=sorted(dec.lost_by_reachability),
        lost_true_open=len(dec.lost_true_open),p=p,
        delayed_reason=dec.reason,early_delayed_same_after_commit=(
            d.projected_with_hidden()==e.projected_with_hidden() and d.real==e.real),
        target_labels_equal_after_commit=(d.target==e.target and d.cursor==e.cursor))


def main():
    out=[]
    admitted=0
    public_pairs=defaultdict(set)
    for negative in (False,True):
        for mirror in (False,True):
            _,xy,second,_=shape(negative,mirror)
            agg=defaultdict(int)
            for lead in (xy["q"],second):
                for order_variant in (0,1):
                    key,d=test_one(negative,mirror,lead,order_variant)
                    public_pairs[negative,mirror].add(key)
                    agg[d["delayed_reason"]]+=1
                    if d["delayed_reason"]=="protected":
                        admitted+=1
                        assert d["early_delayed_same_after_commit"]
                    d["fixed_first_artificial_target"]=lead
                    d["fixed_tail_order"]=order_variant
                    out.append(d)
            assert sum(agg.values())==4
    assert len(out)==16 and admitted==8
    assert len(public_pairs)==4 and all(len(v)==1 for v in public_pairs.values())
    print(json.dumps(dict(status="mechanism only; early and delayed are equal in all positives",
        artificial_tapes=len(out),public_state_groups=len(public_pairs),admitted=admitted,
        rejected=len(out)-admitted,records=out),separators=(",",":"),sort_keys=True))


if __name__=="__main__":
    main()
