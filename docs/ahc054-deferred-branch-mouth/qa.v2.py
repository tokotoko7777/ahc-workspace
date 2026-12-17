"""Artificial QA only, no official format reader, RNG seed, timing or score.
Status of this file in the checkpoint: NOT RUN until root releases the lock.
"""
from collections import Counter, defaultdict, deque
from dataclasses import dataclass, replace
from fractions import Fraction
from itertools import permutations

from branch_gate import (
    Geometry, Public, decide, distribute, first_directions,
    next_move_mass, plan_failure, ray_edits, signed_visibility, visibility,
)


GRID = (
    "###S###",
    "#.#.#.#",
    ".......",
    ".##.##.",
    ".##.##.",
    "###.###",
    "###..F#",
)
S, F = (0, 3), (6, 5)
P1, P2 = (1, 3), (2, 3)
L1, DOWN = (2, 2), (3, 3)
HL, HR, Q, M = (1, 1), (1, 5), (2, 5), (2, 4)
EDGE, REMOTE = (2, 0), (4, 6)
TRUNK = tuple((i, 3) for i in range(7)) + ((6, 4), F)
OPEN = frozenset((r, c) for r, row in enumerate(GRID)
                 for c, tile in enumerate(row) if tile != "#")
G = Geometry(7, 7, S, F, OPEN, TRUNK)
SHORT = OPEN - {M, (3, 6), REMOTE}
LONG = OPEN - {(2, 6), EDGE, (3, 0)}
PLANS = {"short": SHORT, "long": LONG, "open": OPEN}
CHAMBER = frozenset(SHORT ^ LONG) | {Q}
MOVES = ("U", "D", "L", "R")
DXY = {"U": (-1, 0), "D": (1, 0), "L": (0, -1), "R": (0, 1)}


@dataclass(frozen=True)
class Snapshot:
    # Only LiteralWorld/fixture may see target, cursor or tape.
    p: tuple
    real: frozenset
    k: frozenset
    fresh: tuple
    target: tuple | None
    cursor: int

    def public(self):
        return Public(self.p, self.k, self.fresh)

    def projected_with_hidden(self):
        return self.p, self.k, self.fresh, self.k-self.real, self.target, self.cursor


def snapshot(g, real=None):
    return Snapshot(g.start, g.initial if real is None else real, frozenset({g.start}),
                    (g.start,), None, 0)


def board_cells(g):
    return frozenset((i,j) for i in range(g.h) for j in range(g.w))


def make_order(g, prefix, variant=0):
    tail = sorted(board_cells(g)-{g.start}-set(prefix))
    if variant == 1:
        tail.reverse()
    elif variant == 2:
        tail = tail[::2] + tail[1::2]
    elif variant == 3:
        tail = tail[1:] + tail[:1]
    result = tuple(prefix) + tuple(tail)
    assert len(result) == g.h*g.w-1 and set(result) == board_cells(g)-{g.start}
    return result


def literal_neighbours(g, r, c):
    # Different representation from the candidate's G.adj/delta.
    if r:
        yield r-1,c
    if r+1 < g.h:
        yield r+1,c
    if c:
        yield r,c-1
    if c+1 < g.w:
        yield r,c+1


def literal_distance(g, source, target, allowed):
    if source not in allowed or target not in allowed:
        return None
    q = deque([(source, 0)])
    done = {source}
    while q:
        v, d = q.popleft()
        if v == target:
            return d
        for u in literal_neighbours(g, *v):
            if u not in done and u in allowed:
                done.add(u)
                q.append((u,d+1))
    return None


def literal_rays(g, p, true_open):
    i,j = p
    axes = (
        ((x,j) for x in range(i-1,-1,-1)),
        ((x,j) for x in range(i+1,g.h)),
        ((i,x) for x in range(j-1,-1,-1)),
        ((i,x) for x in range(j+1,g.w)),
    )
    out = []
    for axis in axes:
        for v in axis:
            out.append(v)
            if v not in true_open:
                break
    return tuple(out)


def readable(g, s):
    return board_cells(g) - (s.k-s.real)


def legal_current(g, s):
    assert literal_distance(g, g.start, g.flower, s.real) is not None
    assert literal_distance(g, s.p, g.flower, s.real) is not None


def reference_first(g, p, target, allowed):
    # Literal individual BFS from each neighbor, not first-step propagation.
    d0 = literal_distance(g, p, target, allowed)
    if d0 is None or not d0:
        return None
    for d in MOVES:
        i,j = DXY[d]
        n = p[0]+i, p[1]+j
        if literal_distance(g, n, target, allowed) == d0-1:
            return n
    raise AssertionError("no shortest step")


def reference_step(g, s, hidden_order, edits, crosscheck=True):
    if s.p == g.flower:
        assert not edits
        return s, frozenset()
    blocked = set(edits)
    assert len(blocked) == len(edits)
    assert blocked <= (s.real-s.k-{s.p,g.start,g.flower})
    true = s.real-blocked
    legal_current(g, replace(s,real=true))
    scans = literal_rays(g, s.p, true)
    if crosscheck:
        assert scans == visibility(g, true, s.p)
    fresh = tuple(v for v in scans if v not in s.k)
    k = s.k|frozenset(fresh)
    allowed = board_cells(g) - (k-true)
    reach = frozenset(v for v in allowed if literal_distance(g,s.p,v,allowed) is not None)
    eligible = reach-k
    target, cursor = s.target, s.cursor
    if g.flower in k:
        target = g.flower
    elif target not in eligible:
        assert eligible
        # No previously consumed token is ever eligible when the current
        # target has become invalid. It cannot come back in a future graph.
        assert not (eligible & set(hidden_order[:cursor]))
        while cursor < len(hidden_order):
            target = hidden_order[cursor]
            cursor += 1
            if target in eligible:
                break
        else:
            raise AssertionError("artificial order exhausted")
    n = reference_first(g, s.p, target, allowed)
    assert n is not None and n in true
    if crosscheck:
        first = first_directions(g, s.p, k-true)
        assert set(first) == reach
        for v in reach:
            assert first[v] == reference_first(g,s.p,v,allowed)
    return Snapshot(n, true, k, fresh, target, cursor), eligible


def to_fork(g, plan, hidden_order, fully_planted, levels=2):
    s = snapshot(g, plan if fully_planted else g.initial)
    log = [s]
    previous = board_cells(g)-s.k
    for _ in range(levels):
        edits = () if fully_planted else ray_edits(g, s.public(), s.real, plan)
        s, seen_eligible = reference_step(g, s, hidden_order, edits)
        assert seen_eligible <= previous
        previous = seen_eligible
        log.append(s)
    return log


def assert_fork():
    tape = make_order(G,(Q,P1,HL,HR))
    old = to_fork(G,SHORT,tape,False)
    fixed_long = to_fork(G,LONG,tape,True)
    assert [u.p for u in old] == [S,P1,P2]
    assert old[2].target == Q and old[2].cursor == 1
    assert M not in old[2].k and F not in old[2].k
    assert [u.projected_with_hidden() for u in old] == [
        u.projected_with_hidden() for u in fixed_long
    ]

    start = old[2]
    act = decide(G,start.public(),start.real,PLANS,"short","long",M,CHAMBER,False)
    assert act.trigger and act.plan == "long" and set(act.edits) == {EDGE,(2,6)}
    assert M not in act.edits
    stop = decide(G,start.public(),start.real,PLANS,"short","short",M,CHAMBER,False)
    assert not stop.trigger and stop.edits == (M,)
    after_old, e_old = reference_step(G,start,tape,stop.edits)
    after_new, e_new = reference_step(G,start,tape,act.edits)
    corr, _ = reference_step(G,fixed_long[2],tape,())
    assert after_new.projected_with_hidden() == corr.projected_with_hidden()
    assert (after_old.p,after_old.target,after_old.cursor) == (DOWN,Q,1)
    assert (after_new.p,after_new.target,after_new.cursor) == (L1,HL,3)
    assert Q in e_old and Q not in e_new and Q in after_new.k
    assert M in after_old.k-after_old.real and M in after_new.k&after_new.real

    # This order is a legal different hidden world, but the public input (and
    # physical placement state) at the gate is THE SAME as in the first world.
    t2 = make_order(G,(HR,Q,P1,HL))
    s2 = to_fork(G,SHORT,t2,False)[2]
    assert s2.public() == start.public() and s2.real == start.real
    assert s2.target == HR and s2.cursor == start.cursor
    act2 = decide(G,s2.public(),s2.real,PLANS,"short","long",M,CHAMBER,False)
    assert act2 == act
    yy,_ = reference_step(G,s2,t2,act2.edits)
    assert (yy.p, yy.target, yy.cursor) == (M,HR,1)

    # Legal matched branch with the first world versus a WRONG target copied
    # from the second world despite having the same public prefix/cursor.
    fake,_ = reference_step(G,replace(start,target=HR),tape,act.edits)
    assert fake.projected_with_hidden() != after_new.projected_with_hidden()
    assert fake.p == M
    # A cursor from a different branch can skip an eligible token. The
    # invariant must reject this rather than silently keep the same targets.
    try:
        reference_step(G,replace(start,cursor=3),tape,act.edits)
    except AssertionError:
        pass
    else:
        raise AssertionError("foreign cursor accepted")

    p0 = {Q:Fraction(1,2), HR:Fraction(1,2)}
    old_moves,eo,_ = next_move_mass(G,start.public(),start.real,stop.edits,p0)
    fresh_moves,en,mass = next_move_mass(G,start.public(),start.real,act.edits,p0)
    assert eo == e_old and en == e_new
    assert old_moves == {DOWN:Fraction(1), L1:Fraction(0)}  # positive DOWN; zero-mass LEFT is retained
    assert sum(fresh_moves.values()) == 1 and M in fresh_moves
    assert mass[HR] > Fraction(1,2)
    assert all(type(w) is Fraction for w in mass.values())


def assert_failures_and_boundary():
    tape = make_order(G,(Q,P1,HL,HR))
    p2 = to_fork(G,SHORT,tape,False)[2]

    # Waiting until this turn's observations arrive is now a turn too late.
    after_wide, _ = reference_step(G,p2,tape,())
    assert M in after_wide.k and M in after_wide.real
    assert plan_failure(G,after_wide.public(),after_wide.real,SHORT) == \
        "would-close-a-confirmed-open-cell"
    try:
        reference_step(G,after_wide,tape,(M,))
    except AssertionError:
        pass
    else:
        raise AssertionError("late placement allowed")

    # Earlier legal tree is still invisible; matching confirmed cells alone
    # is not enough to permit opening that cell in an alternate completion.
    invisible,_ = reference_step(G,snapshot(G),tape,(REMOTE,))
    invisible_off,_ = reference_step(G,snapshot(G),tape,())
    assert invisible.projected_with_hidden() == invisible_off.projected_with_hidden()
    assert REMOTE not in invisible.k and REMOTE not in invisible.real
    assert REMOTE in invisible_off.real
    assert plan_failure(G,invisible.public(),invisible.real,LONG) == \
        "would-reopen-an-actual-tree"
    initial = snapshot(G)
    assert plan_failure(G,initial.public(),initial.real,SHORT-{(5,3)}) == "breaks-trunk"
    try:
        reference_step(G,initial,tape,((5,3),))
    except AssertionError:
        pass
    else:
        raise AssertionError("unseen but fatal trunk edit accepted")
    impossible = replace(p2,p=(4,0),k=frozenset({S,(4,0)}),fresh=())
    assert plan_failure(G,impossible.public(),impossible.real,OPEN-{(3,0)}) == \
        "no-current-to-flower-certificate"
    for bad_edits in (((5,3),), (F,), (P2,), (M,M)):
        try:
            reference_step(G,p2,tape,bad_edits)
        except AssertionError:
            pass
        else:
            raise AssertionError(("bad action accepted",bad_edits))

    # At the edge, array of visible coordinates identical, signed view differs.
    p = {"edge0": OPEN-{EDGE}, "edge1": OPEN}
    assert visibility(G,p["edge0"],p2.p) == visibility(G,p["edge1"],p2.p)
    assert signed_visibility(G,p["edge0"],p2.p) != signed_visibility(G,p["edge1"],p2.p)
    d = decide(G,p2.public(),p2.real,p,"edge0","edge1",EDGE,{EDGE},False)
    assert d.trigger and d.plan == "edge1" and not d.edits

    seen_flower = replace(G,flower=(6,3),trunk=TRUNK[:-2])
    assert seen_flower.flower in p2.k
    no = decide(seen_flower,p2.public(),p2.real,PLANS,"short","long",M,CHAMBER,False)
    assert not no.trigger and no.plan=="short"
    at_end = replace(p2,p=F,k=p2.k|{F},fresh=())
    assert not decide(G,at_end.public(),at_end.real,PLANS,"short","long",M,CHAMBER,False).edits


def assert_public_only_pairs():
    # 24 deterministic front orders times 4 deterministic full tails, no RNG.
    groups = defaultdict(set)
    repeats = good = 0
    for front in permutations((HL,HR,Q,(3,1))):
        for variant in range(4):
            tape = make_order(G,front,variant)
            eager_short = to_fork(G,SHORT,tape,True)
            lazy_short = to_fork(G,SHORT,tape,False)
            eager_long = to_fork(G,LONG,tape,True)
            assert [s.projected_with_hidden() for s in eager_short] == \
                [s.projected_with_hidden() for s in lazy_short] == \
                [s.projected_with_hidden() for s in eager_long]
            s = lazy_short[-1]
            d = decide(G,s.public(),s.real,PLANS,"short","long",M,CHAMBER,False)
            assert d.trigger
            groups[(s.public(),s.real)].add(d)
            repeats += 1
            # Share ONLY this exact tape's pre-action snapshot, never overwrite
            # hidden target/cursor with the baseline from another random order.
            b,_ = reference_step(G,s,tape,d.edits)
            e,_ = reference_step(G,eager_long[-1],tape,())
            assert b.projected_with_hidden() == e.projected_with_hidden()
            # After a real commit all further edits use the chosen plan.
            d1 = decide(G,b.public(),b.real,PLANS,"long","short",M,CHAMBER,True)
            assert not d1.trigger and d1.plan == "long"
            b2,_ = reference_step(G,b,tape,d1.edits)
            e2,_ = reference_step(G,e,tape,())
            assert b2.projected_with_hidden() == e2.projected_with_hidden()
            if front[0] == (3,1):             # equal shortest path, D before L
                assert b.p == DOWN and b.target == (3,1)
            good += 1
    assert repeats==good==96 and len(groups)==1 and all(len(v)==1 for v in groups.values())
    return good, len(groups)


def assert_cursor_law():
    # Abstract exhaustive projections of progressively eliminated eligibility.
    # No artificial coordinates or scores; only the order and its consumption.
    fixed = (frozenset(range(5)),frozenset(range(1,5)),
             frozenset((2,3,4)),frozenset((3,4)),frozenset({4}))
    hist_counts = defaultdict(Counter)
    for tape in permutations(range(5)):
        cursor = 0
        target = None
        history = ()
        for j, avail in enumerate(fixed):
            if target not in avail:
                assert not set(tape[:cursor])&avail
                while tape[cursor] not in avail:
                    cursor += 1
                target = tape[cursor]
                cursor += 1
            assert set(tape[:cursor])&avail == {target}
            hist_counts[j,history][target] += 1
            history = history+(target,)
    checked = 0
    for (j,h), c in hist_counts.items():
        old = None if not h else h[-1]
        pred = distribute({old:Fraction(1)},fixed[j])
        assert pred == {i:Fraction(c[i],sum(c.values())) for i in fixed[j]}
        checked += 1

    def first(order, family):
        return next(x for x in order if x in family)
    xs, ys = {0,1},{1,2}
    collisions = sum(first(o,xs)==first(o,ys) for o in permutations((0,1,2)))
    assert collisions == 2           # intersection / union = 1/3
    return checked


if __name__ == "__main__":
    assert_fork()
    assert_failures_and_boundary()
    n, g = assert_public_only_pairs()
    q = assert_cursor_law()
    print({"contract": "artificial QA; no scores", "matched_tapes": n,
           "public_groups": g, "conditioned_draw_histories": q})
