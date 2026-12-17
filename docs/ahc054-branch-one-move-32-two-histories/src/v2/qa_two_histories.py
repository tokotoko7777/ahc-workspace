"""AHC054 two NEW artificial entrance histories. Does not run the old 96 QA."""
from dataclasses import replace
import json

from branch_gate import Geometry, plan_failure, ray_edits, signed_visibility
from lead_public import gate, predict
from literal_stage import (
    board_cells, literal_distance, literal_neighbours, literal_rays, make_order,
    reference_first, reference_step, snapshot,
)


GRID = (".#S##","...##","##.##","##.##","m.v..","x#.#.","y#.#.","kb.#.","z###F")
S, F, V, P = (0,2),(8,4),(4,2),(3,2)
M, Z, CUT = (4,0),(8,0),(7,1)
X, SIDE = (5,0),(0,0)
B = tuple((i,2) for i in range(5)) + ((4,3),(4,4),(5,4),(6,4),(7,4),F)
O = frozenset((i,j) for i,row in enumerate(GRID) for j,c in enumerate(row) if c!="#")
G = Geometry(len(GRID),len(GRID[0]),S,F,O,B)
BASE, ALT = O-{M,Z}, O-{CUT}
EXPECTED = (
    ("straight", (X,), ((0,2),(1,2),(2,2),(3,2),(4,2))),
    ("side", (SIDE,X), ((0,2),(1,2),(1,1),(1,0),(1,1),(1,2),(2,2),(3,2),(4,2))),
)


def prove_shape():
    for layout in (O,BASE,ALT):
        assert all(literal_distance(G,S,p,layout) is not None for p in layout)
    W = set()
    for board in (BASE,ALT):
        assert sum(q in board for p in board for q in literal_neighbours(G,*p)) == 2*(len(board)-1)
        assert literal_distance(G,S,F,board) == len(B)-1
        own, open_stack = set(), [q for q in literal_neighbours(G,*V) if q in board and q not in B]
        while open_stack:
            p=open_stack.pop()
            if p in own:
                continue
            assert p not in B
            own.add(p)
            open_stack += [q for q in literal_neighbours(G,*p) if q in board and q not in B and q not in own]
        assert {q for p in own for q in literal_neighbours(G,*p) if q in B} == {V}
        W |= own
    assert BASE^ALT=={M,Z,CUT} and BASE^ALT<=W
    for r in B[:B.index(V)]:
        assert all(q not in BASE^ALT for q in literal_rays(G,r,BASE))
        assert all(q not in BASE^ALT for q in literal_rays(G,r,ALT))


def run_fixed(tape, mode):
    # Actual referee only. Blank actions after an eager turn-0 commitment.
    episodes=[]; ss=snapshot(G)
    for t in range(10):
        if mode=="early":
            edits=tuple(sorted(O-ALT)) if t==0 else ()
        else:
            edits=ray_edits(G,ss.public(),ss.real,BASE)
        aft, unused=reference_step(G,ss,tape,edits)
        episodes.append((ss,edits,aft))
        if ss.p==V:
            return episodes
        ss=aft
    raise AssertionError("artificial trigger did not occur within its fixed prefix")


def literal_predict(p, seen_prior, ground, path_worlds):
    scans=literal_rays(G,p,ground)
    seen=seen_prior|frozenset(scans)
    allowed=board_cells(G)-(seen-ground)
    eligible=frozenset(v for v in allowed-seen if literal_distance(G,p,v,allowed) is not None)
    assert F not in seen
    labels={q:reference_first(G,p,q,allowed) for q in eligible}
    possible=set()
    for path in path_worlds:
        if path and path[-1] in eligible:
            possible.add(path)
        else:
            assert not (set(path)&eligible)
            for q in eligible:
                possible.add(path+(q,))
    assert 0<len(possible)<=4096
    return scans,seen,eligible,labels,possible


def observer_to_lead(episodes):
    # Pure public update and exact independent enumeration of compatible
    # accepted-target histories. No use of the replay's actual q/cursor.
    coded=frozenset({None})
    worlds={()}
    for k,(s,edits,z) in enumerate(episodes):
        if s.p==P:
            return s.public(),s.real,coded,worlds
        p=s.public()
        n=z.public()
        post_ground=s.real-set(edits)
        sig=signed_visibility(G,post_ground,p.p)
        seen,candidates,held,moves=predict(G,post_ground,p.p,p.seen,coded,sig)
        ray,sseen,cand,label,paths=literal_predict(p.p,p.seen,post_ground,worlds)
        assert ray==tuple(q for q,_ in sig)
        assert sseen==seen==n.seen and tuple(q for q in ray if q not in p.seen)==n.fresh
        assert candidates==cand and held=={x[-1] for x in paths}
        assert all(moves[h]==label[h] for h in candidates)
        coded=frozenset(h for h in held if moves[h]==n.p)
        worlds={x for x in paths if label[x[-1]]==n.p}
        assert coded and coded=={x[-1] for x in worlds}, k
    raise AssertionError("lead not in bounded public trace")


def independent_lead(public, actual, world_paths):
    old_rays,k,e,d,pp=literal_predict(public.p,public.seen,BASE,world_paths)
    alt_rays,kk,ee,dd,qq=literal_predict(public.p,public.seen,ALT,world_paths)
    assert tuple((v,v in BASE) for v in old_rays) == tuple((v,v in ALT) for v in alt_rays)
    assert k==kk and e==ee and pp==qq and d==dd and M not in k
    movements={d[x[-1]] for x in pp}
    if movements!={V}:
        # A real tape taking V is not proof that public state forces V.
        assert V in movements
        refresh_waiting=(3,1)
        assert any(xs[-1]==refresh_waiting for xs in world_paths)
        assert refresh_waiting in k and refresh_waiting not in BASE
        assert SIDE in e and d[SIDE]==(2,2)
        return movements,None,None,None,None
    a,k0,e0,d0,pp0=literal_predict(V,k,BASE,pp)
    b,k1,e1,d1,pp1=literal_predict(V,k,ALT,pp)
    c0=tuple((q,q in BASE) for q in a);c1=tuple((q,q in ALT) for q in b)
    assert a==b and {x for x,y in zip(c0,c1) if x!=y}=={(M,False)}
    assert k0==k1 and M in k0 and F not in k0
    retained=frozenset(x[-1] for x in pp)&e0
    assert CUT in retained and CUT in BASE and CUT not in ALT
    loss=retained-e1
    assert not loss
    assert literal_distance(G,S,F,actual) is not None
    assert literal_distance(G,V,F,ALT) is not None
    physical=(retained&BASE)-ALT
    assert physical=={CUT}
    # (4,1) is the first step towards this ray's mouth, not the mouth itself.
    gain=sum(d1.get(q)==(4,1) and d0[q]!=(4,1) for q in retained)
    return movements,retained,loss,physical,gain


def expected_compare(tape,literal_old,literal_early,decision):
    assert decision.reason in {"next-position-not-unique","potential-destination-lost"}
    assert (decision.reason=="potential-destination-lost")== (decision.directions==(V,))
    # Calculation shadow and D are the same in the two negative cases; both
    # rerun the pre-action checks but install only BASE's permitted changes.
    assert len(literal_early)==len(literal_old)
    for i,((p,ts,s),(ep,et,es)) in enumerate(zip(literal_old,literal_early)):
        assert p.projected_with_hidden()==ep.projected_with_hidden()
        shadow_edits=ray_edits(G,p.public(),p.real,BASE)
        delayed_edits=ray_edits(G,p.public(),p.real,BASE)
        assert ts==shadow_edits==delayed_edits
        # Forks first at the signed mouth observation; actions aren't required
        # to be the same as eager (they place walls at different times).
        if p.p!=V:
            assert s.projected_with_hidden()==es.projected_with_hidden()
        else:
            assert s.k==es.k and s.fresh==es.fresh
            assert (s.k-s.real)^(es.k-es.real)=={M}
            assert literal_distance(G,p.p,F,s.real) is not None
            assert literal_distance(G,ep.p,F,es.real) is not None
    return literal_old[-1][0].p


def main():
    prove_shape()
    ret=[]
    distinct=set()
    for name,front,positions in EXPECTED:
        tape=make_order(G,front)
        base=run_fixed(tape,"base")
        eager=run_fixed(tape,"early")
        assert tuple(s.p for s,_,_ in base)==positions
        p,real,H,worlds=observer_to_lead(base)
        assert p.p==P
        distinct.add(p.seen)
        directions,held,ll,physical,gain=independent_lead(p,real,worlds)
        d=gate(G,p,real,BASE,ALT,H,P,V,M,(4,1))
        assert set(d.directions)==directions
        if directions=={V}:
            assert (d.baseline_hold,d.logical_loss,d.physical_loss,d.branch_gain)==(held,ll,physical,gain)
            assert d.physical_loss=={CUT} and X in d.baseline_hold
            assert d.reason=="potential-destination-lost"
        else:
            assert directions=={(2,2),V}
            assert d.reason=="next-position-not-unique"
            assert not d.baseline_hold and not d.logical_loss and not d.physical_loss
        seen_x=[t for t,(ss,_,_) in enumerate(base) if ss.p==V]
        assert len(seen_x)==1
        assert expected_compare(tape,base,eager,d)==V
        ret.append(dict(history=name,public_prefix_positions=positions,lead_observation_count=len(p.seen),
                        lead_support=len(H),prefix_possible_histories=len(worlds),
                        possible_public_next=sorted(directions),observed_next=V,
                        first_static_ray_difference=M,lead_forced=(directions=={V}),
                        protected_old_targets=None if held is None else len(held),
                        logical_loss=None if ll is None else len(ll),
                        actual_open_loss=None if physical is None else list(sorted(physical)),
                        first_direction_gain_on_kept_model=gain,
                        early_static_legal=True,reservation=d.reason,
                        noop_shadow_delayed_equal=True))
    assert len(distinct)==2
    print(json.dumps(dict(contract="artificial structure only",
        altered_plans=1,distinct_public_leads=len(distinct),positive_reservations=0,
        status="not admissible; natural promotion closed",histories=ret),
        sort_keys=True,separators=(",",":")))


if __name__=="__main__":
    main()
