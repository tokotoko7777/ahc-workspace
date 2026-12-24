from common import accumulate, data, ints, mat, man, digraph, valid


def case(i, r, t):
    n = 40 if t == 11 else r.choice([6, 8, 10])
    R = range(n)
    k = r.randint(2, 4)
    x0 = list(R)

    def judge(inp, score, init, legal, mini=True):
        base = score(init)

        def checkit(a):
            v, *x = a
            valid(legal(x))
            valid(v == score(x))
            return v

        checkit.baseline = base
        checkit.minimize = mini
        return inp, checkit

    def labels(x):
        return len(x) == n and min(x) >= 0 and max(x) < k

    def perm(x):
        return sorted(x) == x0

    if i <= 84:
        e = [
            (u, v, r.randint(1, 20)) for u, v in (digraph(r, n, 0.45, True) or [(0, 1)])
        ]
        m = len(e)
        same = lambda x: sum(c for u, v, c in e if x[u] == x[v])
        cut = lambda x: sum(c for u, v, c in e if x[u] != x[v])
        inp = data([n, m], *e)
        if i == 81:
            return judge(
                inp,
                cut,
                [0] * (n // 2) + [1] * (n // 2),
                lambda x: sorted(x) == [0] * (n // 2) + [1] * (n // 2),
            )
        if i == 82:
            return judge(
                inp, cut, [0] * n, lambda x: len(x) == n and set(x) <= {0, 1}, False
            )
        if i == 83:
            return judge(
                inp, lambda x: sum(c * abs(x[u] - x[v]) for u, v, c in e), x0, perm
            )
        p = mat(r, n, k, 0, 20)
        return judge(
            data([n, m, k], *p, *e),
            lambda x: same(x) + sum(p[j][x[j]] for j in R),
            [j % k for j in R],
            labels,
        )
    if i == 85:
        p = mat(r, n, 2, 0, 100)
        return judge(
            data([n, k], *p),
            lambda x: sum(min(man(v, p[j]) for j in x) for v in p),
            list(range(k)),
            lambda x: len(x) == len(set(x)) == k and set(x) <= set(R),
        )
    if i == 86:
        m = n + 3
        w = ints(r, m, 1, 40)
        c = ints(r, n, 10, 55)
        a = [[int(r.random() < 0.3) for j in range(m)] for _ in R]

        def score(x):
            return sum(
                w[j] for j in range(m) if any(row[j] and b for row, b in zip(a, x))
            ) - sum(b * v for b, v in zip(x, c))

        return judge(
            data([n, m], w, *[(v, "".join(map(str, row))) for v, row in zip(c, a)]),
            score,
            [0] * n,
            lambda x: len(x) == n and set(x) <= {0, 1},
            False,
        )
    if i == 87:
        w = ints(r, n, 1, 60)
        return judge(
            data([n, k], w),
            lambda x: max(sum(w[j] for j in R if x[j] == c) for c in range(k)),
            [j % k for j in R],
            labels,
        )
    if i == 88:
        jobs = list(zip(ints(r, n, 1, 12), ints(r, n, 1, n * 7), ints(r, n, 1, 5)))

        def cost(x):
            return sum(
                max(0, sum(jobs[u][0] for u in x[: j + 1]) - jobs[v][1]) * jobs[v][2]
                for j, v in enumerate(x)
            )

        return judge(data(n, *jobs), cost, x0, perm)
    if i == 89:
        w = ints(r, n, -40, 40)
        return judge(
            data(n, w), lambda x: max(map(abs, accumulate(w[j] for j in x))), x0, perm
        )
    k = 2 if n % 4 else 4
    p = mat(r, n, 2, 0, 50)

    def dist(x):
        return sum(
            min(sum(abs(p[j][d] - c) for j in R if x[j] == z) for c in range(51))
            for z in range(k)
            for d in range(2)
        )

    init = [j % k for j in R]
    return judge(data([n, k], *p), dist, init, lambda x: sorted(x) == sorted(init))
