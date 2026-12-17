"""Artificial QA kernel for an opening-only virtual curtain.
No tape, hidden destination/cursor, official input, scoreboard or time interface.
"""
from dataclasses import dataclass
from branch_gate import first_directions, plan_failure, signed_visibility


@dataclass(frozen=True)
class Comparison:
    reason: str
    old_open_removed: frozenset
    added_unknown_sight: frozenset
    removed_unknown_sight: frozenset
    lost_by_confirmation: frozenset
    lost_by_reachability: frozenset
    lost_true_open: frozenset
    eligible_old: frozenset
    eligible_new: frozenset
    kept_old_potential: frozenset
    old_known: frozenset
    new_known: frozenset
    labels_old: dict
    labels_new: dict


def inspect(g, pub, real, base, option, plausible):
    # This is a *prediction* made using input-time public state. Only the
    # artificial judge knows/can read what its next observation actually is.
    gone = base - option
    if gone:
        raise ValueError("option closes a previously planned open cell")
    if plan_failure(g,pub,real,base) or plan_failure(g,pub,real,option):
        raise ValueError("already planted/seen conflict, or no current route")
    a = signed_visibility(g,base,pub.p)
    b = signed_visibility(g,option,pub.p)
    k0 = pub.seen | frozenset(q for q,_ in a)
    k1 = pub.seen | frozenset(q for q,_ in b)
    f0 = first_directions(g,pub.p,k0-base)
    f1 = first_directions(g,pub.p,k1-option)
    e0 = frozenset(f0.keys()-k0)
    e1 = frozenset(f1.keys()-k1)
    keep = plausible&e0
    added,missing=k1-k0,k0-k1
    newly_known=keep&k1
    cut=(keep-k1)-e1
    lost_true=(keep&base)-option
    if g.flower in k0 or g.flower in k1:
        why="flower-excluded"
    elif a==b:
        why="no-signed-ray-change"
    elif added or missing:
        why="unknown-sight-changed"
    elif keep-e1 or lost_true:
        why="potential-destination-lost"
    elif not keep:
        why="no-potential-destination-test"
    else:
        why="protected"
    return Comparison(why,gone,added,missing,newly_known,cut,lost_true,e0,e1,keep,k0,k1,f0,f1)
