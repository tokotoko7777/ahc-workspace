#!/usr/bin/env python3
"""Synthetic exact-active-set audit of support34_distance.cpp; no real cases."""
from collections import Counter
from fractions import Fraction as F
from itertools import combinations, zip_longest
import argparse
import hashlib
import json
import math
import random
import subprocess
import sys

A = (0, 0, 0)
U = (100000, 0, 0)
V = (0, 100000, 0)
W = (0, 0, 100000)
S = 10**8


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def gram_inverse(basis):
    d = len(basis)
    aug = [[F(dot(basis[i], basis[j])) for j in range(d)] +
           [F(i == j) for j in range(d)] for i in range(d)]
    for col in range(d):
        pivot = next((i for i in range(col, d) if aug[i][col]), None)
        if pivot is None:
            return None
        aug[pivot], aug[col] = aug[col], aug[pivot]
        v = aug[col][col]
        aug[col] = [x/v for x in aug[col]]
        for i in range(d):
            if i != col and aug[i][col]:
                v = aug[i][col]
                aug[i] = [x-v*y for x, y in zip(aug[i], aug[col])]
    return tuple(tuple(r[d:]) for r in aug)


class FullActiveSet:
    """Enumerate independent supports 1..4, solve rational systems, no hull cuts."""

    def __init__(self, palette):
        self.k = len(palette)
        self.projections = []
        self.dim = 0
        for size in range(1, min(4, self.k)+1):
            for ids in combinations(range(self.k), size):
                a = palette[ids[0]]
                basis = tuple(sub(palette[j], a) for j in ids[1:])
                inv = gram_inverse(basis)
                if inv is not None:
                    self.projections.append((ids, a, basis, inv))
                    self.dim = max(self.dim, size-1)

    def query(self, y):
        d3 = d4 = None
        used = 0
        full_positive = False
        for ids, a, basis, inv in self.projections:
            z = sub(y, a)
            rhs = tuple(dot(u, z) for u in basis)
            tail = tuple(dot(row, rhs) for row in inv)
            weights = (1-sum(tail),) + tail
            if min(weights) < 0:
                continue
            proj = tuple(sum(w*u[j] for w, u in zip(tail, basis)) for j in range(3))
            residual = sub(z, proj)
            dist = F(dot(residual, residual))
            if len(ids) <= 3 and (d3 is None or dist < d3):
                d3 = dist
            if d4 is None or dist < d4:
                d4 = dist
            if dist == 0:
                for i, w in zip(ids, weights):
                    if w > 0:
                        used |= 1 << i
                full_positive |= len(ids) == self.dim+1 and all(w > 0 for w in weights)
        assert d4 is not None and d3 is not None and 0 <= d4 <= d3
        # At a relative interior point, each palette point can appear with
        # positive weight in some representation of y. Reduce the support
        # while not decreasing that chosen coefficient to find an independent
        # support of size <= 4. Average those separate witnesses for the converse.
        # One full-dimensional simplex with all-positive weights is not needed.
        where = "O" if d4 else ("I" if used == (1 << self.k)-1 else "B")
        return where, d3, d4, full_positive


def analytic_fixtures():
    octa = [(20000, 50000, 50000), (80000, 50000, 50000),
            (50000, 20000, 50000), (50000, 80000, 50000),
            (50000, 50000, 20000), (50000, 50000, 80000)]
    cube = [(x, y, z) for x in (10000, 90000) for y in (10000, 90000)
            for z in (10000, 90000)]
    thin = [A, (99999, 100000, 0), (99998, 99999, 0)]
    return [
        ("tetra", [A, U, V, W],
         [(25000, 25000, 25000), (45000, 45000, 45000),
          (33333, 33333, 33334), (50000, 50000, 0),
          (60000, 60000, 0), A, (25000, 10000, 0)], S),
        ("tetrainside3", [A, U, V, W, (50000, 50000, 50000), A],
         [(25000, 25000, 25000), (50000, 50000, 50000), (25001, 24001, 20001)], S),
        ("planaroutside", [A, U, V, V],
         [(80000, 80000, 0), (10000, 10000, 10000), (10000, 10000, 0),
          (50000, 50000, 0), (0, 50000, 0), A], S),
        ("collinear", [A, (50000, 50000, 0), (100000, 100000, 0), A],
         [(25000, 25000, 0), (100000, 100000, 0), (100000, 0, 0), A,
          (25000, 25000, 1)], S),
        ("collapsed", [A]*6, [A, (1, 0, 0), (100000, 100000, 100000)], S),
        ("octacenter", octa+[octa[1]], [(50000, 50000, 50000), octa[0],
          (50000, 65000, 65000), (50000, 95000, 65000)], S),
        ("cubefacets", cube+[cube[0]], [(50000, 50000, 50000),
          (90000, 54321, 12345), (100000, 54321, 12345),
          (90000, 90000, 90000), (90000, 10000, 80000)], S),
        ("thinplanar", thin, [(99999, 99999, 0), thin[2], thin[1], (3, 4, 1)], S),
        ("thin3", thin+[(0, 0, 1)], [(99999, 99999, 0), (25000, 25000, 0),
          (3, 4, 1), (1, 2, 2), thin[2], (0, 0, 1)], S),
        ("half4", [A], [(4, 0, 0)], 1),
        ("half5", [A], [(5, 0, 0)], 1),
        ("half15", [A], [(15, 0, 0)], 1),
        ("sumfirst", [A], [(4, 0, 0), (4, 0, 0)], 1),
        ("openjustbelow", [A], [(99994, 447, 0)], 1),
        ("openjustabove", [A], [(99995, 1, 0)], 1),
        ("uncertainlow", [A], [(1, 1, 0)]*3, 1),
        ("uncertainprecise", [A], [(1, 1, 0)]*3, S),
        ("bigsum", [A], [(100000, 100000, 100000)]*1000, 10**12),
    ]


def augmented_cases():
    rng = random.Random(0x345048)
    cases = analytic_fixtures()

    def affine(base, a, b, u, v):
        return tuple(x+a*y+b*z for x, y, z in zip(base, u, v))

    for i in range(12):
        base = tuple(rng.randrange(32000, 68000) for j in range(3))
        u = (rng.randrange(100, 301), rng.randrange(-300, 1), rng.randrange(30, 91))
        v = (rng.randrange(1, 90), rng.randrange(100, 301), rng.randrange(111, 311))
        # The 2D carrier is not z-parallel: u_x*v_y-u_y*v_x>0.
        off = (base[0], base[1], base[2]+1)
        scale = (1, 23, 10**5, S, 10**12)[i % 5]
        rank0 = [base]*(1+i % 7)
        rank1 = [affine(base, a, 0, u, v) for a in (4, -6, 0, 3, 4)]
        rank2 = [affine(base, a, b, u, v) for a, b in
                 ((-3, -4), (5, -4), (5, 3), (-3, 3), (4, 1), (5, 3))]
        rank3 = [tuple(rng.randrange(100001) for j in range(3)) for _ in range(4+i % 4)]
        rank3.append(rank3[-1])
        t3 = [rank3[0], tuple((a+b)//2 for a, b in zip(rank3[0], rank3[1])),
              tuple(sum(r[j] for r in rank3)//len(rank3) for j in range(3)),
              A, (100000, 100000, 100000)]
        cases.extend([
            (f"rank0_{i}", rank0, [base, off], scale),
            (f"rank1_{i}", rank1, [base, rank1[1], off, affine(base, 5, 0, u, v)], scale),
            (f"rank2_{i}", rank2, [base, rank2[1], off, affine(base, 6, 0, u, v)], scale),
            (f"rank3_{i}", rank3, t3, scale),
        ])
    # K=20 on the full coordinate range. Distinct large determinants and
    # exact supporting faces, not just palettes with duplicate points.
    pal = [(rng.randrange(100001), rng.randrange(100001), rng.randrange(100001))
           for _ in range(20)]
    cases.append(("k20", pal, [(20000, 30000, 40000),
        (40000, 50000, 60000), (98000, 10000, 98000), pal[1]], S))
    return cases


def wire(cases):
    out = [f"SUPPORT34_SYNTHETIC_V1 {len(cases)}"]
    for name, palette, targets, scale in cases:
        out.append(f"{name} {len(palette)} {len(targets)} {scale}")
        out.extend(" ".join(map(str, q)) for q in palette+targets)
    return ("\n".join(out)+"\n").encode("ascii")


def floor(x):
    return x.numerator//x.denominator


def ceil(x):
    return -floor(-x)


def band(values, L):
    lows = []
    highs = []
    for g in values:
        a = g*L*L
        root = math.isqrt(floor(a))
        assert root*root <= a < (root+1)*(root+1)
        lows.append(root)
        highs.append(root+(a != root*root))
    slo, shi = sum(lows), sum(highs)
    a = F(slo, 10*L)+F(1, 2)
    b = F(shi, 10*L)+F(1, 2)
    upper_open = slo != shi
    return (floor(a), ceil(b)-1 if upper_open else floor(b), slo, shi, int(upper_open))


def require_known(rows, bands):
    def row(name, i, where, d3, d4):
        assert rows[name, i][:3] == (where, F(d3), F(d4)), (name, i, rows[name, i])

    row("tetra", 0, "I", F(25000**2, 3), 0)
    row("tetra", 1, "O", F(35000**2, 3), F(35000**2, 3))
    row("tetra", 2, "B", 0, 0)
    row("tetra", 3, "B", 0, 0)
    row("tetra", 4, "O", 200000000, 200000000)
    row("tetrainside3", 0, "I", 0, 0)
    row("planaroutside", 0, "O", F(60000**2, 2), F(60000**2, 2))
    row("planaroutside", 1, "O", 10000**2, 10000**2)
    row("planaroutside", 2, "I", 0, 0)
    row("planaroutside", 3, "B", 0, 0)
    row("collinear", 0, "I", 0, 0)
    row("collinear", 1, "B", 0, 0)
    row("collinear", 2, "O", F(100000**2, 2), F(100000**2, 2))
    row("collapsed", 0, "I", 0, 0)
    row("octacenter", 0, "I", 0, 0)
    assert not rows["octacenter", 0][3], "center has no all-positive tetra witness"
    row("cubefacets", 1, "B", 0, 0)
    row("cubefacets", 2, "O", 10000**2, 10000**2)
    for name, expected in [
        ("half4", (0, 0)), ("half5", (1, 1)), ("half15", (2, 2)),
        ("sumfirst", (1, 1)), ("openjustbelow", (9999, 9999)),
        ("openjustabove", (10000, 10000)), ("uncertainlow", (0, 1)),
        ("uncertainprecise", (0, 0)), ("bigsum", (17320508, 17320508)),
    ]:
        assert all(b[:2] == expected for b in bands[name]), (name, bands[name])
    assert bands["bigsum"][0][2] > 2**64-1


def oracle_stream(cases):
    lines, rows, bands = [], {}, {}
    stats = Counter()
    dims = Counter()
    for name, palette, targets, scale in cases:
        model = FullActiveSet(palette)
        dims[model.dim] += 1
        found = Counter()
        d3, d4 = [], []
        for i, y in enumerate(targets):
            w, a, b, full_positive = rows[name, i] = model.query(y)
            if model.dim < 3 or w != "I":
                assert a == b, (name, i, w, a, b)
            lines.append(f"R {name} {i} {w} {a.numerator} {a.denominator} "
                         f"{b.numerator} {b.denominator}")
            d3.append(a)
            d4.append(b)
            found[w] += 1
            found["needs-four"] += int(a > 0 and b == 0)
        a, b = bands[name] = tuple(band(seq, scale) for seq in (d3, d4))
        for coarse, seq in ((a, d3), (b, d4)):
            fine = band(seq, scale*10**12)
            assert coarse[0] <= fine[0] <= fine[1] <= coarse[1]
            stats["wide-rounded-bands"] += int(coarse[0] != coarse[1])
        lines.append(" ".join(map(str, ("C", name, model.dim, len(targets), found["I"],
            found["B"], found["O"], found["needs-four"], *a, *b))))
        stats.update(found)
        stats["targets"] += len(targets)
        stats["projection-templates"] += len(model.projections)
    require_known(rows, bands)
    return ("\n".join(lines)+"\n").encode("ascii"), dict(stats), dict(dims)



def arithmetic_corpus():
    w = 1 << 64
    top = 1 << 128
    m = top-1
    rng = random.Random(0x04812834)
    values = (0, 1, 2, w-2, w-1, w, w+1, (1 << 127)-1,
              1 << 127, (1 << 127)+1, m-2, m-1, m)
    tests = [("M", a, b) for a in values for b in values]
    tests.extend(("M", rng.getrandbits(128), rng.getrandbits(128)) for _ in range(96))
    divs = [
        (0, 0, 0), (0, 0, 1), (0, 0, m), (0, m, 1), (0, m, m),
        (1, 0, 1), (1, 0, 2), (m, m, m), (m, m, 0),
        (m-1, 1, m), (m-1, m, m), (m-2, m, m),
        (1, 100, 7), (2, 0, 1), (3, 0, 2),
    ]
    for d in (1, 2, w-1, w, w+1, (1 << 127)-1, 1 << 127, (1 << 127)+1, m):
        for q in (0, 1, 2, w-1, w, w+1, m-1, m):
            for remainder in sorted({0, d//2, d-1}):
                x = q*d+remainder
                divs.append((x//top, x%top, d))
        divs.append((d, 0, d))  # very first out-of-range quotient
        if d>1:
            divs.append((d-1, m, d))  # exactly max quotient, d-1 remainder
    for _ in range(192):
        divs.append(tuple(rng.getrandbits(128) for i in range(3)))
    tests.extend(("D", *x) for x in divs)
    comparisons = [(0, 1, 0, m), (0, 1, 1, m), (1, m, 0, 1),
        (m, m, 1, 1), (m-1, m, m-2, m-1), (m-2, m-1, m-1, m),
        (m, m, m, m), (2, 0, 4, 1), (2, 1, 4, 0),
        (1 << 103, 1 << 69, 1 << 104, 1 << 70)]
    for _ in range(96):
        a, b = rng.getrandbits(96), rng.getrandbits(96) or 1
        c, d = rng.getrandbits(24), rng.getrandbits(24) or 1
        comparisons.extend([(a*c, b*c, a*d, b*d), (a*c, b*c, a*d+1, b*d)])
    comparisons.extend(tuple(rng.getrandbits(128) for i in range(4)) for _ in range(96))
    tests.extend(("C", *x) for x in comparisons)
    roots = set(values)
    roots.add(m)
    for i in (0, 1, 2, 3, 17, (1 << 32)-1, 1 << 32, (1 << 32)+1, w-2, w-1):
        roots.update(x for x in (i*i-1, i*i, i*i+1) if 0<=x<=m)
    roots.update(rng.getrandbits(128) for _ in range(96))
    tests.extend(("R", v) for v in sorted(roots))
    lines = [f"SUPPORT34_ARITH_V1 {len(tests)}"]
    want, counts = [], Counter()
    for op, *xs in tests:
        assert all(0<=i<=m for i in xs)
        lines.append(" ".join(map(str, (op, *xs))))
        counts[op] += 1
        if op=="M":
            hi, lo = divmod(xs[0]*xs[1], top)
            want.append(f"M {hi} {lo}")
        elif op=="D":
            hi, lo, d = xs
            if d:
                q = (hi*top+lo)//d
            else:
                q = top
            if q<top:
                want.append(f"D {q}")
            else:
                counts["D_rejected"] += 1
                want.append("D REJECT_DIVISION_DOMAIN")
        elif op=="C":
            a, b, c, d = xs
            if b and d:
                z = F(a,b)-F(c,d)
                want.append(f"C {int(z>0)-int(z<0)}")
            else:
                counts["C_rejected"] += 1
                want.append("C REJECT_DENOMINATOR")
        elif op=="R":
            want.append(f"R {math.isqrt(xs[0])}")
        else:
            raise ValueError(op)
    return ("\n".join(lines)+"\n").encode(), ("\n".join(want)+"\n").encode(), dict(counts)


def audit_native(binary, inp, expected, timeout, label):
    run = subprocess.run([binary], input=inp, capture_output=True,
                         timeout=timeout, check=True)
    if run.stderr:
        raise ValueError((label, "unexpected stderr", run.stderr))
    if expected != run.stdout:
        for line, (want, have) in enumerate(zip_longest(
                expected.splitlines(), run.stdout.splitlines()), 1):
            if want != have:
                raise ValueError((label, "native/oracle exact mismatch", line, want, have))
        raise ValueError((label, "native/oracle newline mismatch", repr(run.stdout[-80:])))
    return sha(run.stdout)


def audit_rejections(binary, timeout):
    rejected = 0
    fixtures = [
        b"",
        b"SUPPORT34_SYNTHETIC_V1 1\ncase 1 1 1\n0 0 0\n100001 0 0\n",
        b"SUPPORT34_SYNTHETIC_V1 1\ncase 1 1 1\n-1 0 0\n0 0 0\n",
        b"SUPPORT34_SYNTHETIC_V1 1\ncase 1 1 1000000000001\n0 0 0\n0 0 0\n",
        b"SUPPORT34_SYNTHETIC_V1 1\ncase 1 1 1\n0 0 0\n0 0\n",
        b"SUPPORT34_SYNTHETIC_V1 1\ncase 1 1 1\n0 0 0\n0 0 0\nextra\n",
        b"SUPPORT34_SYNTHETIC_V1 2\ncase 1 1 1\n0 0 0\n0 0 0\ncase 1 1 1\n0 0 0\n0 0 0\n",
        b"SUPPORT34_ARITH_V1 1\nR 340282366920938463463374607431768211456\n",
        b"SUPPORT34_ARITH_V1 1\nR -1\n",
        b"SUPPORT34_ARITH_V1 1\nU 1\n",
    ]
    for inp in fixtures:
        run = subprocess.run([binary], input=inp, capture_output=True, timeout=timeout)
        if run.returncode != 2 or not run.stderr.startswith(b"support34:"):
            raise ValueError(("invalid fixture accepted", inp, run.returncode, run.stderr))
        rejected += 1
    return rejected


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--native")
    mode.add_argument("--oracle-only", action="store_true")
    mode.add_argument("--emit-fixtures", action="store_true")
    parser.add_argument("--native-timeout", type=int, default=15)
    args = parser.parse_args()
    cases = augmented_cases()
    inp = wire(cases)
    if args.emit_fixtures:
        sys.stdout.buffer.write(inp)
        return
    expected, stats, dims = oracle_stream(cases)
    arith_inp, arith_want, arith_counts = arithmetic_corpus()
    summary = {"mode": "native+oracle" if args.native else "oracle-only",
               "cases": len(cases), "stats": stats, "dimensions": dims,
               "fixtures_sha256": sha(inp), "oracle_sha256": sha(expected),
               "arith_fixtures_sha256": sha(arith_inp), "arith_oracle_sha256": sha(arith_want),
               "arith_counts": arith_counts}
    if args.native:
        summary["native_sha256"] = audit_native(
            args.native, inp, expected, args.native_timeout, "geometry")
        summary["arith_native_sha256"] = audit_native(
            args.native, arith_inp, arith_want, args.native_timeout, "arithmetic")
        summary["parser_rejections"] = audit_rejections(args.native, args.native_timeout)
    print(json.dumps(summary, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
