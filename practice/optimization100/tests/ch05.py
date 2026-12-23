from common import comb, product, data, ints, mat


def case(i, r, t):
    h, w = r.randint(2, 6), r.randint(2, 6)
    y, x = r.randrange(h), r.randrange(w)

    def cells(u, v, b, d):
        return set(product(range(u, b), range(v, d)))

    def rect():
        a, b = sorted(r.sample(range(h + 1), 2))
        c, d = sorted(r.sample(range(w + 1), 2))
        return a, c, b, d

    def windows(a, b):
        return [
            cells(j, k, j + a, k + b)
            for j in range(h - a + 1)
            for k in range(w - b + 1)
        ]

    grid = mat(r, h, w, -9 if i == 41 else 0, 9)
    val = lambda s: sum(grid[u][v] for u, v in s)
    if i == 41:
        return data([h, w, y + 1, x + 1], *grid), max(map(val, windows(y + 1, x + 1)))
    if i == 42:
        b = r.randint(0, 44)
        return data([h, w, b], *grid), max(
            k for k in range(min(h, w) + 1) if min(map(val, windows(k, k))) <= b
        )
    a = [rect() for _ in range(6)]
    if i == 43:
        return data([h, w, len(a)], *a), max(
            len(set().union(*(cells(*q) for j, q in enumerate(a) if j != k)))
            for k in range(len(a))
        )
    if i == 44:
        a = [q for q in a if (y, x) not in cells(*q)]
        bad = set().union(*(cells(*q) for q in a))
        return data([w, h, x, y, len(a)], *[(v, u, d, b) for u, v, b, d in a]), max(
            len(s)
            for p in range(1, h + 1)
            for q in range(1, w + 1)
            for s in windows(p, q)
            if (y, x) in s and not s & bad
        )
    if i == 45:
        if t == 11:
            w = 64
            h = 2
            y = 0
        a = [r.choices("...#H", k=w) for _ in range(h)]
        a[y][x] = "H"
        k = r.randrange(6)
        best = 0
        for u, v in cells(0, 0, h, w):
            if a[u][v] != "H":
                continue
            s = {(u, v)}
            for _ in range(k):
                s |= {
                    (b, c)
                    for p, q in s
                    for b, c in [(p + 1, q), (p - 1, q), (p, q + 1), (p, q - 1)]
                    if 0 <= b < h and 0 <= c < w and a[b][c] != "#"
                }
            best = max(best, len(s))
        return data([h, w, k], *map("".join, a)), best
    n = r.randint(4, 12)
    k = r.randint(1, n)
    a = ints(r, n)
    q = [[*sorted(r.sample(range(n + 1), 2)), r.randint(1, 7)] for _ in range(4)]
    if i == 46:
        taken = set().union(*(set(range(l, b)) for l, b, z in q))
        return data([n, len(q)], *[p[:2] for p in q]), max(
            b - l
            for l in range(n + 1)
            for b in range(l, n + 1)
            if taken.isdisjoint(range(l, b))
        )
    if i == 47:
        return data([n, k], a), min(max(a[j : j + k]) for j in range(n - k + 1))
    if i == 48:
        return data([n, len(q)], *q), min(
            max(
                sum(z for l, b, z in q[:j] + q[j + 1 :] if l <= v < b) for v in range(n)
            )
            for j in range(len(q))
        )
    if i == 49:
        b = r.randint(1, 90)
        return data([n, b], a), min(
            (v - u for u, v in comb(range(n + 1), 2) if sum(a[u:v]) >= b), default=-1
        )
    upd = [(r.randrange(n), r.randint(0, 7)) for _ in range(5)]
    inp = data([n, 5], a, *upd)
    ans = 0
    for j, z in upd:
        a[j] = z
        ans += min(abs(sum(a[:k]) - sum(a[k:])) for k in range(n + 1))
    return inp, ans
