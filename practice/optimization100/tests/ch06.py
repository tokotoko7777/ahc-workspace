from common import (
    comb,
    perms,
    product,
    pairwise,
    gcd,
    operator,
    functools,
    data,
    ints,
    subsets,
)


def case(i, r, t):
    n = r.randint(4, 10)
    a = ints(r, n, 1, 10)
    R = range(n)
    if i == 51:
        return data(n, a), n - max(
            len(s) for s in subsets(n) if all(a[u] < a[v] for u, v in pairwise(s))
        )
    if i == 52:
        x = r.sample(R, n)
        y = r.sample(R, n)
        v = 0
        z = x.copy()
        for j, u in enumerate(y):
            v += z.index(u)
            z.remove(u)
        return data(n, x, y), v
    word = lambda n: "".join(r.choices("abc", k=n))
    if i == 53:
        w = r.sample(["".join(a) for a in product("ab", repeat=3)], r.randint(2, 6))

        def score(s):
            a = s[0]
            for v in s[1:]:
                a += v[max(j for j in range(4) if a.endswith(v[:j])) :]
            return len(a)

        return data([len(w), 3], *w), min(map(score, perms(w)))
    s = word(n) if t else "abcabcabc"
    n = len(s)
    if i == 54:
        return data(s), min(k for k in range(1, n + 1) if s[:k] * (n // k) == s)
    if i == 55:
        return data(s), min(k for k in range(n + 1) if s[k:] == s[k:][::-1])
    if i == 56:
        return data(s), max(k for k in range(n + 1) if s[:k] in s[k:])
    if i == 57:
        w = [(word(r.randint(1, 3)), r.randint(1, 9)) for _ in range(7)]

        def f(j):
            return (
                0
                if j == n
                else max(
                    [f(j + 1)] + [c + f(j + len(u)) for u, c in w if s.startswith(u, j)]
                )
            )

        return data(s, len(w), *w), f(0)
    if i == 58:
        x = r.randrange(32)
        return data(len(a), x, a), max(
            functools.reduce(operator.xor, (a[j] for j in z), x)
            for z in subsets(len(a))
        )
    if i == 59:
        a = [min(v, len(a)) for v in a]
        c = ints(r, len(a), -8, 9)

        def f(j):
            return c[j] + min(
                (f(k) for k in range(j + 1, min(len(a), j + 1 + a[j]))), default=0
            )

        return data(len(a), *zip(a, c)), f(0)
    return data(len(a), a), max(
        [0] + [v - u for u, v in comb(range(len(a) + 1), 2) if gcd(*a[u:v]) > 1]
    )
