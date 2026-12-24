"""二手の相互作用を、継ぎ目・客席・時間などの採点単位に分解する。"""

from pathlib import Path
import json
from collections import Counter
from bench import grader, ROOT, LETTERS


def parts(a, inp, x):
    head, *rows = [list(map(int, r.split())) for r in inp.strip().splitlines()]
    z = {}
    if a == "A":
        w, k = head

        def side(i, r):
            return rows[x[i] // 4][(r - x[i]) % 4]

        for i in range(w * w):
            for r, j in [(2, i + w), (1, i + 1)]:
                if j >= len(x) or r == 1 and j % w == 0:
                    continue
                d = abs(side(i, r) - side(j, r + 2))
                z[f"マス{i}と{j}の継ぎ目"] = {0: 16, 1: 4, 2: 1}.get(min(d, k - d), 0)
    if a == "B":
        for i, (w, *t) in enumerate(rows):
            z[f"来館者{i}"] = (
                w if len(set(x) & set(t[:6])) == len(set(x) & set(t[6:])) == 1 else 0
            )
    if a == "C":
        sizes, *row = rows
        f = [t[1] for t in row]
        for i in range(len(x), 0, -1):
            p = x[i - 1]
            f[p] += f[i]
            z[f"木{i}の費用を引く項"] = (
                -4 * abs(row[i][0] - row[p][0]) - 15 * max(0, f[i] - row[i][2]) ** 2
            )
    if a == "D":
        for i, t in enumerate(rows):
            hist = Counter((x[u] + d) % 24 for u, d in zip(t[::2], t[1::2]))
            z[f"客席{i}"] = sum(c * (c - 1) // 2 for c in hist.values())
    if a == "E":
        h = [0] * 22
        for v, (k, *q) in zip(x, rows):
            j = v // 2
            r = list(zip(q[:k], q[k:]))
            if v & 1:
                r.reverse()
            y = max(h[j + p] - u for p, (u, b) in enumerate(r))
            h[j : j + k] = [y + u + b for u, b in r]
        for i, v in enumerate(h):
            z[f"列{i}の最終高さによる項"] = -v * v
    if a == "F":
        p = {v: i for i, v in enumerate(x)}
        for i, (u, v, w, b) in enumerate(rows):
            z[f"注文{i}"] = b if (p[u] < p[v]) != (p[w] < p[v]) else 0
    if a == "G":
        h = [40] * 5
        for i, v in enumerate(x):
            h = [min(99, q * 7 // 8 + [20, 3, 0, 0, 3][j - v]) for j, q in enumerate(h)]
            z[f"{i + 1}時間目"] = sum(
                w * max(0, 15 - abs(h[u] - p) - abs(h[b] - q))
                for u, b, p, q, w in rows[i * 4 : i * 4 + 4]
            )
    if a == "H":
        chords = [sorted(t) for t in zip(x[::2], x[1::2])]
        for i, (u, v) in enumerate(chords):
            z[f"弦{i}"] = rows[u][v - u - 1]
            for j, (p, q) in enumerate(chords[:i]):
                z[f"弦{j}と{i}の交差による項"] = -56 * int((u < p < v) != (u < q < v))
    if a == "I":
        h = [v + 7 * (i in x) for i, (v, d, b) in enumerate(rows)]
        f = [
            u if i % 14 in (0, 13) or i < 14 or i >= 182 else 15
            for i, u in enumerate(h)
        ]
        while True:
            g = f[:]
            for i in range(14, 182):
                if i % 14 not in (0, 13):
                    f[i] = max(h[i], min(f[i - 1], f[i + 1], f[i - 14], f[i + 14]))
            if f == g:
                break
        for i, (_, d, b) in enumerate(rows):
            z[f"マス{i}"] = b if f[i] - h[i] in (d, d + 1) else 0
    if a == "J":
        v = list(range(32))
        z["スイッチ費用による項"] = -9 * sum(x)
        for i, t in enumerate(rows[:24]):
            for j, (p, q) in enumerate(zip(t[::2], t[1::2])):
                if x[16 * i + j]:
                    v[p], v[q] = v[q], v[p]
            if i % 4 == 3:
                for j, u in enumerate(v):
                    z[f"第{i + 1}段のレーン{j}"] = rows[24 + i // 4 * 32 + j][u]
    return z


def explain(a, inp, x, pr):
    vals = []
    m = grader(a)
    for edits in ([], pr["p"], pr["q"], pr["p"] + pr["q"]):
        u = x[:]
        for i, v in edits:
            u[i] = v
        v = parts(a, inp, u)
        assert sum(v.values()) == m.grade(inp, " ".join(map(str, u)))
        vals.append(v)
    h, p, q, t = vals
    effect = {k: t[k] - p[k] - q[k] + h[k] for k in h}
    u, v, w = pr["delta"]
    assert sum(effect.values()) == w - u - v
    key = max(h, key=effect.get)
    count = sum(v != 0 for v in effect.values())
    return f"別々の差を足すと {u + v:+,} 点。実際はそこから {w - u - v:+,} 点変わります。差が出る採点項目は {count} 個。たとえば{key}は、元が {h[key]} 点、①だけで {p[key]} 点、②だけで {q[key]} 点、両方で {t[key]} 点です。"


if __name__ == "__main__":
    for a in LETTERS:
        for d in sorted((ROOT / "data" / a).iterdir()):
            pr = json.loads((d / "probe.json").read_text())
            if "p" in pr:
                print(
                    a,
                    d.name,
                    explain(
                        a,
                        (d / "input.txt").read_text(),
                        list(map(int, (d / "1.txt").read_text().split())),
                        pr,
                    ),
                )
