from common import comb, perms, product, lru_cache, data, ints, mat, subsets


def case(i, r, t):
    n = r.randint(4, 8)
    x = ints(r, n, 1, 10)
    if i == 71:
        w = r.randint(5, 19)
        a = mat(r, n, 2, 1, 9)
        return data([n, w], *a), max(
            sum(v for _, v in s)
            for j in range(n + 1)
            for s in comb(a, j)
            if sum(u for u, _ in s) <= w
        )
    if i == 72:
        a = [(u, u + r.randint(1, 5), r.randrange(1, 20)) for u in x]
        return data(n, *a), max(
            sum(a[j][2] for j in s)
            for s in subsets(n)
            if all(a[u][1] <= a[v][0] or a[v][1] <= a[u][0] for u, v in comb(s, 2))
        )
    if i == 73:
        d = ints(r, n, 1, n)
        return data(n, *zip(d, x)), max(
            sum(x[j] for j in s)
            for s in subsets(n)
            if all(u >= v for v, u in enumerate(sorted(d[j] for j in s), 1))
        )
    if i == 74:
        return data(n, x), min(
            max(v, sum(x) - v) for s in subsets(n) for v in [sum(x[j] for j in s)]
        )
    if i == 75:

        @lru_cache(None)
        def f(a):
            return min(
                (
                    sum(a[j : j + 2]) + f(a[:j] + (sum(a[j : j + 2]),) + a[j + 2 :])
                    for j in range(len(a) - 1)
                ),
                default=0,
            )

        return data(n, x), f(tuple(x))
    if i == 76:
        k = r.randint(1, 8)
        return data([n, k], x), min(
            sum(x[j] * p.count(j) ** 2 for j in range(n))
            for p in __import__("itertools").combinations_with_replacement(range(n), k)
        )
    if i == 77:
        k = r.randint(1, n)
        dp = {0: 0}
        for v in x:
            dp = {
                h: min(c + (h + 1 - u) * v for u, c in dp.items() if u <= h + 1)
                for h in range(k)
            }
        return data([n, k], x), min(dp.values())
    if i == 78:
        a = mat(r, n, 2, 1, 10)
        return data(n, *a), min(
            sum(sum(u[0] for u in s[: j + 1]) * v[1] for j, v in enumerate(s))
            for s in perms(a)
        )
    L = 7
    n = r.randint(1, 4)
    w = ints(r, n + 1, 0, 30)

    def score(s, stop):
        z = 0
        for v in product([0, 1], repeat=L):
            pos = 0
            for a, b in zip(s, v):
                pos = max(0, min(n, pos + b * (1 if a == "R" else -1)))
                if stop and pos == n:
                    break
            z += int(pos == n) if stop else w[pos]
        return z

    a = ["".join(r.choices("LR", k=L)) for _ in range(4)]
    if i == 79:
        return data([n, 4, L], *a), max(score(s, True) for s in a)
    s = a[0]
    return data([n, L], w, s), max(
        score(u, False)
        for j in range(L)
        for u in (s[:j] + "L" + s[j + 1 :], s[:j] + "R" + s[j + 1 :])
    )
