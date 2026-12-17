#!/usr/bin/env python3
"""Fixed artificial Q20 Morton validation; no clocks, real input, or official tool."""
import argparse
from dataclasses import dataclass
from fractions import Fraction as F
from hashlib import sha256
from itertools import combinations
import json
from pathlib import Path
import subprocess

Q = 20
BOUND = 100_000
QMAX_D2 = 3 * (Q * BOUND) ** 2


@dataclass(frozen=True)
class Case:
    name: str
    reverse: bool
    colors: tuple
    targets: tuple


def artificial():
    a = []
    def add(name, colors, targets, reverse=False):
        a.append(Case(name, reverse, tuple(colors), tuple(targets)))

    z = (0, 0, 0)
    edge = (100000, 0, 0)
    add("pure_zero", (z, z, edge), (z, (1, 0, 0)))
    add("zero_not_first", (z, (10, 0, 0), (20, 0, 0)), ((10, 0, 0),), True)
    colors = (z, edge)
    targets = ((2500, 500, 0), (7500, 500, 0), (62500, 500, 0))
    add("cross_bin_ties", colors, targets)
    add("cross_bin_ties_reversed", colors, targets, True)
    add("extreme_repeated", (z,) * 6, ((BOUND, BOUND, BOUND), z), True)
    add("coplanar_duplicate", (z, edge, (0, BOUND, 0), (BOUND, BOUND, 0),
                               edge, z), ((25000, 25000, 1), (50000, 50000, 0),
                                          (99500, 99500, 99721), z), True)
    add("coincident_nonzero", ((70123, 900, 102),) * 4,
        ((70123, 900, 102), (1, BOUND, BOUND)), True)
    rng = 0xfafbc200ad345676
    def u(mod):
        nonlocal rng
        mask = (1 << 64) - 1
        rng = (rng + 0x9e3779b97f4a7c15) & mask
        v = rng
        v = ((v ^ (v >> 30)) * 0xbf58476d1ce4e5b9) & mask
        v = ((v ^ (v >> 27)) * 0x94d049bb133111eb) & mask
        return (v ^ (v >> 31)) % mod

    def pix():
        return tuple(u(BOUND+1) for _ in range(3))

    def fractional(p):
        i, j = u(len(p)), u(len(p))
        x = u(Q+1)
        return tuple((x*p[i][d]+(Q-x)*p[j][d])//Q for d in range(3))

    for k in range(1, 7):
        for kind in range(2):
            if kind:
                p = tuple((x*100, x*200, x*50) for x in (u(5) for _ in range(k)))
            else:
                p = tuple(pix() for _ in range(k))
            y = tuple(pix() for _ in range(6)) + tuple(fractional(p) for _ in range(4))
            add(f"small_{k}_{kind}", p, y, bool(kind))
    for k in (15, 17, 20):
        for kind in range(3):
            if kind == 0:
                p = tuple(pix() for _ in range(k))
            elif kind == 1:
                p = tuple((x*5000, x*2500, x*1000) for x in (u(9) for _ in range(k)))
            else:
                p = ((31234, 81011, 12987),) * k
            y = tuple(pix() for _ in range(24)) + tuple(fractional(p) for _ in range(24))
            add(f"large_{k}_{kind}", p, y, bool(kind))
    return a


def compare_wire(cases):
    s = [str(len(cases))]
    for c in cases:
        s.append(f"{c.name} {len(c.colors)} {len(c.targets)} {int(c.reverse)}")
        s.extend(" ".join(str(x) for x in p) for p in (*c.colors, *c.targets))
    return ("\n".join(s) + "\n").encode("ascii")


def weights(q, arity):
    if arity == 1:
        yield (q,)
    else:
        # All positive compositions, no line projection, bound, bins or code token.
        for first in range(1, q - arity + 2):
            for rest in weights(q - first, arity - 1):
                yield (first, *rest)


def exhaustive_bank(colors):
    bank = []
    for arity in (1, 2, 3):
        for ids in combinations(range(len(colors)), arity):
            for w in weights(Q, arity):
                point = tuple(sum(a*colors[k][d] for a, k in zip(w, ids)) for d in range(3))
                bank.append((ids, w, point))
    return sorted(bank)


def squared(point, goal):
    return sum((p-Q*y)**2 for p, y in zip(point, goal))


def exhaustive_nearest(bank, target):
    # bank sorted by literal Python tuple lexicography, unrelated to packed rank.
    ri = min(range(len(bank)), key=lambda j: (squared(bank[j][2], target), j))
    ids, weights_, point = bank[ri]
    return squared(point, target), ri, point, ids, weights_


def exact_compare(blob, cases):
    lines = iter(blob.decode("ascii").splitlines())
    checks = []
    nsmall = nbig = 0
    examples = {}
    for c in cases:
        h = next(lines).split()
        assert h[:2] == ["GROUP", c.name]
        (k, H, reverse, n, gen, bu, qu, start, done,
         setup, mix, line, cand, identities) = map(int, h[2:])
        assert (k, H, reverse) == (len(c.colors), len(c.targets), int(c.reverse))
        assert n == gen == k + k*(k-1)//2*19 + k*(k-1)*(k-2)//6*171
        assert min(bu, qu, setup, mix, cand) > 0 and start == done == H
        assert 0 <= identities <= H
        if k <= 6:
            bank = exhaustive_bank(c.colors)
            assert len(bank) == n
            nsmall += H
        else:
            bank = None
            nbig += H
        ties = []
        for i, y in enumerate(c.targets):
            h = next(lines).split()
            assert h[:3] == ["HIT", c.name, str(i)]
            score, rank, ordinal, x, y_, z, count, *pairs = map(int, h[3:])
            assert 0 <= rank < n and ordinal == (n-1-rank if reverse else rank)
            got = (score, rank, (x, y_, z), tuple(pairs[::2]), tuple(pairs[1::2]))
            assert 1 <= count <= 3 and len(pairs) == 2*count and score <= QMAX_D2
            if bank is not None:
                assert got == exhaustive_nearest(bank, y), (c.name, i, got)
            ties.append(got)
        if c.name in ("zero_not_first", "cross_bin_ties", "cross_bin_ties_reversed",
                      "extreme_repeated"):
            examples[c.name] = ties
        checks.append(dict(case=c.name, K=k, H=H, reverse=bool(reverse), points=n,
                           generated=gen, index_work=bu, search_work=qu, line_setup=setup,
                           line_mix=mix, line_ranges=line, line_candidates=cand,
                           proved_pure0=identities))
    assert next(lines, None) is None
    assert examples["zero_not_first"][0][3:] == ((0, 1, 2), (1, 18, 1))
    assert examples["zero_not_first"][0][0] == 0
    assert examples["cross_bin_ties"] == examples["cross_bin_ties_reversed"]
    assert examples["cross_bin_ties"][0][3:] == ((0,), (20,))
    assert examples["cross_bin_ties"][1][3:] == ((0, 1), (18, 2))
    assert examples["extreme_repeated"][0][0] == QMAX_D2
    return {"small_targets": nsmall, "large_line_targets": nbig,
            "groups": checks, "explicit_ties": examples}


def add_vectors(a, b):
    return tuple(x+y for x,y in zip(a,b))


def independent_liquid(raw, expected, target_count, cap):
    """Per-component exact rational volume/colour audit of tiny synthetic outputs."""
    N = 20
    rows = raw.decode("ascii").splitlines()
    assert 39 <= len(rows) <= 39+cap
    links = [set() for _ in range(N*N)]
    for r, row in enumerate(rows[:39]):
        cells = list(map(int, row.split()))
        assert len(cells) == (19 if r < 20 else 20)
        assert set(cells) <= {0, 1}
        for c, wall in enumerate(cells):
            a = (r if r < 20 else r-20)*20+c
            b = a+(1 if r < 20 else 20)
            if not wall:
                links[a].add(b)
                links[b].add(a)

    def flood(s):
        reached, stack = {s}, [s]
        while stack:
            for v in links[stack.pop()]:
                if v not in reached:
                    reached.add(v)
                    stack.append(v)
        return frozenset(reached)

    K = len(expected[0])
    zero = (F(0),)*K
    group, volume = {}, {}
    def setgroup(cells, amount):
        volume[cells] = amount
        for v in cells:
            group[v] = cells
    for v in range(N*N):
        if v not in group:
            setgroup(flood(v), zero)

    def cell(r,c):
        assert 0 <= r < 20 and 0 <= c < 20
        return r*20+c

    pours = [0]*K
    delivered = []
    for row in rows[39:]:
        a, r, c, *tail = map(int,row.split())
        v = cell(r,c)
        g = group[v]
        if a == 1:
            k, = tail
            assert 0 <= k < K and sum(volume[g])+1 <= len(g), "unexpected overflow"
            delta = tuple(F(int(j == k)) for j in range(K))
            volume[g] = add_vectors(volume[g],delta)
            pours[k] += 1
        elif a == 2:
            assert not tail
            t = sum(volume[g])
            assert t >= 1
            take = tuple(x/t for x in volume[g])
            delivered.append(take)
            volume[g] = tuple(x-y for x,y in zip(volume[g],take))
        else:
            assert a == 4
            rr, cc = tail
            assert abs(r-rr)+abs(c-cc) == 1
            u = cell(rr,cc)
            if u in links[v]:
                assert group[u] == g
                links[v].remove(u)
                links[u].remove(v)
                left = flood(v)
                if u not in left:
                    right = g-left
                    old = volume.pop(g)
                    setgroup(left,tuple(value*F(len(left),len(g)) for value in old))
                    setgroup(right,tuple(value*F(len(right),len(g)) for value in old))
            else:
                links[v].add(u)
                links[u].add(v)
                h = group[u]
                if h != g:
                    setgroup(h|g,add_vectors(volume.pop(h),volume.pop(g)))
    assert len(delivered) == target_count and delivered == expected
    for j, poured in enumerate(pours):
        assert F(poured) == sum(x[j] for x in delivered)+sum(x[j] for x in volume.values())
    return sum(pours), len(rows)-39


def exact_safety(blob):
    lines = iter(blob.splitlines(keepends=True))
    colors = ((0,0,0),(100000,0,0),(0,100000,0),(0,0,100000))
    targets = ((50000,35000,0),(30000,50000,0),(65000,0,25000),
               (5000,45000,0),(0,0,100000),(50000,30000,0))
    m = len(targets)
    names = ("start", "bank", "scatter", "replace", "query_partial", "query_end",
             "draw_start", "draw_partial", "buffered", "hard_cap", "ok")
    expected_reason = (["stopped-build"]*4 + ["stopped-query"]*2 + ["stopped-draw"]*2 +
                       ["stopped-publish", "operation_cap", "complete"])
    expected_count = (0, 0, 0, 0, 2, m-1, m, m, m, m, m)
    expected_draw = (0, 0, 0, 0, 0, 0, 0, 2, m, None, m)
    bank = exhaustive_bank(colors)
    pure = []
    mixed = []
    for t in targets:
        i = min(range(len(colors)), key=lambda j: squared(tuple(Q*x for x in colors[j]),t))
        pure.append(tuple(F(int(i==j)) for j in range(len(colors))))
        _, _, _, ids, w = exhaustive_nearest(bank,t)
        mass = dict(zip(ids,w))
        mixed.append(tuple(F(mass.get(j,0),Q) for j in range(len(colors))))
    evidence, old = [], None
    for i, name in enumerate(names):
        a = next(lines).decode("ascii").split()
        assert a[:3] == ["BOARD", name, expected_reason[i]]
        H,V,O,generated,complete,drawn,cap_O = map(int,a[3:])
        assert H==m and complete==expected_count[i]
        assert expected_draw[i] is None or drawn==expected_draw[i]
        if name == "bank":
            assert generated == 256
        if name == "hard_cap":
            assert cap_O == 2*m and 0 <= drawn < m
        else:
            assert cap_O == -1
        data = b"".join(next(lines) for _ in range(39+O))
        assert next(lines) == ("END " + name + "\n").encode()
        take = mixed if name=="ok" else pure
        assert independent_liquid(data,take,H,2*m if name=="hard_cap" else 1000) == (V,O)
        if name != "ok":
            if old is None:
                old = data
            assert data == old
        else:
            assert data != old and O > 2*m
        evidence.append(dict(case=name, reason=a[2], H=H, V=V, O=O, build_points=generated,
                             complete_queries=complete, drawn=drawn, cap_O=cap_O,
                             sha256=sha256(data).hexdigest()))
    assert next(lines, None) is None
    return evidence


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("binary", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    exe = args.binary.resolve()
    out = args.out
    out.mkdir()
    cases = artificial()
    source = compare_wire(cases)
    (out/"artificial-compare.txt").write_bytes(source)
    p = subprocess.run([exe, "--compare"], input=source, stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    (out/"compare.out").write_bytes(p.stdout)
    (out/"compare.err").write_bytes(p.stderr)
    p.check_returncode()
    compare = exact_compare(p.stdout,cases)
    p = subprocess.run([exe, "--safety"], stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    (out/"safety.out").write_bytes(p.stdout)
    (out/"safety.err").write_bytes(p.stderr)
    p.check_returncode()
    proof = exact_safety(p.stdout)
    summary = {"fixture_sha256":sha256(source).hexdigest(), "counter_kind":"fixed work, not wall time",
               "exact":compare, "safety":proof}
    (out/"summary.json").write_text(json.dumps(summary,indent=2,sort_keys=True)+"\n",encoding="utf-8")
    print(f"groups={len(cases)} small_exact={compare['small_targets']} "
          f"large_line={compare['large_line_targets']} synthetic_boards={len(proof)}")


if __name__ == "__main__":
    main()
