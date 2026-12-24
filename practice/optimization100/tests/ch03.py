from common import perms, product, deque, inf, data, pathcost, digraph


def case(i, r, t):
    n = r.randint(3, 8)
    R = range(n)
    e = digraph(r, n, 0.45 if t != 1 else 0.10, i == 26)
    if i == 26:
        e = sorted(set(e + [(a, a + 1) for a in range(n - 1)]))
    inp = data([n, len(e)], *e)
    if i in (27, 28):
        T = r.randint(5, 13)
        close = set()
        a = ["".join(r.choices("01111", k=n)) for _ in range(T + 1)]
        if i == 27 and not t:
            return data([3, 2], [0, 1], [1, 2], 4, "111", "101", "110", "111", "111"), 3
        if i == 28 and not t:
            return data([3, 2], [0, 1], [1, 2], [12, 2], [0, 1, 0, 4], [1, 2, 5, 7]), 9
        if i == 27:
            inp += data(T, *a)
        else:
            a = ["1" * n] * (T + 1)
            b = []
            for j in range(8 if e else 0):
                u, v = r.choice(e)
                l = r.randrange(T)
                h = r.randint(l, T - 1)
                b.append([u, v, l, h])
                close.update((u, v, s) for s in range(l, h + 1))
            inp += data([T, len(b)], *b)
        cur = {0} if a[0][0] == "1" else set()
        for h in range(T):
            cur |= {v for u, v in e if u in cur and (u, v, h) not in close}
            cur = {v for v in cur if a[h + 1][v] == "1"}
            if n - 1 in cur:
                return inp, h + 1
        return inp, -1
    if i == 29:
        h, w = r.randint(2, 6), r.randint(2, 6)
        a = [r.choices("...#K", k=w) for _ in range(h)]
        a[0][0] = a[-1][-1] = "."
        inp = data([h, w], *map("".join, a))
        q = deque([(0, 0, False, 0)])
        seen = set()
        while q:
            x, y, k, z = q.popleft()
            if (x, y, k) in seen:
                continue
            seen.add((x, y, k))
            if k and (x, y) == (h - 1, w - 1):
                return inp, z
            for u, v in [(x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)]:
                if 0 <= u < h and 0 <= v < w and a[u][v] != "#":
                    q.append((u, v, k or a[u][v] == "K", z + 1))
        return inp, -1
    d = [[0 if u == v else inf for v in R] for u in R]
    w = []
    for u, v in e:
        x = r.randint(-4 if i == 25 else 1, 12)
        w.append([u, v, x])
        d[u][v] = x if i in (22, 25, 26) else 1
        if i == 23:
            d[u][v] = 0
            d[v][u] = min(1, d[v][u])
        if i == 26:
            d[v][u] = x
    if i in (22, 25, 26):
        inp = data([n, len(w)], *w)
    for k, u, v in product(R, repeat=3):
        d[u][v] = min(d[u][v], d[u][k] + d[k][v])
    if i == 21:
        z = min(d[0][x] + d[x][0] for x in range(1, n))
    if i == 22:
        z = min((d[0][x] + c // 2 + d[y][-1] for x, y, c in w), default=inf)
    if i == 23:
        z = d[0][-1]
    if i == 24:
        a = r.sample(R, r.randint(1, n - 1))
        inp += data(len(a), a)
        z = max(min(d[u][v] for v in a) for u in R)
    if i == 25:
        return inp, -(10**9) if any(
            d[x][x] < 0 and d[0][x] + d[x][-1] < inf for x in R
        ) else min(d[0][-1], 10**9)
    if i == 26:
        z = min(map(sum, d))
    if i == 30:
        a = r.sample(range(1, n - 1), r.randint(1, n - 2))
        inp += data(len(a), a)
        z = min(pathcost([0, *p, n - 1], lambda x, y: d[x][y]) for p in perms(a))
    return inp, z if z < inf else -1
