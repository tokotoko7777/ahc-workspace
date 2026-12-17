#!/usr/bin/env python3
"""No input file, seed, solver, official judge, or performance clock. Four frozen toys."""
import argparse
from collections import deque
import csv
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path

N = 20
S, G, U = (7, 11), (7, 12), (6, 12)
QA, QD = (8, 12), (5, 12)
HA, HB = (6, 19), (7, 9)
DIRS = (("R", 0, 1), ("U", -1, 0), ("L", 0, -1), ("D", 1, 0))
STATES = 65536
SLOTS = 4
FIXED_DOCS = {
    "ARTIFICIAL_FIXED.md": "3dfc074af8d5b8b94ce3fc4445eb29f96bd90c2f9a74b3a9bcf9b7075d0ef1f1",
    "CAPACITY_GATE_BUFFER.md": "8c8d2a6cb70dc07a7604b65494efbcac139b6297417ab538306acb4f0b8cd87e",
    "QA_RULES.md": "c6411be17508d04dcd9b24784f111fdac2c372f807c048c2f4bb090d160ca1a7",
}


def check(cond, msg):
    if not cond:
        raise ValueError(msg)


class Refused(ValueError):
    pass


@dataclass(frozen=True)
class Board:
    floor: frozenset
    home: dict
    initial: dict


@dataclass(frozen=True)
class Op:
    p: tuple
    k: int
    d: str
    l: int = 1

    def json(self):
        return [*self.p, self.k, self.d, self.l]


def by_vector(a, cells, delivered, op):
    """Coordinate dictionary, direct slice transfer and source/end pop. Mutating success only."""
    y, x = op.p
    d = {q: (dy, dx) for q, dy, dx in DIRS}
    if op.d not in d or op.p not in a.floor:
        raise Refused("source/direction")
    origin = cells.get(op.p, [])
    if not 0 <= op.k < len(origin) or not 1 <= op.l <= op.k + 1:
        raise Refused("take/distance")
    dy, dx = d[op.d]
    path = tuple((y + t * dy, x + t * dx) for t in range(1, op.l + 1))
    if any(p not in a.floor for p in path):
        raise Refused("wall")
    dest = path[-1]
    receive = cells.get(dest, [])
    tail = list(reversed(origin[op.k:]))
    height = len(receive) + len(tail)
    if height > 8:
        raise Refused(f"capacity:{height}")
    before = list(origin), list(receive)
    patches = ((op.p, origin[:op.k]), (dest, receive + tail))
    joined = []
    for p, stack in patches:
        while stack and stack[-1][0] == a.home.get(p):
            z = stack.pop()
            delivered.add(z)
            joined.append(z)
        if stack:
            cells[p] = stack
        else:
            cells.pop(p, None)
    return {"path": [list(p) for p in path], "before": before, "carried": tail,
            "height_before_home": height, "delivered": joined,
            "after": [cells.get(op.p, []), cells.get(dest, [])]}


def index(p):
    return p[0] * N + p[1]


def by_array(tile, stat, op):
    """Independent immutable 400 slots with floor/den string, explicit top-by-top transfer."""
    y, x = op.p
    b, h = stat
    if not (0 <= y < N and 0 <= x < N):
        raise Refused("source/direction")
    i = y * N + x
    if tile[i] == "#" or op.d not in "UDLR" or len(op.d) != 1:
        raise Refused("source/direction")
    c = len(b[i])
    num = c - op.k
    if num < 1 or op.k < 0 or op.l < 1 or op.l - 1 > op.k:
        raise Refused("take/distance")
    path = []
    for _ in range(op.l):
        if op.d == "U":
            y -= 1
        elif op.d == "D":
            y += 1
        elif op.d == "L":
            x -= 1
        else:
            x += 1
        j = y * N + x
        if not (0 <= y < N and 0 <= x < N) or tile[j] == "#":
            raise Refused("wall")
        path.append([y, x])
    take = tuple(b[i][z] for z in range(c - 1, op.k - 1, -1))
    occupancy = len(b[j]) + num
    if occupancy >= 9:
        raise Refused(f"capacity:{occupancy}")
    pending = list(b)
    pending[i], pending[j] = b[i][:op.k], b[j] + take
    reached = []
    for hpos in (i, j):
        a = pending[hpos]
        r = len(a)
        while r > 0 and a[r - 1].startswith(tile[hpos]):
            r -= 1
            reached.append(a[r])
        pending[hpos] = a[:r]
    meta = {"path": path, "before": [list(b[i]), list(b[j])], "carried": list(take),
            "height_before_home": occupancy, "delivered": reached,
            "after": [list(pending[i]), list(pending[j])]}
    return (tuple(pending), h | frozenset(reached)), meta


def fingerprint(cells, done):
    shape = [[*p, list(cells[p])] for p in sorted(cells)]
    msg = json.dumps([shape, sorted(done)], separators=(",", ":")).encode()
    return hashlib.sha256(msg).hexdigest()


class Dual:
    def __init__(self, case, label, board, event_log, sink):
        self.case, self.label, self.a = case, label, board
        self.event_log, self.sink = event_log, sink
        self.cells = {p: list(s) for p, s in board.initial.items()}
        self.done = set()
        self.ids = sorted(x for stack in self.cells.values() for x in stack)
        self.tile = tuple(board.home.get((i // N, i % N), "." if (i // N, i % N) in board.floor else "#") for i in range(N * N))
        self.stat = tuple(tuple(self.cells.get((i // N, i % N), ())) for i in range(N * N)), frozenset()
        self.n = 0
        self.audit()
        self.record({"status": "begin", "floor": [list(p) for p in sorted(board.floor)], "nests":
                     [[*p, board.home[p]] for p in sorted(board.home)], "towers": [[*p, self.cells[p]] for p in sorted(self.cells)]})

    def record(self, fields):
        row = {"case": self.case, "trace": self.label, "step": self.n, **fields, "state": fingerprint(self.cells, self.done)}
        self.event_log.append(row)
        self.sink.write(json.dumps(row, sort_keys=True) + "\n")

    def audit(self):
        check(self.stat[1] == self.done, "returned IDs differ")
        for i, s in enumerate(self.stat[0]):
            p = i // N, i % N
            check(tuple(self.cells.get(p, ())) == s, f"ordered stack mismatch: {p}")
            if s:
                check(p in self.a.floor and len(s) <= 8, f"board validity: {p}")
                check(s[-1][0] != self.a.home.get(p), f"unreturned top: {p}")
        live = [z for s in self.cells.values() for z in s]
        check(sorted(live + list(self.done)) == self.ids, "ID conservation")

    def step(self, op, phase, expected=None):
        sig = fingerprint(self.cells, self.done)
        s1 = s2 = None
        try:
            v = by_vector(self.a, self.cells, self.done, op)
        except Refused as e:
            s1 = str(e)
        try:
            nxt, w = by_array(self.tile, self.stat, op)
        except Refused as e:
            s2 = str(e)
        if expected is not None:
            check(s1 == s2 == expected and sig == fingerprint(self.cells, self.done), f"refusal mismatch: {s1} {s2}")
            self.audit()
            self.record({"phase": phase, "op": op.json(), "status": "refused", "reason": s1})
            return None
        check(s1 is None and s2 is None, f"unexpected refusal: {s1} {s2}, {self.case}, {self.label}, {op}")
        check(dict(v, before=list(v["before"])) == w, f"operation mismatch: {self.case}, {self.label}, {op}")
        self.stat = nxt
        self.n += 1
        self.audit()
        self.record({"phase": phase, "op": op.json(), "status": "legal", **w})
        return w

    def stack(self, p):
        return self.cells.get(p, [])

    def many(self, moves, phase):
        for o in moves:
            self.step(o, phase)

    def complete(self):
        return not self.cells and len(self.done) == len(self.ids)


def fixture(which, q_home=False):
    floor = {(7, j) for j in range(13)} | {(6, j) for j in range(12, 20)}
    floor |= {(8, 1), (9, 1), (8, 3), (9, 3)}
    if which != "no-pocket":
        floor.add(QD if which == "long-detour" else QA)
    if which == "over-capacity":
        floor |= {(i, 12) for i in range(9, 13)}
    starts = {(7, j): (f"A{j}",) for j in range(8)}
    starts.update({(6, j): (f"B{j}",) for j in (range(13, 14) if which == "long-detour" else range(13, 18))})
    starts.update({(8, 1): ("Cs",), (8, 3): ("Ds",)})
    if which == "over-capacity":
        starts.update({(i, 12): (f"C{i}",) for i in range(9, 13)})
    homes = {HA: "A", QA if q_home else HB: "B", (9, 1): "C", (9, 3): "D"}
    return Board(frozenset(floor), homes, starts)


def prefix(which):
    group_a = [Op((7, x), 0, "R") for j in range(7, -1, -1) for x in range(j, 11)]
    group_b = []
    for j in (range(13, 14) if which == "long-detour" else range(13, 18)):
        group_b += [Op((6, x), 0, "L") for x in range(j, 12, -1)] + [Op(U, 0, "D")]
    put_c = [Op((y, 12), 0, "U") for v in range(9, 13) for y in range(v, 8, -1)] if which == "over-capacity" else []
    return group_a, group_b, put_c


def post_a():
    return [Op((6, x), 0, "R") for x in range(12, 19)]


def post_b():
    return [Op((7, x), 0, "L") for x in (12, 11, 10)]


def old_fixed(which):
    keep_a, keep_b = ((1, 0), 1) if which == "long-detour" else ((5, 2, 0), 5)
    return [op for k in keep_a for op in (Op(S, k, "R"), Op(G, keep_b, "U"))] + post_a() + post_b()


def new_fixed(which):
    deliver_a = [Op(S, 0, "R"), Op(G, 0, "U")] + post_a()
    if which == "long-detour":
        return [Op(G, 0, "U"), Op(U, 0, "U")] + deliver_a + [Op(QD, 0, "D"), Op(U, 0, "D")] + post_b()
    return [Op(G, 0, "D")] + deliver_a + [Op(QA, 0, "U")] + post_b()


def suffix():
    return [Op((8, 1), 0, "D"), Op((8, 3), 0, "D")]


def checkpoint(d, which):
    a, b, c = prefix(which)
    # These are separately interesting even though all do go through both replayers.
    check(len(a) == 60 and len(b) == (2 if which == "long-detour" else 20), "prefix length")
    check(len(c) == (10 if which == "over-capacity" else 0), "prefix C length")
    d.many(a, "shared-prefix-A")
    d.many(b, "shared-prefix-B")
    d.many(c, "fixed-C-preparation")
    check(not d.done and not d.stack(U), "prefix returns or occupied corner")
    check(d.stack(S) == [f"A{j}" for j in reversed(range(8))], "red checkpoint IDs")
    check(d.stack(G) == [f"B{j}" for j in (range(13, 14) if which == "long-detour" else range(13, 18))], "blue checkpoint IDs")
    check(d.stack(QA) == ([f"C{i}" for i in range(9, 13)] if which == "over-capacity" else []), "q checkpoint")
    check(d.stack((8, 1)) == ["Cs"] and d.stack((8, 3)) == ["Ds"], "stationary side towers")


def as_dirs(p):
    for label, dy, dx in DIRS:
        yield label, (p[0] + dy, p[1] + dx)


def path(floor, start, goal, avoid):
    if start not in floor or goal not in floor or goal in avoid:
        return None
    todo = deque([start])
    prev = {start: None}
    while todo:
        now = todo.popleft()
        if now == goal:
            out = []
            while prev[now] is not None:
                p, direction = prev[now]
                out.append(Op(p, 0, direction))
                now = p
            return out[::-1]
        for direction, to in as_dirs(now):
            if to in floor and to not in prev and to not in avoid:
                prev[to] = (now, direction)
                todo.append(to)
    return None


def park_proposals(d):
    floor, blocked = d.a.floor, set(d.cells)
    check(path(floor, S, HA, blocked - {S}) is None, "A could already reach its nest")
    check(path(floor, S, HA, blocked - {S, G}) is not None, "removing B does not reopen A")
    out = []
    for q in sorted(floor - blocked - set(d.a.home) - set(d.a.initial)):
        rp = path(floor, S, HA, (blocked - {S, G}) | {q})
        bp = path(floor, G, q, blocked - {G})
        be = path(floor, q, HB, blocked - {S, G})
        if rp is not None and bp is not None and be is not None:
            out.append((q, bp + rp + be))
    return out[:SLOTS]


def fully_replay(case, label, prepared, mode, notes, sink):
    d = Dual(case, label, prepared, notes, sink)
    checkpoint(d, case)
    pn, head = d.n, (list(d.stack(S)), list(d.stack(G)))
    if mode == "old":
        d.many(old_fixed(case), "window-old")
    else:
        q = QD if case == "long-detour" else QA
        park_count = 2 if case == "long-detour" else 1
        path_a_count = 9
        moves = new_fixed(case)
        for i, op in enumerate(moves, 1):
            z = d.step(op, "window-park" if i <= park_count else "window-A" if i <= park_count + path_a_count else "window-B")
            # The proposed branch never borrows a support even if a slab could reach it.
            check(op.k == 0 and op.l == 1 and z["before"][1] == [], "not whole, unit, empty-landing move")
            if park_count < i <= park_count + path_a_count:
                check(q != op.p and list(q) not in z["path"], "park used as support")
                check(all(c[0] == "A" for c in z["carried"]), "unexpected carried payload")
                check(d.stack(q) == (head[1][::-1] if park_count == 1 else head[1]), "parked stack changed during A")
            else:
                check(all(c[0] == "B" for c in z["carried"]), "unexpected carried payload")
            check(d.stack((8, 1)) == ["Cs"] and d.stack((8, 3)) == ["Ds"], "other side towers changed")
            if case == "positive":
                at = {
                    1: (q, head[1][::-1]),
                    2: (G, head[0][::-1]),
                    3: (U, head[0]),
                    10: (HA, []),
                    11: (G, head[1]),
                    14: (HB, []),
                }
                if i in at:
                    p, expected = at[i]
                    check(d.stack(p) == expected, f"fixed checkpoint at {i}")
                if i in (10, 14):
                    check(set(head[0]).issubset(d.done), "A home ID set missing")
                if i == 14:
                    check(set(head[1]).issubset(d.done), "B home ID set missing")
    window = d.n - pn
    after = fingerprint(d.cells, d.done)
    d.many(suffix(), "shared-suffix")
    return {"prefix": pn, "window": window, "suffix": 2, "total": d.n, "residual": len(d.ids) - len(d.done),
            "after_window": after, "after_finish": fingerprint(d.cells, d.done), "complete": d.complete()}


def count_search(floor, fixed, start, home, count, whole):
    """Exact one-active-color primitive graph on the predeclared smaller lane; no ID rules."""
    points = tuple(sorted(floor))
    ix = {p: j for j, p in enumerate(points)}
    st = tuple(count if p == start else 0 for p in points)
    others = tuple(fixed.get(p, 0) for p in points)
    initial = (st, None, None)
    came = {st: initial}
    q = deque([st])
    visited = arcs = 0
    # Independent ray construction: do not call replay or path.
    all_rays = []
    for i, p in enumerate(points):
        rays = []
        for dr in range(4):
            label = "UDLR"[dr]
            ry, rx = (-1, 1, 0, 0)[dr], (0, 0, -1, 1)[dr]
            line = []
            for n in range(1, 9):
                dst = p[0] + n * ry, p[1] + n * rx
                if dst not in ix:
                    break
                line.append(ix[dst])
            rays.append((label, tuple(line)))
        all_rays.append(rays)
    while q:
        t = q.popleft()
        visited += 1
        if not any(t):
            found = []
            while came[t][1] is not None:
                t, _, op = came[t]
                found.append(op.json())
            return {"status": "exact", "cost": len(found), "visited": visited, "edges": arcs, "moves": found[::-1]}
        for i, v in enumerate(t):
            if not v:
                continue
            # u counts only active elements left; k from the legal rule includes the fixed base.
            for u in (range(1) if whole else range(v)):
                keep = others[i] + u
                carried = v - u
                for label, ray in all_rays[i]:
                    for n, j in enumerate(ray[:keep + 1], 1):
                        if others[j] + t[j] + carried > 8:
                            continue
                        arcs += 1
                        nxt = list(t)
                        nxt[i] = u
                        nxt[j] = 0 if points[j] == home else nxt[j] + carried
                        nxt = tuple(nxt)
                        if nxt not in came:
                            if len(came) >= STATES:
                                return {"status": "capped", "visited": visited, "edges": arcs}
                            came[nxt] = (t, i, Op(points[i], keep, label, n))
                            q.append(nxt)
    return {"status": "unreachable", "visited": visited, "edges": arcs}


def small(which, notes, sink):
    # Coordinates of s,c,u,q fixed; compress only the unoccupied west/east tail as preregistered.
    floor = {(7, j) for j in range(9, 13)} | {(6, j) for j in range(12, 15)}
    if which != "no-pocket":
        floor.add(QD if which == "long-detour" else QA)
    count = 1 if which == "long-detour" else 5
    hs = {"A": (6, 14), "B": HB}
    starts = {"A": S, "B": G}
    sizes = {"A": 8, "B": count}
    ghost = {QA: 4} if which == "over-capacity" else {}
    solution = {}
    for whole in (True, False):
        for j, order in enumerate(("AB", "BA")):
            active, guard = order
            t1 = count_search(floor, {starts[guard]: sizes[guard]} | ghost, starts[active], hs[active], sizes[active], whole)
            check(t1["status"] != "capped", f"small stage 1 capped: {which} {order}")
            t2 = count_search(floor, ghost, starts[guard], hs[guard], sizes[guard], whole) if t1["status"] == "exact" else None
            if t2:
                check(t2["status"] == "exact", f"small stage 2 not exact: {which} {order}")
            total = (t1["cost"] + t2["cost"]) if t2 else None
            key = ("whole" if whole else "split") + f"/{j}/{order}"
            solution[key] = {"status": "exact" if t2 else "unreachable", "total": total, "first": t1, "second": t2}
            if t2:
                tiles = {S: tuple(f"A{i}" for i in reversed(range(8))), G: tuple(f"B{i}" for i in range(13, 13 + count))}
                if ghost:
                    tiles[QA] = tuple(f"C{i}" for i in range(9, 13))
                b = Board(frozenset(floor), {hs["A"]: "A", hs["B"]: "B"}, tiles)
                duo = Dual(which, "small-" + key, b, notes, sink)
                for z in (t1, t2):
                    for y, x, k, direction, length in z["moves"]:
                        duo.step(Op((y, x), k, direction, length), "count-BFS-witness")
                check(duo.n == total and len(duo.done) == count + 8, "reduced oracle witness failed")
                check(duo.cells == ({QA: list(tiles[QA])} if ghost else {}), "stationary tower changed in small oracle")
    return solution


def check_cut_geometry(floor, full_proof):
    def component(s, ban):
        seen, q = {s}, deque([s])
        while q:
            for _, p in as_dirs(q.popleft()):
                if p in floor and p != ban and p not in seen:
                    seen.add(p)
                    q.append(p)
        return seen

    west = component(S, G)
    east = component(G, S)
    check(HA not in west and HB not in east, "mandatory cuts")
    edges_west = [(p, n) for p in west for _, n in as_dirs(p) if n in floor and n not in west]
    check(edges_west == [(S, G)], "alternate A entry")
    check(G in floor and U in floor and HA in floor, "missed positive geometry")
    for x in range(13, 20):
        p = (6, x)
        want = {(6, x - 1)} | ({(6, x + 1)} if x < 19 else set())
        have = {i for _, i in as_dirs(p) if i in floor}
        check(have == want, "not a seven-cut straight tail")
    proof = {"sole_west_ingress": [list(S), list(G)], "tail_cuts": 7,
             "reason_B_before_A": "S cannot receive a slab and jumping over it leaves an undelivered blue east of S"}
    if full_proof:
        proof.update(A_to_gate_moves_lower_bound=3, gate_to_corner_moves_lower_bound=3,
                     B_after_A_moves_lower_bound=3, positive_serial_lower_bound=16)
    return proof


def event_grid(case, old, reduced, proposals, forced_detour=False):
    # Two coordinates, one completion event each, both pickups already done.
    arcs = []
    old_window = old["window"]
    if reduced["split/0/AB"]["status"] == "exact":
        arcs.extend([("00", "10", old_window - len(post_b()), "A home, split allowed"),
                     ("10", "11", len(post_b()), "B home")])
    # No 00->01 edge when the B-only exhaustive control cannot reach its home.
    check(reduced["split/1/BA"]["status"] == "unreachable", "unexpected virtual ordering transition")
    order = ["00", "10", "01"]
    if case != "long-detour" or forced_detour:
        for q, moves in proposals[:2]:  # 2 old serial slots + remaining 2 slots.
            before = 2 if q == QD else 1
            a, b = f"P{q}-A0", f"P{q}-A1"
            order.extend([a, b])
            arcs.extend([("00", a, before, "B to empty q"),
                         (a, b, 9, "A home, reserved q"),
                         (b, "11", len(moves) - before - 9, "B q to its home")])
    order.append("11")
    costs = {"00": (0, [])}
    for i in order:
        if i not in costs:
            continue
        dist, seq = costs[i]
        for src, dest, cost, desc in arcs:
            if src == i and (dest not in costs or dist + cost < costs[dest][0]):
                costs[dest] = dist + cost, seq + [desc]
    check("11" in costs, "old event-grid variant lost old path")
    return {"optimal_local_moves": costs["11"][0], "used_events": costs["11"][1], "arcs": arcs,
            "unreachable_from_start": [x for x in order if x not in costs]}


def four_slot_rows(case, old_demo, proposals, reduced):
    # All arms take exactly four proposal slots. A present but unsuccessful slot is not dropped.
    slots = {}

    def old_arm(use_whole):
        method = "whole" if use_whole else "split"
        ab = reduced[f"{method}/0/AB"]
        ba = reduced[f"{method}/1/BA"]
        check(ba["status"] == "unreachable", "BA unexpectedly reachable")
        check((ab["total"] is None) == use_whole, "AB availability mismatch")
        ev = ("whole" if use_whole else "small-exact/full-witness")
        return [("AB", "complete" if not use_whole else "unreachable", old_demo["window"] if not use_whole else None, ev),
                ("BA", "unreachable", None, "reduced exact and whole A8 blocks B last passage"),
                ("none", "unused", None, "no event"), ("none", "unused", None, "no event")]

    slots["old-whole"] = old_arm(True)
    slots["old-split"] = old_arm(False)
    slots["old-event-grid"] = old_arm(False)
    parks = []
    if case != "long-detour":
        for q, ops in proposals:
            parks.append((f"park-{q[0]}-{q[1]}", "complete", len(ops), "same physical unit path as independently replayed"))
    elif proposals:
        parks.append(("park-5-12", "out-of-scope", None, "B size=1 below branch's preset 5; force-replay only"))
    unused = ("none", "unused", None, "no further promotion")
    slots["park-only"] = (parks + [unused] * SLOTS)[:SLOTS]
    slots["grid-with-park"] = (slots["old-event-grid"][:2] + parks + [unused] * SLOTS)[:SLOTS]
    rows = []
    for arm, vals in slots.items():
        check(len(vals) == SLOTS, "candidate denominator")
        for k, (it, status, cost, why) in enumerate(vals):
            rows.append({"case": case, "arm": arm, "slot": k, "action": it, "status": status, "local_moves": cost, "scope": why})
    return rows


def run_fixed(out, sink):
    notes, results, offers = [], {}, []
    for case in ("positive", "no-pocket", "long-detour", "over-capacity"):
        b = fixture(case)
        probe = Dual(case, "geometry-checkpoint", b, notes, sink)
        checkpoint(probe, case)
        proposals = park_proposals(probe)
        short = small(case, notes, sink)
        old = fully_replay(case, "old-split-witness", b, "old", notes, sink)
        check(old["complete"] == (case != "over-capacity"), "old end not as expected")
        check(old["residual"] == (4 if case == "over-capacity" else 0), "old residual")
        possible = [q for q, _ in proposals]
        results[case] = r = {"old": old, "pockets": possible, "small_count_oracle": short}
        r["cut_geometry"] = check_cut_geometry(b.floor, case in ("positive", "no-pocket"))
        r["old_event_grid"] = event_grid(case, old, short, [])
        r["with_park_event_grid"] = event_grid(case, old, short, proposals)
        check(r["old_event_grid"]["optimal_local_moves"] == old["window"], "old grid vs strong serial disagreement")
        if case == "long-detour":
            r["forced_detour_grid_diagnostic"] = event_grid(case, old, short, proposals, forced_detour=True)
            check(r["forced_detour_grid_diagnostic"]["optimal_local_moves"] == 14, "detour displaced old even though worse")
        if case in ("positive", "long-detour"):
            q = QD if case == "long-detour" else QA
            check(len(proposals) == 1 and proposals[0] == (q, new_fixed(case)), "unexpected geometric candidate or route")
            new = fully_replay(case, "park-witness" if case == "positive" else "forced-detour-witness", b, "park", notes, sink)
            r["new" if case == "positive" else "forced_detour"] = new
            check(new["complete"] and new["residual"] == 0, "new incomplete")
            check(new["after_window"] == old["after_window"] and new["after_finish"] == old["after_finish"], "window/suffix state differs")
            check((old["total"], new["total"]) == ((98, 96) if case == "positive" else (78, 80)), "full cost mismatch")
            r["retained"] = "park" if new["total"] < old["total"] else "old"
            check(r["with_park_event_grid"]["optimal_local_moves"] == min(old["window"], new["window"]), "grid with same available event not equivalent")
        else:
            check(not proposals, "unexpected alternative park")
            check(old["total"] == (98 if case == "no-pocket" else 108), "old negative case trace length")
            r["retained"] = "old" if case == "no-pocket" else "no replacement; capacity fixture only"
        ab = short["split/0/AB"]["total"]
        check(ab == (9 if case == "long-detour" else 11), f"short serial count mismatch {case}: {ab}")
        if case in ("positive", "no-pocket"):
            check(old["window"] == r["cut_geometry"]["positive_serial_lower_bound"], "full witness did not meet subclass lower bound")
        offers += four_slot_rows(case, old, proposals, short)
        if case == "over-capacity":
            rejects = []
            for at_home in (False, True):
                a = fixture(case, q_home=at_home)
                d = Dual(case, f"forced-q-{'is' if at_home else 'not'}-home", a, notes, sink)
                checkpoint(d, case)
                check(d.stack(QA) == [f"C{i}" for i in range(9, 13)] and len(d.stack(G)) == 5, "capacity witness IDs")
                sig = fingerprint(d.cells, d.done)
                d.step(Op(G, 0, "D"), "forced-capacity-probe", "capacity:9")
                check(sig == fingerprint(d.cells, d.done), "capacity test mutated")
                rejects.append({"q_is_B_home": at_home, "height_before_home": 9, "status": "refused", "same_state": True})
            r["rejects"] = rejects
    check(len(offers) == 4 * 5 * SLOTS, "offered slots total")
    parked = [x for x in offers if x["case"] == "positive" and x["arm"] == "grid-with-park" and x["status"] == "complete"]
    check(min(x["local_moves"] for x in parked) == 14, "adding the same event to old grid must agree")
    with (out / "arm_slots.csv").open("x", encoding="utf-8", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=list(offers[0]))
        writer.writeheader()
        writer.writerows(offers)
    return {"fixed_document_sha256": FIXED_DOCS, "candidate_slots": len(offers),
            "replay_log_rows": len(notes), "legal_transitions": sum(x["status"] == "legal" for x in notes),
            "rejected_transitions": sum(x["status"] == "refused" for x in notes),
            "cases": results, "status": "PASS-artificial-only"}


def main():
    arg = argparse.ArgumentParser()
    arg.add_argument("--output-dir", required=True, type=Path)
    opt = arg.parse_args()
    for name, expect in FIXED_DOCS.items():
        file = Path(__file__).resolve().parent / name
        check(hashlib.sha256(file.read_bytes()).hexdigest() == expect, f"frozen doc differs: {name}")
    out = opt.output_dir
    out.mkdir(exist_ok=False)
    with (out / "events.jsonl").open("x", encoding="utf-8") as fp:
        summary = run_fixed(out, fp)
    (out / "summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(summary["status"], "full=98/96", "forced-detour=78/80", "capacity=9x2 refused",
          f"slots={summary['candidate_slots']}", f"legal={summary['legal_transitions']}", f"rejected={summary['rejected_transitions']}")


if __name__ == "__main__":
    main()
