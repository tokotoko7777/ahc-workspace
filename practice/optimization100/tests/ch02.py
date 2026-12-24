from common import (
    comb,
    perms,
    product,
    lru_cache,
    data,
    ints,
    mat,
    digraph,
    subsets,
    valid,
    order,
)


def matching(a, n, m):
    @lru_cache(None)
    def f(i, used):
        if i == n:
            return 0
        return max(
            [f(i + 1, used)]
            + [
                1 + f(i + 1, used | 1 << j)
                for j in range(m)
                if (i, j) in a and not used >> j & 1
            ]
        )

    return f(0, 0)


def case(i, r, t):
    n = r.randint(2, 6)
    m = r.randint(1, 5)
    R = range(n)
    if i in (11, 12, 16):
        a = [[29, 13, 34], [53, 34, 30], [20, 24, 14]] if not t else mat(r, n, n)
        n = len(a)
        R = range(n)
        bans = [(*r.sample(R, 2), r.randrange(n), r.randrange(n)) for _ in range(t)]
        bans = [(x, y, u, v) for x, u, y, v in bans]
        z = min(
            (
                (max if i == 12 else sum)(a[j][p[j]] for j in R)
                for p in perms(R)
                if i != 16 or all(p[x] != y or p[u] != v for x, y, u, v in bans)
            ),
            default=-1,
        )
        if i == 16:
            return data(n, *a, len(bans), *bans), z

        def verify(out):
            score, *p = out
            order(p, n)
            valid(score == z == sum(a[j][p[j]] for j in R))
            return z

        return data(n, *a), verify if i == 11 else z
    if i == 13:
        a = [(x, y) for x in R for y in range(m) if r.random() < 0.35]
        return data([n, m, len(a)], *a), n - matching(a, n, m)
    if i == 14:
        cap = ints(r, m, 0, min(n, 3))
        a = mat(r, n, m)
        return data([n, m], cap, *a), min(
            (
                sum(a[j][p[j]] for j in R)
                for p in product(range(m), repeat=n)
                if all(p.count(j) <= cap[j] for j in range(m))
            ),
            default=-1,
        )
    if i == 15:
        edges = digraph(r, n)
        a = ints(r, n, -12, 12)
        return data([n, len(edges)], a, *edges), max(
            sum(a[j] for j in s)
            for s in subsets(n)
            if all(x not in s or y in s for x, y in edges)
        )
    if i == 17:
        a = [(s, s + r.randint(1, 5), r.randint(1, 6)) for s in ints(r, n)]
        arcs = [
            (x, y) for x in R for y in R if a[x][1] + abs(a[x][2] - a[y][2]) <= a[y][0]
        ]
        return data(n, *a), n - matching(arcs, n, n)
    if i == 18:
        a = mat(r, n, m, -9, 9)
        return data([n, m], *a), max(
            sum(a[x][y] for x, y in zip(s, p))
            for s in subsets(n)
            if len(s) <= m
            for p in perms(range(m), len(s))
        )
    if i == 19:
        a = mat(r, n, 2, 0, 30)
        return data(n, *a), max(
            min(abs(p[u] - p[v]) for u, v in comb(R, 2)) for p in product(*a)
        )
    e = [(u, v, r.randint(1, 8)) for u, v in digraph(r, n, 0.42)]
    return data([n, len(e)], *e), min(
        sum(c for u, v, c in e if u in s and v not in s)
        for s in subsets(n)
        if 0 in s and n - 1 not in s
    )
