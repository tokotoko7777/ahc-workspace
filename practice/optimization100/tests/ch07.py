from common import comb, product, inf, lru_cache, data, ints, mat, man, valid


def case(i, r, t):
    n = r.randint(4, 9)
    p = mat(r, n, 2, -6, 6)
    k = r.randint(2, n - 1)
    if t == 1:
        p = [[j, j] for j in range(n)]
    if i == 61:
        return data(n, *p), max(
            sum((x - y) ** 2 for x, y in zip(a, b)) for a, b in comb(p, 2)
        )
    if i == 62:
        return data(n, *p), max(
            abs(x * (v - b) + u * (b - y) + a * (y - v))
            for (x, y), (u, v), (a, b) in comb(p, 3)
        )
    if i == 63:
        w = [(*row, r.randint(1, 9)) for row in mat(r, 9, 4, -4, 4)]

        def hit(x, y, a, b, c, d):
            det = x * (d - b) - y * (c - a)
            if det:
                return all(
                    0 <= h * det <= det * det for h in (a * d - b * c, a * y - b * x)
                )
            return (
                x * b == y * a
                and all(
                    max(min(u, v), min(0, l)) <= min(max(u, v), max(0, l))
                    for u, v, l in ((a, c, x), (b, d, y))
                )
                and (x or y or a * d == b * c)
            )

        return data([n, len(w)], *p, *w), min(
            sum(z for a, b, c, d, z in w if hit(x, y, a, b, c, d)) for x, y in p
        )
    if i == 64:
        a = [
            (r.randint(-5, 0), r.randint(-5, 0), r.randint(1, 5), r.randint(1, 5))
            for _ in p
        ]
        return data(n, *a), max(
            sum(
                all(l <= x < h and b <= y < u for l, b, h, u in a[:j] + a[j + 1 :])
                for x, y in product(range(-5, 5), repeat=2)
            )
            for j in range(n)
        )
    if i == 65:
        x = r.sample(range(40), n)
        return data([n, k], x), max(
            min(abs(u - v) for u, v in comb(s, 2)) for s in comb(x, k)
        )
    if i == 66:
        x = ints(r, n, 0, 20)
        return data(n, x), sum(
            min(sum(abs(y - v) for y in x[:j]) for v in range(21))
            for j in range(1, n + 1)
        )
    if i == 67:
        R = 6 if t % 3 != 1 else 2

        @lru_cache(None)
        def f(s):
            if not s:
                return 0
            return min(
                (
                    1
                    + f(
                        tuple(j for j in s if (p[j][0] - u) ** 2 + p[j][1] ** 2 > R * R)
                    )
                    for u in range(-6, 9)
                    if (p[s[0]][0] - u) ** 2 + p[s[0]][1] ** 2 <= R * R
                ),
                default=inf,
            )

        a = f(tuple(range(n)))
        return data([n, R], *p), a if a < inf else -1
    if i == 68:
        m = 4
        w = mat(r, m, 3)
        return data([n, m, k], *p, *w), min(
            c + sum(man((x, y), v) for v in s) for x, y, c in w for s in comb(p, k)
        )
    if i == 69:

        def score(s):
            return max(min(man(x, p[j]) for j in s) for x in p)

        best = min(score(s) for s in comb(range(n), k))

        def validate(a):
            v, *s = a
            valid(
                len(set(s)) == len(s) == k
                and min(s) >= 0
                and max(s) < n
                and best <= v == score(s)
            )
            return v

        validate.opt = best
        return data([n, k], *p), validate
    m = 10
    w = ints(r, m, 1, 20)
    a = mat(r, n, m, 0, 1)
    k = min(k, 3)
    return data([n, m, k], w, *("".join(map(str, row)) for row in a)), max(
        sum(w[j] for j in range(m) if any(row[j] for row in s)) for s in comb(a, k)
    )
