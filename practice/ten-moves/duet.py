"""D は2人を同時に動かすときの共通客席だけを補正し、相互作用の珍しい例を探す。"""

from collections import Counter, defaultdict
from itertools import combinations
import sys, json
from pathlib import Path
from bench import grader

D = grader("D")


def find(s, x):
    (n, m, k, h), *rows = D.read(s)
    hist = [[0] * k for _ in x]
    shared = defaultdict(Counter)
    for row in rows:
        group = sorted(zip(row[::2], row[1::2]))
        for (a, u), (b, v) in combinations(group, 2):
            dist = (v - u) % k
            shared[a, b][dist] += 1
            hist[a][(x[b] + dist) % k] += 1
            hist[b][(x[a] - dist) % k] += 1
    moves = [
        sorted(
            [
                (w - row[x[i]], t)
                for t, w in enumerate(row)
                if t != x[i] and w < row[x[i]]
            ],
            reverse=True,
        )
        for i, row in enumerate(hist)
    ]
    for (a, b), cnt in shared.items():
        old = cnt[(x[a] - x[b]) % k]
        up = old + max(cnt.values())
        for da, u in moves[a]:
            if da + up <= 1:
                break
            for db, v in moves[b]:
                if da + db + up <= 0:
                    break
                gain = (
                    da
                    + db
                    + old
                    + cnt[(u - v) % k]
                    - cnt[(x[a] - v) % k]
                    - cnt[(u - x[b]) % k]
                )
                if gain > 0:
                    return dict(p=[[a, u]], q=[[b, v]], delta=[da, db, gain])


def patch(d):
    inp = (d / "input.txt").read_text()
    ans = (d / "1.txt").read_text()
    a = list(map(int, ans.split()))
    z = D.grade(inp, ans)
    r = find(inp, a)
    if not r:
        return False
    for moves, gain in zip([r["p"], r["q"], r["p"] + r["q"]], r["delta"]):
        b = a[:]
        for i, v in moves:
            b[i] = v
        assert D.grade(inp, " ".join(map(str, b))) == z + gain
    f = d / "probe.json"
    data = json.loads(f.read_text())
    data.update(r)
    f.write_text(json.dumps(data) + "\n")
    print(d.name, r)
    return True


if __name__ == "__main__":
    for d in sorted(
        (Path(sys.argv[1] if len(sys.argv) > 1 else "reproduction") / "D").iterdir()
    ):
        patch(d)
