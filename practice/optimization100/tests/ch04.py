from common import comb, product, inf, data, ints, mat, digraph, mask


def components(nodes, e):
    s = [{u} for u in nodes]
    for u, v in e:
        a = next(k for k in s if u in k)
        b = next(k for k in s if v in k)
        if a != b:
            a.update(b)
            s.remove(b)
    return len(s)


def case(i, r, t):
    n = r.randint(2, 6)
    R = range(n)
    tree = [(r.randrange(j), j) for j in range(1, n)]
    e = tree + digraph(r, n, 0.21, True)[:3]
    a = ints(r, n, 1, 8)
    if i <= 32:
        w = [(x, y, r.randint(1, 12)) for x, y in e]
        if i == 31:
            n = min(n, 5)
            w = [z for z in w if z[1] < n]
            lines = data([n, len(w)], a[:n], *w)
            w += [(u, n, a[u]) for u in range(n)]
            return lines, min(
                sum(z for x, y, z in p)
                for p in comb(w, n)
                if components(range(n + 1), [(x, y) for x, y, z in p]) == 1
            )
        k = r.randint(1, n)
        return data([n, len(w)], *w, k), next(
            h
            for h in range(13)
            if components(R, [(u, v) for u, v, c in w if c <= h]) <= k
        )
    if i in (33, 34):
        w = [(u, v, r.randint(1, 10) if i == 34 else 1) for u, v in tree]
        d = [[0 if x == y else inf for y in R] for x in R]
        for x, y, c in w:
            d[x][y] = d[y][x] = c
        for z, x, y in product(R, repeat=3):
            d[x][y] = min(d[x][y], d[x][z] + d[z][y])
        if i == 34:
            return data(n, *w), 2 * sum(c for u, v, c in w) - max(map(max, d))
        q = mat(r, 5, 3, 0, n - 1)
        return data(n, *tree, len(q), *q), sum(
            min(sum(d[u][v] for v in row) for u in R) for row in q
        )
    if i == 35:
        return data([n, len(e)], *e, a), max(
            a[u]
            for u in R
            if components(set(R) - {u}, [k for k in e if u not in k]) == 1
        )
    if i == 36:
        q = [
            [r.randrange(len(e)), *r.sample(R, 2), r.randint(-5, 20)] for j in range(10)
        ]
        return data([n, len(e)], *e, len(q), *q), max(
            [0]
            + [
                c
                for z, u, v, c in q
                if components(R, e[:z] + e[z + 1 :] + [(u, v)]) == 1
            ]
        )
    e = digraph(r, n, 0.35, i == 37 and t % 2 == 0)
    inp = data([n, len(e)], a, *e)
    if i == 37:

        def visit(u, path):
            return (
                inf
                if u in path
                else a[u] + max([0] + [visit(y, path + [u]) for x, y in e if x == u])
            )

        z = max(visit(u, []) for u in R)
        return inp, z if z < inf else -1
    if i == 38:
        seen = set()
        q = [(u, 1 << u) for u in R]
        while q:
            u, s = q.pop()
            if (u, s) in seen:
                continue
            seen.add((u, s))
            q.extend((v, s | 1 << v) for x, v in e if x == u)
        return inp, max(sum(a[x] for x in mask(n, s)) for u, s in seen)
    if i == 39:
        w = [(u, v, a[v] - a[u]) for u, v in e]
        if t % 3 == 2:
            w.extend([(0, 1, 1), (0, 1, 2)])
        g = [[] for _ in R]
        for u, v, d in w:
            g[u].append((v, d))
            g[v].append((u, -d))
        inp = data([n, len(w)], *w)
        ans = 0
        for a in R:
            p = {a: 0}
            q = [a]
            while q:
                u = q.pop()
                for v, d in g[u]:
                    if v in p and p[v] != p[u] + d:
                        return inp, -1
                    if v not in p:
                        p[v] = p[u] + d
                        q.append(v)
            ans = max(ans, max(p.values()) - min(p.values()))
        return inp, ans
    a = ints(r, n, 0, n - 1)
    best = 0
    for u in R:
        s = set()
        while u not in s:
            s.add(u)
            u = a[u]
        best = max(best, len(s))
    return data(n, a), best
