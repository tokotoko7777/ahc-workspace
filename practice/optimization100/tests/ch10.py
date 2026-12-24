from common import (
    comb,
    perms,
    accumulate,
    deque,
    lru_cache,
    data,
    ints,
    mat,
    pathcost,
    man,
    valid,
    order,
)


def case(i, r, t):
    large = t == 11
    T = 40 if large else r.randint(4, 6)

    def judge(inp, options, mini=False):
        # options(history) gives legal next actions and total values after each move.
        sign = -1 if mini else 1

        def score(x):
            u = []
            for d in x:
                moves = dict(options(u))
                valid(d in moves)
                v = moves[d]
                u.append(d)
            return v

        hist = []
        for _ in range(T):
            a, b = max(options(hist), key=lambda item: sign * item[1])
            hist.append(a)
        base = score(hist)

        def brute(h):
            return max(
                (sign * v if len(h) + 1 == T else brute(h + [d])) for d, v in options(h)
            )

        opt = sign * brute([]) if not large else None

        def checkit(a):
            v, *x = a
            valid(len(x) == T and score(x) == v)
            if opt is not None:
                valid(v * sign <= opt * sign)
            if i == 91:

                @lru_cache(None)
                def f(l, h):
                    if l >= h:
                        return 0
                    m = mult[T - h + l]
                    return max(
                        cards[l] * m + f(l + 1, h), cards[h - 1] * m + f(l, h - 1)
                    )

                valid(v == f(0, T))
            return v

        checkit.baseline = base
        checkit.opt = opt
        return inp, checkit

    if i == 91:
        cards = ints(r, T, -5, 12)
        mult = ints(r, T, -4, 6)

        def options(h):
            a = deque(cards)
            v = 0
            for j, d in enumerate(h):
                v += mult[j] * (a.pop() if d else a.popleft())
            return [(d, v + a[-d] * mult[len(h)]) for d in (0, 1)]

        return judge(data(T, cards, mult), options)
    if i == 92:
        n = 30 if large else 5
        k = 12 if large else 2
        w = mat(r, T, n)

        def options(h):
            p = v = 0
            b = k
            for j, d in enumerate(h):
                p += d
                v += w[j][p]
                b = min(k, b + (1 if d == 0 else -1))
            return [
                (d, v + w[len(h)][p + d])
                for d in (-1, 0, 1)
                if 0 <= p + d < n and abs(d) <= b
            ]

        return judge(data([n, k, T], *w), options)
    if i == 93:
        n = 7 if large else 3
        w = mat(r, n, n)
        delta = [(0, 0), (-1, 0), (0, 1), (1, 0), (0, -1)]

        def options(h):
            out = []
            for d in range(5):
                x = y = 0
                seen = {(0, 0)}
                for a in h + [d]:
                    u, v = delta[a]
                    x += u
                    y += v
                    seen.add((x, y))
                if 0 <= x < n and 0 <= y < n:
                    out.append((d, sum(w[a][b] for a, b in seen) - w[0][0]))
            return out

        return judge(data([n, n, T], *w), options)
    if i == 94:
        a = mat(r, T, 2, 1, 8)

        def options(h):
            v = sum(
                (-a[j][1] if d else a[j][0] * (1 + sum(h[:j]))) for j, d in enumerate(h)
            )
            p, c = a[len(h)]
            return [(0, v + p * (1 + sum(h)))] + ([(1, v - c)] if v >= c else [])

        return judge(data(T, *a), options)
    if i == 95:
        if large:
            T = 18
        w = mat(r, T, T, -6, 18)
        first = ints(r, T, 1, 5)

        def options(h):
            return [
                (j, first[(h + [j])[0]] + pathcost(h + [j], lambda u, v: w[u][v]))
                for j in range(T)
                if j not in h
            ]

        return judge(data(T, first, *w), options)
    if i == 96:
        n = 10 if large else 4
        w = ints(r, T, 1, n)
        b = ints(r, T, 1, 7)

        def options(h):
            col = [0] * n
            for j, pos in enumerate(h):
                col[pos : pos + w[j]] = [b[j] + max(col[pos : pos + w[j]])] * w[j]
            j = len(h)
            return [
                (p, max(max(col), max(col[p : p + w[j]]) + b[j]))
                for p in range(n + 1 - w[j])
            ]

        return judge(data([n, T], *zip(w, b)), options, True)
    if i == 97:
        n = 73 if large else 9
        k = 7 if large else 2
        target = ints(r, T, 0, n - 1)

        def options(h):
            out = []
            for d in (-1, 0, 1):
                if abs(sum(h) + d) > k:
                    continue
                v = 0
                for pos, b in zip(accumulate(accumulate(h + [d])), target):
                    v += min((pos - b) % n, (b - pos) % n)
                out.append((d, v))
            return out

        return judge(data([n, k, T], target), options, True)
    if i == 98:
        k = T // 2
        a = [
            ("".join(r.choices("01", k=r.randint(1, 5))), r.randint(1, 8))
            for _ in range(30 if large else 6)
        ]

        def options(h):
            def score(s):
                return sum(v for j in range(len(s)) for b, v in a if s.startswith(b, j))

            return [
                (d, score("".join(map(str, h + [d]))))
                for d in (0, 1)
                if sum(h) + d <= k
            ]

        return judge(data([T, k, len(a)], *a), options)
    if i == 99:
        n = 9 if large else 3
        d = ints(r, n, 0, 4)
        w = mat(r, T, n)

        def options(h):
            v = sum(w[j][a] for j, a in enumerate(h) if a >= 0)
            return [(-1, v)] + [
                (a, v + w[len(h)][a])
                for a in range(n)
                if a not in h[max(0, len(h) - d[a]) :]
            ]

        return judge(data([n, T], d, *w), options)
    n = 60 if large else r.choice([6, 8])
    q = n // 2
    p = mat(r, n, 2, 0, 50)

    def cost(x):
        return pathcost([[0, 0]] + [p[j] for j in x] + [[0, 0]], man)

    def score(x):
        return max(cost(x[:q]), cost(x[q:]))

    base = score(list(range(n)))

    def checkit(a):
        v, *x = a
        order(x, n)
        valid(score(x) == v)
        return v

    checkit.baseline = base
    if not large:

        @lru_cache(None)
        def route(ids):
            return min(map(cost, perms(ids)))

        nodes = set(range(n))
        checkit.opt = min(
            max(route(a), route(tuple(sorted(nodes - set(a)))))
            for a in comb(range(n), q)
        )
    return data(n, *p), checkit
