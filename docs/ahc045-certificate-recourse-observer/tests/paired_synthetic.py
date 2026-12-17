#!/usr/bin/env python3
"""Future synthetic regression only; not a bench, not an official dialogue/source reader."""
import argparse
import json
from itertools import combinations
from math import isqrt
from pathlib import Path
import subprocess
from tempfile import TemporaryFile


CASES = (
    ("triples", (3,) * 266 + (2,), 4, 570, 0),
    ("four_city", (4,) * 200, 5, 540, 1),
    ("no_small", (50,) * 16, 7, 530, 2),
)


def artificial(case):
    _, sizes, L, w, pattern = case
    n = sum(sizes)
    assert n == 800
    coords = []
    rows = [f"{n} {len(sizes)} 400 {L} {w}", " ".join(map(str, sizes))]
    for i in range(n):
        col, row = (i % 40), (i // 40)
        x = 400 + 225 * col + ((23 * i + 13 * pattern) % 29)
        y = 420 + 460 * row + ((31 * i + 17 * pattern) % 73)
        coords.append((x, y))
        dx = 10 + ((17 * i + 5 * pattern) % (w - 19))
        dy = 10 + ((19 * i + 7 * pattern) % (w - 19))
        rows.append(f"{max(0, x-dx)} {min(10000, x-dx+w)} {max(0, y-dy)} {min(10000, y-dy+w)}")
    return ("\n".join(rows) + "\n").encode("ascii"), coords


def query_tree(q, xy):
    edges = []
    for i, j in combinations(sorted(q), 2):
        dx = xy[i][0] - xy[j][0]
        dy = xy[i][1] - xy[j][1]
        edges.append((isqrt(dx*dx + dy*dy), i, j))
    component = {u: u for u in q}
    out = []
    for _, x, y in sorted(edges):
        a, b = component[x], component[y]
        if a == b:
            continue
        out.append((x, y))
        for z in component:
            if component[z] == b:
                component[z] = a
        if len(out) == len(q) - 1:
            break
    assert len(out) == len(q) - 1
    return sorted(out)


def check_forest(lines, sizes):
    used = set()
    pos = 0
    for size in sizes:
        g = list(map(int, lines[pos].split()))
        pos += 1
        assert len(g) == len(set(g)) == size and not (set(g) & used)
        used.update(g)
        comp = {u: u for u in g}
        for _ in range(size - 1):
            a, b = map(int, lines[pos].split())
            pos += 1
            c, d = comp[a], comp[b]
            assert c != d
            for v in comp:
                if comp[v] == d:
                    comp[v] = c
        assert len(set(comp.values())) == 1
    assert used == set(range(sum(sizes))) and pos == len(lines)


def collect(binary, case):
    _, sizes, L, _, _ = case
    inp, xy = artificial(case)
    with TemporaryFile() as err:
        p = subprocess.Popen([str(binary.resolve())], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=err)
        try:
            p.stdin.write(inp)
            p.stdin.flush()
            raw = bytearray()
            count = 0
            while True:
                line = p.stdout.readline()
                assert line, "EOF before final forest"
                raw.extend(line)
                if line.strip() == b"!":
                    break
                marker, l, *q = line.split()
                q = list(map(int, q))
                assert marker == b"?" and 2 <= int(l) == len(q) <= L and len(set(q)) == len(q)
                assert min(q) >= 0 and max(q) < len(xy)
                count += 1
                assert count <= 400
                reply = query_tree(q, xy)
                p.stdin.write("".join(f"{u} {v}\n" for u, v in reply).encode("ascii"))
                p.stdin.flush()
            p.stdin.close()
            tail=[]
            for _ in range(len(xy)):
                line=p.stdout.readline()
                assert line, "truncated forest"
                tail.append(line)
                raw.extend(line)
            assert not p.stdout.read(1), "extra stdout after final forest"
            assert p.wait()==0
            check_forest(tail,sizes)
            err.seek(0)
            return bytes(raw), err.read()
        finally:
            if p.poll() is None:
                p.kill()
                p.wait()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--reference", type=Path, required=True)
    p.add_argument("--observer", type=Path, required=True)
    p.add_argument("--approved-artificial-regression", action="store_true", required=True)
    a = p.parse_args()
    prefix=b"AHC045OBS "
    exercised_pair=False
    for c in CASES:
        old, old_err=collect(a.reference,c)
        new, new_err=collect(a.observer,c)
        assert old==new, f"{c[0]}: entire query+answer stdout disagrees"
        assert prefix not in old_err
        telemetry=[l[len(prefix):] for l in new_err.splitlines() if l.startswith(prefix)]
        assert len(telemetry)==1, c[0]
        s=json.loads(telemetry[0])
        assert s["version"]==1 and s["status"] in {"no_fixed_pair","ok_observation_only"}, (c[0],s)
        if c[0]=="no_small":
            assert s["status"]=="no_fixed_pair", (c[0],s)
        exercised_pair |= s["status"]=="ok_observation_only"
        assert b"".join(l for l in new_err.splitlines(keepends=True) if not l.startswith(prefix)) == old_err
        print(c[0],"byte-identical synthetic stdout",s["status"])
    assert exercised_pair, "advisor seam coverage must include a fixed pair"


if __name__ == "__main__":
    main()
