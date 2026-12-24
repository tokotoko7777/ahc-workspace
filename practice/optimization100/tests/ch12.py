from common import data, ints, mat, valid, order, Counter


def case(i, r, t):
    return globals()["case" + str(i)](r, t)


def problem(inp, score, start, minimize=False):
    def verify(out):
        valid(len(out) > 0)
        v = score(out[1:])
        valid(v == out[0])
        return v

    verify.baseline = score(start)
    verify.minimize = minimize
    return inp, verify


def dims(t, small, normal, large):
    return small if t == 0 else large if t == 11 else normal


def case111(r, t):
    n = dims(t, 10, 24, 90)
    w = mat(r, n, 2, 1, 12)

    def cast(js, fs):
        a = [0] * (2 * n - 1)
        b = a.copy()
        for i, (j, f) in enumerate(zip(js, fs)):
            a[i + j] += w[i][f]
            b[i - j + n - 1] += w[i][1 - f]
        return a + b

    tar = [
        max(0, z + r.choice([-1, 0, 0, 1]))
        for z in cast(r.sample(range(n), n), ints(r, n, 0, 1))
    ]

    def score(p):
        valid(len(p) == 2 * n and all(f in (0, 1) for f in p[1::2]))
        order(p[::2], n)
        return sum((x - y) ** 2 for x, y in zip(cast(p[::2], p[1::2]), tar))

    return problem(
        data(n, *w, tar[: 2 * n - 1], tar[2 * n - 1 :]),
        score,
        [v for i in range(n) for v in (i, 0)],
        True,
    )


def case112(r, t):
    n, T = dims(t, (14, 15), (20, 35), (36, 100))
    a = ints(r, n, 0, 3)
    w = ints(r, n, 1, 20)
    feed = ints(r, T, 1, 3)

    def score(p):
        valid(len(p) == T and all(0 <= x < n for x in p))
        b = a.copy()
        prev = set()
        z = 0
        for x, k in zip(p, feed):
            b[x] += k
            night = set()
            d = 1
            while max(b) >= 4:
                lit = [int(v >= 4) for v in b]
                z += sum((1 + d) * w[i] for i in range(n) if lit[i] and i not in prev)
                night.update(j for j, y in enumerate(lit) if y)
                b = [
                    v - 4 * lit[i] + lit[i - 1] + lit[(i + 1) % n]
                    for i, v in enumerate(b)
                ]
                d += 1
            prev = night
        return z

    return problem(data((n, T), a, w, feed), score, [0] * T)


def case113(r, t):
    n, m, C, D, B = dims(t, (18, 6, 3, 3, 5), (120, 14, 4, 4, 10), (600, 28, 6, 6, 28))
    price = ints(r, m, 1, 6)
    rows = []
    for _ in range(n):
        x = ints(r, m, 0, 1)
        c = (2 * x[0] + x[1 + x[0]] + x[3] * x[4] * 2) % C
        rows.append(
            (
                r.randrange(C) if r.random() < 0.09 else c,
                r.randint(1, 12),
                "".join(map(str, x)),
            )
        )
    L = 2**D - 1

    def score(p):
        valid(len(p) == L and all(-1 <= v < m for v in p) and p.count(-1) >= L - B)
        groups = [Counter() for _ in range(2 * L + 1)]
        used = set()
        z = 0
        for c, w, x in rows:
            v = 0
            while v < L and p[v] != -1:
                z += price[p[v]]
                v = v * 2 + 1 + int(x[p[v]])
                used.add(v)
            groups[v][c] += w
        for i, j in enumerate(p):
            if j != -1:
                valid(2 * i + 1 in used and 2 * i + 2 in used)
        return z + 10 * sum(sum(g.values()) - max(g.values()) for g in groups if g)

    return problem(data((n, m, C, D, B), price, *rows), score, [-1] * L, True)


def case114(r, t):
    n, T, C = dims(t, (5, 28, 16), (12, 96, 38), (36, 240, 90))
    H = C // 2
    g = [ints(r, r.randint(4, 10 if t == 0 else 30), 0, 12) for _ in range(n)]
    avg = round(sum(sum(q) / len(q) for q in g))
    d = [
        max(0, avg + r.randint(-n, n) + (n // 3 if j % 12 < 6 else -(n // 3)))
        for j in range(T)
    ]

    def score(p):
        valid(len(p) == 2 * n)
        for i, q in enumerate(g):
            valid(0 <= p[2 * i] < len(q) and abs(p[2 * i + 1]) == 1)
        b = H
        z = 0
        for j, v in enumerate(d):
            b += (
                sum(q[(p[2 * i] + j * p[2 * i + 1]) % len(q)] for i, q in enumerate(g))
                - v
            )
            z += 8 * min(b, 0) ** 2 + max(0, b - C)
            b = min(C, max(b, 0))
        return z + max(H - b, 0) ** 2

    return problem(
        data((n, T, C, H), d, *[(len(q), q) for q in g]), score, [0, 1] * n, True
    )


def case115(r, t):
    n, T, K = dims(t, (7, 14, 2), (15, 42, 3), (30, 100, 4))
    stars = [(r.randint(9, 24), r.randint(30, 150)) for _ in range(n)]
    e = [
        [r.choice([0, 0, 0, 0, r.randint(1, 10), r.randint(4, 10)]) for _ in range(n)]
        for _ in range(T)
    ]

    def score(p):
        valid(len(p) == 2 * T)
        plates = [-1] * K
        light = {}
        for row, k, i in zip(e, p[::2], p[1::2]):
            if (k, i) == (-1, -1):
                continue
            valid(0 <= k < K and 0 <= i < n and row[i] > 0)
            valid(i not in light or plates[k] == i)
            plates[k] = i
            light[i] = light.get(i, 0) + row[i]
        return sum(
            max(0, stars[i][1] - (x - stars[i][0]) ** 2) for i, x in light.items()
        )

    return problem(data((n, T, K), *stars, *e), score, [-1, -1] * T)


def case116(r, t):
    n = dims(t, 12, 32, 90)
    w = ints(r, n, 1, 60)
    arms = mat(r, n - 1, 2, 1, 9)

    def score(p):
        valid(len(p) == 2 * n - 2)
        left = {i: (v, 0) for i, v in enumerate(w)}
        z = 0
        for j, ((l, h), x, y) in enumerate(zip(arms, p[::2], p[1::2])):
            valid(x != y and x in left and y in left)
            a, u = left.pop(x)
            b, v = left.pop(y)
            left[n + j] = (a + b, 1 + max(u, v))
            z += abs(l * a - h * b) + 4 * (u - v) ** 2
        return z

    return problem(data(n, w, *arms), score, list(range(2 * n - 2)), True)


def case117(r, t):
    n, S, K, T = dims(t, (18, 3, 3, 7), (46, 5, 5, 10), (100, 10, 10, 25))
    src = r.sample(range(n), S)
    edges = []
    for v in range(n):
        for u in r.sample(
            [i for i in range(n) if i != v], r.randint(2, 4 if not t else 6)
        ):
            edges.append((u, v))
    a = [(r.choice([1, 1, 2, 2, 3]), r.randint(1, 50)) for _ in range(n)]

    def score(p):
        valid(len(p) == K)
        bad = set(src)
        good = set()
        for j in range(T):
            if j < K and p[j] != -1:
                valid(0 <= p[j] < n and p[j] not in bad | good)
                good.add(p[j])
            b = Counter(v for u, v in edges if u in bad)
            g = Counter(v for u, v in edges if u in good)
            for i, (q, w) in enumerate(a):
                if i not in bad | good:
                    if b[i] >= q:
                        bad.add(i)
                    elif g[i] >= q:
                        good.add(i)
        return sum(w * ((i in good) - (i in bad)) for i, (q, w) in enumerate(a))

    return problem(data((n, len(edges), S, K, T), src, *a, *edges), score, [-1] * K)


def case118(r, t):
    m, k, n = dims(t, (12, 3, 60), (30, 5, 240), (70, 11, 800))
    words = {}
    while len(words) < m:
        s = "".join(r.choices("ABCD", k=r.randint(2, 6)))
        words[s] = r.randint(1, 5)
    bank = list(words)
    text = "".join(r.choices(bank + list("ABCD"), k=n))[:n]

    def score(p):
        valid(
            len(p) > 2 * k
            and len(set(p[: 2 * k])) == 2 * k
            and all(0 <= j < m for j in p[: 2 * k])
        )
        valid(1 <= p[2 * k] <= n and len(p) == 2 * k + 1 + p[2 * k])
        z = b = i = 0
        for j in p[2 * k + 1 :]:
            if j == -1:
                z += 3
                i += 1
            else:
                valid(j in p[b * k : b * k + k] and text.startswith(bank[j], i))
                i += len(bank[j])
                z += words[bank[j]]
                b ^= 1
        valid(i == n)
        return z

    return problem(
        data((m, k), text, *words.items()),
        score,
        list(range(2 * k)) + [n] + [-1] * n,
        True,
    )


def case119(r, t):
    H, W = dims(t, (12, 16), (28, 32), (80, 80))
    A = H if t == 1 else H * W if t == 2 else r.randint(H * W // 4, H * W * 2 // 3)
    P = r.randint(3, 17)
    g = mat(r, H, W, -30, 30)

    def score(p):
        valid(len(p) == 2 * H)
        area = z = 0
        for row, l, h in zip(g, p[::2], p[1::2]):
            valid(0 <= l < h <= W)
            area += h - l
            z += sum(row[l:h])
        valid(area == A)
        for a in (p[::2], p[1::2]):
            delta = [v - u for u, v in zip(a, a[1:])]
            valid(all(abs(x) <= 1 for x in delta))
            z -= P * sum(abs(u - v) for u, v in zip(delta, delta[1:]))
        return z

    return problem(
        data((H, W, A, P), *g),
        score,
        [x for i in range(H) for x in (0, A // H + (i < A % H))],
    )


def case120(r, t):
    n, S, m = dims(t, (12, 7, 9), (24, 12, 40), (60, 24, 100))
    v = ints(r, n, 15, 70)
    B = n * 17
    p = [[min(100, max(1, x + r.randint(-24, 30))) for x in v] for _ in range(S)]
    bonus = [(*r.sample(range(n), 3), r.randint(50, 220)) for _ in range(m)]

    def score(a):
        valid(len(a) == n and min(a) >= 0 and sum(a) <= B)
        profit = []
        for row in p:
            bought = {i for i in range(n) if a[i] >= row[i]}
            z = sum(v[j] - a[j] for j in bought)
            profit.append(z + sum(w for i, j, k, w in bonus if {i, j, k} <= bought))
        return sum(profit) + S * min(profit)

    return problem(data((n, S, m, B), v, *p, *bonus), score, [0] * n)
