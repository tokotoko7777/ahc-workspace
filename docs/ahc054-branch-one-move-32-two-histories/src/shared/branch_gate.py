"""AHC054 research only. Public branch shutter, not a contest solver.
No real input, timer, gen, submission, target tape, or score interface.
"""
from collections import deque
from dataclasses import dataclass
from fractions import Fraction


DIR = ((-1, 0), (1, 0), (0, -1), (0, 1))


@dataclass(frozen=True)
class Geometry:
    h: int
    w: int
    start: tuple
    flower: tuple
    initial: frozenset
    trunk: tuple

    def inside(self, p):
        return 0 <= p[0] < self.h and 0 <= p[1] < self.w

    def adj(self, p):
        for di, dj in DIR:
            q = p[0] + di, p[1] + dj
            if self.inside(q):
                yield q


@dataclass(frozen=True)
class Public:
    # At the input boundary: p is the current reported position. Seen and
    # fresh are from turns already observed, not this turn's future rays.
    p: tuple
    seen: frozenset
    fresh: tuple


@dataclass(frozen=True)
class Decision:
    plan: str
    edits: tuple
    trigger: bool


def visibility(g, open_cells, p):
    ans = []
    for di, dj in DIR:
        q = p[0] + di, p[1] + dj
        while g.inside(q):
            ans.append(q)
            if q not in open_cells:
                break
            q = q[0]+di, q[1]+dj
    return tuple(ans)


def signed_visibility(g, open_cells, p):
    # At a board edge, status can differ even when the scanned coordinates are
    # identical. Compare both, rather than truncation length alone.
    return tuple((v, v in open_cells) for v in visibility(g, open_cells, p))


def reach(g, start, free):
    if start not in free:
        return set()
    seen = {start}
    q = deque([start])
    while q:
        for v in g.adj(q.popleft()):
            if v in free and v not in seen:
                seen.add(v)
                q.append(v)
    return seen


def plan_failure(g, state, real, planned):
    # The solver is told original terrain and remembers its actual placements.
    # A cell merely closed in a draft plan is NOT yet a physically planted cell.
    if (not real <= g.initial or state.p not in state.seen or state.p not in real
            or not set(state.fresh) <= state.seen):
        return "invalid-input-state"
    if not planned <= real:
        return "would-reopen-an-actual-tree"
    if (real & state.seen) != (planned & state.seen):
        return "would-close-a-confirmed-open-cell"
    if not g.trunk or g.trunk[0] != g.start or g.trunk[-1] != g.flower:
        return "no-trunk-certificate"
    for p, q in zip(g.trunk, g.trunk[1:]):
        if q not in tuple(g.adj(p)):
            return "no-trunk-certificate"
    if not set(g.trunk) <= planned:
        return "breaks-trunk"
    # A fresh BFS on the proposed COMPLETE open plan, including current p:
    # keeping an entrance--flower path alone does not prove p--flower for an
    # arbitrary fabricated snapshot. In a valid run p has its seen-open trail.
    from_start = reach(g, g.start, planned)
    if state.p not in from_start or g.flower not in from_start:
        return "no-current-to-flower-certificate"
    return None


def ray_edits(g, state, real, planned):
    if plan_failure(g, state, real, planned):
        raise ValueError("unsafe plan")
    edits = tuple(sorted(q for q in visibility(g, planned, state.p)
                         if q in real and q not in planned))
    if len(edits) != len(set(edits)):
        raise ValueError("duplicate placement")
    if not set(edits) <= real - state.seen - {g.start, state.p, g.flower}:
        raise ValueError("illegal placement")
    updated = real - set(edits)
    # Independent fresh reachability on the actual board after this action.
    from_start = reach(g, g.start, updated)
    if not {g.flower, state.p} <= from_start:
        raise ValueError("actual route lost")
    return edits


def decide(g, state, real, plans, incumbent, alt, mouth, chamber, committed):
    # Function inputs are public. The fixture opts into a named shutter mode
    # BEFORE the replay. It does not choose a mode using hidden responses.
    if state.p == g.flower:
        return Decision(incumbent, (), False)
    keep = plans[incumbent]
    if plan_failure(g, state, real, keep):
        raise ValueError("incumbent was not protected")
    trigger = False
    if (not committed and alt != incumbent and g.flower not in state.seen
            and mouth in real - state.seen and mouth in chamber
            and mouth in visibility(g, keep, state.p)):
        change = keep ^ plans[alt]
        if (change and change <= chamber
                and not plan_failure(g, state, real, plans[alt])
                and signed_visibility(g, plans[alt], state.p)
                    != signed_visibility(g, keep, state.p)):
            incumbent = alt
            trigger = True
    return Decision(incumbent, ray_edits(g, state, real, plans[incumbent]), trigger)


def first_directions(g, p, known_walls):
    # Canonical first step for EVERY reachable provisional target at once.
    # OFFICIAL movement priority is the neighbor order in DIR above.
    if p in known_walls:
        raise ValueError("position declared a wall")
    step = {p: None}
    q = deque([p])
    while q:
        s = q.popleft()
        for t in g.adj(s):
            if t in step or t in known_walls:
                continue
            step[t] = t if p == s else step[s]
            q.append(t)
    return step


def distribute(posterior, eligible):
    # Only before flower discovery. Fraction is for small exact artificial QA.
    # On a uniformly random complete order with no used token still eligible
    # when redrawing, all remaining eligible relative orders are uniform.
    if not eligible or sum(posterior.values()) != 1:
        raise ValueError("invalid probability input")
    ex = sum((w for h, w in posterior.items() if h not in eligible), Fraction(0))
    r = {h: posterior.get(h, Fraction(0)) + ex / len(eligible) for h in eligible}
    if sum(r.values()) != 1:
        raise AssertionError("lost mass")
    return r


def next_move_mass(g, state, real, edits, posterior):
    if state.p == g.flower:
        return {}, frozenset(), {}
    if (len(edits) != len(set(edits))
            or not set(edits) <= real - state.seen - {g.start, state.p, g.flower}):
        raise ValueError("illegal hypothetical proposal")
    board = real - set(edits)
    if not {g.flower, state.p} <= reach(g, g.start, board):
        raise ValueError("illegal hypothetical route")
    seen = state.seen | frozenset(visibility(g, board, state.p))
    first = first_directions(g, state.p, seen-board)
    if g.flower in seen:
        return {first[g.flower]: Fraction(1)}, frozenset(), {g.flower: Fraction(1)}
    eligible = frozenset(first.keys() - seen)
    d = distribute(posterior, eligible)
    out = {}
    for j, x in d.items():
        v = first[j]
        out[v] = out.get(v, Fraction(0)) + x
    return out, eligible, d


def condition_after_move(position, first, dst_probability):
    use = {k: w for k, w in dst_probability.items() if first[k] == position and w}
    total = sum(use.values())
    if not total:
        raise ValueError("observed step outside model")
    return {k: w/total for k, w in use.items()}
