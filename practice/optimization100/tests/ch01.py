from common import (
    comb,
    perms,
    pairwise,
    inf,
    lru_cache,
    data,
    ints,
    mat,
    pathcost,
    man,
    digraph,
    valid,
    order,
)


def case(i, r, t):
    n = r.randint(3, 7)
    if i == 1:
        pts = (
            [(0, 0), (4, 0), (4, 3), (0, 3), (2, 1)]
            if t == 0
            else mat(r, {8: 500, 9: 17, 10: 16, 11: 260}.get(t, n), 2, 0, 99)
        )
        n = len(pts)
        d = lambda x, y: man(pts[x], pts[y])

        def judge(out):
            v, *p = out
            valid(len(p) == n + 1 and p[0] == p[-1] == 0)
            order(p[:-1], n)
            valid(v == pathcost(p, d))
            if n <= 9:
                valid(v == min(pathcost([0, *q, 0], d) for q in perms(range(1, n))))
            elif n <= 16:
                D = [[d(i, j) for j in range(n)] for i in range(n)]

                @lru_cache(None)
                def f(i, s):
                    if not s:
                        return D[i][0]
                    return min(
                        D[i][j] + f(j, s ^ (1 << j)) for j in range(1, n) if s >> j & 1
                    )

                valid(v == f(0, (1 << n) - 2))

            return v

        if n > 16:
            a = list(range(n)) + [0]
            for j in range(1, n):
                u = min(range(j, n), key=lambda b: d(a[j - 1], a[b]))
                a[j], a[u] = a[u], a[j]
            judge.baseline = pathcost(a, d)
        return data(n, *pts), judge
    a = ints(r, n)
    if i in (2, 3):
        p, q = ints(r, 2)
        opts = [a[:k] + [p] + a[k:] for k in range(1, n)]
        if i == 3:
            opts = [
                b[:h] + [q] + b[h:]
                for k, b in enumerate(opts, 1)
                for h in range(k + 1, n + 1)
            ]
        length = lambda b: pathcost(b, lambda x, y: abs(x - y))
        return data([n, p] + ([q] if i == 3 else []), a), min(
            map(length, opts)
        ) - length(a)
    w = mat(r, n, n)
    length = lambda a: pathcost(a, lambda i, j: w[i][j])
    if i in (4, 6, 9):
        l, h = 0, n - 1
        req = []
        x = list(range(n))
        if i == 4:
            req = (
                [(3, 1), (2, 1)]
                if t == 0
                else digraph(r, n, 0.05 if t % 2 == 0 else 0.23)
            )
        if i == 9:
            l, h = sorted(r.sample(range(n), 2)) if t else (0, n - 1)
        if i == 6:
            poss = []
            for j in range(1, n - 1):
                for k in range(1, n - 1):
                    b = x.copy()
                    b.insert(k, b.pop(j))
                    poss.append(b)
        else:
            poss = [x[: l + 1] + list(p) + x[h:] for p in perms(x[l + 1 : h])]
        ans = min(
            (length(b) for b in poss if all(b.index(u) < b.index(v) for u, v in req)),
            default=-1,
        )
        return (
            data((n, len(req)), *w, *req)
            if i == 4
            else data(n, *w, [l, h] if i == 9 else [])
        ), ans
    if i == 5:
        m = r.randint(1, 4)
        b = ints(r, m)
        res = inf
        for s in comb(range(n + m), n):
            A, B = iter(a), iter(b)
            res = min(
                res,
                pathcost(
                    [0] + [next(A if j in s else B) for j in range(n + m)] + [0],
                    lambda x, y: abs(x - y),
                ),
            )
        return data([n, m], a, b), res
    if i == 7:
        p = mat(r, n, 2)
        k = r.randint(1, n - 1)
        return data([n, k], *p), min(
            pathcost(p[: j + 1] + p[j + k :], man) for j in range(n - k)
        )
    if i == 8:
        k = r.randint(1, n)
        a = ints(r, n, 1, 12)
        return data([n, k], a), min(
            max(sum(a[u:v]) for u, v in pairwise([0, *s, n]))
            for s in comb(range(1, n), k - 1)
        )
    n = min(n, 6)
    a = mat(r, n, 4)
    b = r.randint(10, 56)
    d = lambda x, y: man(x[:2], y[:2])
    best = 0
    for k in range(1, n + 1):
        for s in perms(a, k):
            if sum(x[2] for x in s) + pathcost([(0, 0), *s, (0, 0)], d) <= b:
                best = max(best, sum(x[3] for x in s))
    return data([n, b], *a), best
