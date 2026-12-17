#!/usr/bin/env python3
"""Independent tiny oracle: table-product enumeration, no trajectory-search pruning."""
import argparse
import csv
import dataclasses as dc
import itertools
from pathlib import Path

STEP = dict(D=(1, 0), U=(-1, 0), R=(0, 1), L=(0, -1), S=(0, 0))
Coord = tuple[int, int]
Rule = tuple[int, int, str]


@dc.dataclass(eq=True)
class Program:
    C: int
    Q: int
    initial: tuple[int, ...]
    rules: dict[tuple[int, int], Rule]


@dc.dataclass
class Fixture:
    name: str
    h: int
    w: int
    allowance: int
    right: tuple[str, ...]
    down: tuple[str, ...]
    targets: tuple[Coord, ...]
    programs: dict[str, Program]

    def step(self, src: Coord, d: str) -> Coord:
        i, j = src
        dr, dj = STEP[d]
        r, c = i + dr, j + dj
        if not (0 <= r < self.h and 0 <= c < self.w) or d == "S":
            return src
        if r == i and self.right[i][min(c, j)] == "1":
            return src
        if c == j and self.down[min(i, r)][j] == "1":
            return src
        return r, c


@dc.dataclass(frozen=True)
class Event:
    t: int
    source: Coord
    destination: Coord
    color: int
    state: int
    write: int
    state_after: int
    d: str
    progress_before: int
    progress_after: int

    def key(self):
        return self.color, self.state

    def value(self):
        return self.write, self.state_after, self.d


def read_program(tokens, n):
    name = next(tokens)
    C, Q, n_rules = (int(next(tokens)) for _ in range(3))
    colors = tuple(int(next(tokens)) for _ in range(n))
    table = {}
    for _ in range(n_rules):
        c, q, write, state_after = (int(next(tokens)) for _ in range(4))
        key = (c, q)
        assert key not in table
        table[key] = write, state_after, next(tokens)
    return name, Program(C, Q, colors, table)


def fixture_data(path):
    tokens = iter(Path(path).read_text().split())
    result = {}
    for _ in range(int(next(tokens))):
        name = next(tokens)
        h, w, cap = (int(next(tokens)) for _ in range(3))
        right = tuple(next(tokens) for _ in range(h))
        down = tuple(next(tokens) for _ in range(h - 1))
        assert all(len(x) == w - 1 for x in right) and all(len(x) == w for x in down)
        targets = tuple((int(next(tokens)), int(next(tokens))) for _ in range(int(next(tokens))))
        assert len(set(targets)) == len(targets)
        programs = dict(read_program(tokens, h * w) for _ in range(int(next(tokens))))
        result[name] = Fixture(name, h, w, cap, right, down, targets, programs)
    assert next(tokens, None) is None
    return result


def simulate(g, s) -> tuple[Event, ...] | None:
    if s.C < 1 or s.Q < 1 or len(s.initial) != g.h * g.w:
        return None
    if any(not 0 <= c < s.C for c in s.initial):
        return None
    for (c, q), (a, r, d) in s.rules.items():
        if not (0 <= c < s.C and 0 <= a < s.C and 0 <= q < s.Q and 0 <= r < s.Q and d in STEP):
            return None
    tiles = {divmod(z, g.w): c for z, c in enumerate(s.initial)}
    p, q = g.targets[0], 0
    reached = 1
    trajectory = []
    for t in range(g.allowance):
        if reached == len(g.targets):
            break
        c = tiles[p]
        a = s.rules.get((c, q))
        if a is None:
            return None
        paint, next_state, direction = a
        new_p = g.step(p, direction)
        progress = reached + (new_p == g.targets[reached])
        trajectory.append(Event(t, p, new_p, c, q, paint, next_state, direction, reached, progress))
        tiles[p] = paint
        p, q, reached = new_p, next_state, progress
    return tuple(trajectory) if reached == len(g.targets) else None


def shortest(g):
    # Distances need not equal Manhattan; the wall fixture certifies the distinction.
    vertices = list(itertools.product(range(g.h), range(g.w)))
    dist = {(a, b): 0 if a == b else 1 if b in [g.step(a, d) for d in STEP] else 10**6
            for a in vertices for b in vertices}
    for k in vertices:
        for i in vertices:
            for j in vertices:
                dist[i, j] = min(dist[i, j], dist[i, k] + dist[k, j])
    legs = tuple(dist[a, b] for a, b in zip(g.targets, g.targets[1:]))
    return tuple(itertools.accumulate(legs, initial=0))


def events_live_ranges(trace):
    per_cell = {}
    for event in trace:
        per_cell.setdefault(event.source, []).append(event.t)
    prev, after = {}, {}
    for ts in per_cell.values():
        for i, t in enumerate(ts):
            prev[t] = ts[i - 1] if i > 0 else None
            after[t] = ts[i + 1] if i + 1 < len(ts) else None
    for t, prev_t in prev.items():
        if prev_t is not None:
            assert trace[prev_t].write == trace[t].color
    return prev, after


WINDOWS = frozenset({3, 4, 6})
ARM = {
    "joint": (WINDOWS, False, False, None),
    "fixed_route": (WINDOWS, True, False, None),
    "fixed_labels": (WINDOWS, False, True, None),
    "first_window_only": (frozenset({3, 4}), False, False, None),
    "forced_bridge_conflict": (WINDOWS, False, False, 2),
    "no_window": (frozenset(), False, False, None),
}


def initial_and_after(trace):
    return (trace[0].source, 0, trace[0].progress_before), tuple(
        (e.destination, e.state_after, e.progress_after) for e in trace)


def projected(trace):
    return tuple(dc.replace(e, state=0, state_after=0) for e in trace)


def judge(g, distances, original, old, candidate, edits, old_path, old_colors_states, forced):
    if candidate.C != original.C or candidate.Q != 1 or candidate.initial != original.initial:
        return False
    now = simulate(g, candidate)
    if now is None or len(now) != distances[-1] or len(old) != len(now):
        return False
    if (0, *(t + 1 for t, e in enumerate(now) if e.progress_before != e.progress_after)) != distances:
        return False
    old = projected(old)
    left, seen0 = initial_and_after(old)
    right, seen1 = initial_and_after(now)
    assert left == right
    for t in range(1, len(old) + 1):
        if (t == len(old) or ((t - 1 in edits) != (t in edits))) and seen0[t - 1] != seen1[t - 1]:
            return False
    for t, (x, y) in enumerate(zip(old, now)):
        if t not in edits and x != y:
            return False
        if old_path and (x.source, x.destination) != (y.source, y.destination):
            return False
        if old_colors_states and (x.color, x.state, x.write, x.state_after) != (
                y.color, y.state, y.write, y.state_after):
            return False
    return forced is None or now[4].write == forced


def independent_enumerate(g, distances, old, initial_events, controls):
    edits, *_ = controls
    frozen = {}
    for e in projected(initial_events):
        if e.t in edits:
            continue
        key, value = e.key(), e.value()
        if key in frozen and frozen[key] != value:
            return 0, []
        frozen[key] = value
    remaining = [c for c in range(old.C) if (c, 0) not in frozen]
    # Every undefined entry, S, or blocked command is enumerated; no pruning from the splice.
    pool = [None, *itertools.product(range(old.C), range(1), STEP)]
    candidates = []
    checked = 0
    for values in itertools.product(pool, repeat=len(remaining)):
        additions = {(c, 0): value for c, value in zip(remaining, values) if value is not None}
        curr = Program(old.C, 1, old.initial, {**frozen, **additions})
        checked += 1
        if judge(g, distances, old, initial_events, curr, *controls):
            candidates.append(curr)
    return checked, candidates


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("fixture")
    ap.add_argument("cpp_runs")
    ap.add_argument("cpp_programs")
    ap.add_argument("result_dir")
    args = ap.parse_args()
    gdict = fixture_data(args.fixture)
    g, wall = (gdict[k] for k in ("paper", "wall"))
    distances = shortest(g)
    old = g.programs["old"]
    paper = g.programs["paper_target"]
    before = simulate(g, old)
    good = simulate(g, paper)
    assert before is not None and good is not None
    assert distances == (0, 2, 3, 5, 7) and len(before) == len(good) == 7
    assert ''.join(e.d for e in before) == "DDURDLD"
    assert ''.join(e.d for e in good) == "DDUDRLD"
    assert before[0].destination == g.targets[2] and before[0].progress_after == 1
    assert simulate(dc.replace(g, allowance=6), paper) is None
    assert judge(g, distances, old, before, paper, *ARM["joint"])

    # Old and new link distinct visits to the same cell across the two windows.
    prev0, next0 = events_live_ranges(before)
    prev1, next1 = events_live_ranges(good)
    assert (next0[2], prev0[6], next1[2], prev1[4], next1[4], prev1[6]) == (6, 2, 4, 2, 6, 4)
    assert (good[2].write, good[4].color, good[4].write, good[6].color) == (2, 2, 0, 0)

    # Isolate same-trajectory exterior mismatches independently of the constrained budget check.
    altered_state = simulate(g, g.programs["alter_exterior_state"])
    assert altered_state is not None and [e.source for e in good] == [e.source for e in altered_state]
    assert all(a == b for a, b in zip(good, altered_state) if a.t not in WINDOWS and a.t != 5)
    assert altered_state[5] == dc.replace(good[5], state=1)
    alt_colors = list(paper.initial)
    alt_colors[2 * g.w + 1] = 4
    alt_color = Program(5, 1, tuple(alt_colors), {**paper.rules, (4, 0): (3, 0, "L")})
    altered_color = simulate(g, alt_color)
    assert altered_color is not None and altered_color[5] == dc.replace(good[5], color=4)
    assert all(a == b for a, b in zip(good, altered_color) if a.t != 5)
    assert dc.replace(good[5], t=4) != good[5]

    w3 = simulate(wall, wall.programs["shortest"])
    w4 = simulate(wall, wall.programs["blocked_then_moves"])
    assert shortest(wall) == (0, 3) and w3 is not None and w4 is not None
    assert len(w3) == 3 and len(w4) == 4
    assert w4[0].source == w4[0].destination and w4[0].d == "R"
    assert (w4[1].color, w4[1].state) == (1, 1)

    with open(args.cpp_runs, newline="") as f:
        rows = {r["arm"]: r for r in csv.DictReader(f, delimiter="\t")}
    expected = {**dict.fromkeys(ARM, "exhausted"), "joint": "found", "no_window": "pin_conflict",
                "cap0": "capped", "cap5": "capped", "cap7": "capped"}
    assert set(rows) == set(expected)
    tokens = iter(Path(args.cpp_programs).read_text().split())
    returned = dict(read_program(tokens, g.h * g.w) for _ in range(int(next(tokens))))
    assert set(returned) == set(expected) and next(tokens, None) is None

    out = Path(args.result_dir)
    with (out / "oracle.tsv").open("w", newline="") as fp:
        writer = csv.writer(fp, delimiter="\t", lineterminator="\n")
        writer.writerow(("arm", "cpp_status", "independent_tables", "independent_certificates", "output_replayed"))
        for name, status in expected.items():
            assert rows[name]["status"] == status
            assert rows[name]["new_rule"] == rows[name]["rollbacks"]
            if name in ARM:
                checked, found = independent_enumerate(g, distances, old, before, ARM[name])
                assert found == ([paper] if name == "joint" else [])
                assert returned[name] == (paper if found else old)
                writer.writerow((name, status, checked, len(found), "new" if found else "old"))
            else:
                assert int(rows[name]["nodes"]) == int(name[3:])
                if name in ("cap5", "cap7"):
                    assert int(rows[name]["rollbacks"]) >= 1
                assert returned[name] == old
                writer.writerow((name, status, "-", "-", "old"))
            actual = simulate(g, returned[name])
            assert actual == (good if name == "joint" else before)
            assert int(rows[name]["C"]) == returned[name].C and int(rows[name]["Q"]) == returned[name].Q
            assert int(rows[name]["steps"]) == len(actual)
    with (out / "trace.tsv").open("w", newline="") as fp:
        writer = csv.writer(fp, delimiter="\t", lineterminator="\n")
        writer.writerow(("program", "t", "pos", "color", "state", "paint", "state_after", "direction", "dest",
                         "targets_before", "targets_after", "previous_read", "next_read", "window"))
        for name, trace in (("old", before), ("new", good)):
            prev, nex = events_live_ranges(trace)
            for e in trace:
                writer.writerow((name, e.t, e.source, e.color, e.state, e.write, e.state_after, e.d, e.destination,
                                 e.progress_before, e.progress_after, prev[e.t], nex[e.t],
                                 1 if e.t in (3, 4) else 2 if e.t == 6 else 0))
    print("Independent trace, wall distance, exhaustion controls, retention, temporal reads/writes: OK")


if __name__ == "__main__":
    main()
