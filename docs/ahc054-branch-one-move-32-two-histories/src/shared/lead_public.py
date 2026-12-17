"""Public one-move-lead structural observer; artificial test adapter, no input."""
from dataclasses import dataclass
from branch_gate import first_directions, plan_failure, ray_edits, signed_visibility


@dataclass(frozen=True)
class Lead:
    reason: str
    directions: tuple
    mouth_index: int
    baseline_hold: frozenset
    logical_loss: frozenset
    physical_loss: frozenset
    branch_gain: int


def predict(g, real, p, seen, previous, signed):
    # real means the legal planned/actual occupancy at this public transition.
    # previous is a set of plausible hidden coordinates or None (unassigned).
    k = seen | frozenset(v for v, _ in signed)
    first = first_directions(g, p, k-real)
    live = frozenset(first.keys()-k)
    hs = previous & live
    if g.flower in k:
        return k, live, frozenset({g.flower}), first
    if previous-live:
        hs = live
    return k, live, frozenset(hs), first


def gate(g, pub, actual, base, alt, previous, predecessor, at, mouth, next_direction):
    if pub.p != predecessor:
        return Lead("not-ancestor-predecessor", (), -1, frozenset(), frozenset(), frozenset(), 0)
    if plan_failure(g,pub,actual,base) or plan_failure(g,pub,actual,alt):
        return Lead("illegal-preview", (), -1, frozenset(), frozenset(), frozenset(), 0)
    rs = signed_visibility(g,base,pub.p)
    if rs != signed_visibility(g,alt,pub.p) or mouth in pub.seen or mouth in dict(rs):
        return Lead("not-one-before-fresh-mouth", (), -1, frozenset(), frozenset(), frozenset(), 0)
    if ray_edits(g,pub,actual,base) != ray_edits(g,pub,actual,alt):
        raise AssertionError("signed equal but emitted different first wall")
    new_k,e,hs,first = predict(g,base,pub.p,pub.seen,previous,rs)
    tau = tuple(sorted({first[q] for q in hs if first[q] is not None}))
    if g.flower in new_k or tau != (at,):
        return Lead("next-position-not-unique",tau,-1,frozenset(),frozenset(),frozenset(),0)

    old = signed_visibility(g,base,at)
    new = signed_visibility(g,alt,at)
    a,b = dict(old),dict(new)
    if mouth in new_k or mouth not in a or mouth not in b or a[mouth] == b[mouth]:
        return Lead("mouth-is-not-first-difference",tau,-1,frozenset(),frozenset(),frozenset(),0)
    # Four exact ray sequences, including endpoints. Compare signed cells,
    # not just whether the mouth is the first geometrically changed cell.
    def raydir(x):
        if x[0] == at[0]:
            return 2 if x[1] < at[1] else 3
        if x[1] == at[1]:
            return 0 if x[0] < at[0] else 1
        raise AssertionError("not a ray cell")
    d = raydir(mouth)
    xa = [z for z in old if raydir(z[0])==d]
    xb = [z for z in new if raydir(z[0])==d]
    if [z for z in old if raydir(z[0])!=d] != [z for z in new if raydir(z[0])!=d]:
        return Lead("another-ray-changed",tau,-1,frozenset(),frozenset(),frozenset(),0)
    first_diff = next((i for i,(x,y) in enumerate(zip(xa,xb)) if x!=y),-1)
    if first_diff < 0 or xa[first_diff][0] != mouth or xb[first_diff][0] != mouth:
        return Lead("mouth-is-not-first-difference",tau,-1,frozenset(),frozenset(),frozenset(),0)

    k0,e0,_,lab0 = predict(g,base,at,new_k,hs,old)
    k1,e1,_,lab1 = predict(g,alt,at,new_k,hs,new)
    held = hs & e0
    logical = held - e1
    physical = (held & base) - alt
    direction_gain = sum(lab1.get(q)==next_direction and lab0[q]!=next_direction
                         for q in held if q in e1)
    if g.flower in k0 or g.flower in k1:
        reason = "flower-excluded"
    elif not held:
        reason = "no-baseline-held-potential"
    elif logical or physical:
        reason = "potential-destination-lost"
    elif not direction_gain or any(lab0[q]==next_direction and lab1[q]!=next_direction for q in held):
        reason = "no-safe-step-gain"
    else:
        reason = "ready"
    return Lead(reason,tau,first_diff,held,logical,physical,direction_gain)
