from common import data, ints, mat, man, valid, pairwise, deque, Counter


def contest(inp, score, start, minimize=True):
    def verify(out):
        valid(len(out) > 0)
        value = score(out[1:])
        valid(value == out[0])
        return value

    verify.baseline = score(start)
    verify.minimize = minimize
    return inp, verify


def case(i, r, t):
    return globals()["case" + str(i)](r, t)


def case101(r, t):
    n, k, cap = (
        (8, 4, 2)
        if t == 0
        else (120, 22, 4)
        if t == 11
        else (22, 8, r.choice([1, 2, 3]))
    )
    a = []
    for j in range(n):
        x, y, u, v = ints(r, 4, 0, 48)
        o = r.randint(0, 15 * k)
        a.append((x, y, u, v, o, o + r.randint(40, 320), r.randint(120, 660)))

    def score(p):
        valid(len(p) == 2 * k)
        held = set()
        done = set()
        z = time = 0
        last = (0, 0)
        for op in p:
            i = abs(op) - 1
            valid(0 <= i < n)
            row = a[i]
            pos = row[:2] if op > 0 else row[2:4]
            time += man(last, pos)
            last = pos
            if op > 0:
                valid(i not in held | done and len(held) < cap)
                held.add(i)
                time = max(time, row[4])
            else:
                valid(i in held)
                held.remove(i)
                done.add(i)
                z += row[6] - 4 * max(0, time - row[5])
        valid(not held and len(done) == k)
        return z - time - sum(last)

    return contest(
        data([n, k, cap], *a),
        score,
        [op for i in range(1, k + 1) for op in (i, -i)],
        False,
    )


def case102(r, t):
    h = w = 5 if t == 0 else 14 if t == 11 else 8
    T = 19 if t == 0 else 40 if t == 11 else 30
    delta = [(-1, 0), (0, 1), (1, 0), (0, -1)]

    def shortest(src, dst):
        q = deque([(src, [])])
        seen = {src}
        while q:
            (x, y), ops = q.popleft()
            if (x, y) == dst:
                return ops
            for j, (dx, dy) in enumerate(delta):
                u, v = x + dx, y + dy
                if 0 <= u < h and 0 <= v < w and b[u][v] != "#" and (u, v) not in seen:
                    seen.add((u, v))
                    q.append(((u, v), ops + [j]))
        return []

    while True:
        b = [r.choices("...#", k=w) for _ in range(h)]
        S, K, G = r.sample([(x, y) for x in range(h) for y in range(w)], 3)
        for p, c in zip([S, K, G], "SKG"):
            b[p[0]][p[1]] = c
        p1, p2 = shortest(S, K), shortest(K, G)
        base = p1 + p2
        if p1 and p2 and T // 3 <= len(base) <= T * 2 // 3 and len(set(base)) >= 3:
            break

    def score(ops):
        valid(len(ops) == T and set(ops) <= set(range(4)))
        states = {(S, False): 1}
        z = 0
        for j, a in enumerate(ops):
            new = Counter(states)
            dx, dy = [(-1, 0), (0, 1), (1, 0), (0, -1)][a]
            for ((x, y), have), ways in states.items():
                u, v = x + dx, y + dy
                if not (0 <= u < h and 0 <= v < w) or b[u][v] == "#":
                    u, v = x, y
                if (u, v) == G and have:
                    z += (T - j) * ways * 2 ** (T - j - 1)
                else:
                    new[((u, v), have or (u, v) == K)] += ways
            states = new
        return z

    return contest(
        data([h, w, T], *map("".join, b)), score, base + [0] * (T - len(base)), False
    )


def case103(r, t):
    h, w, k = (5, 6, 3) if t == 0 else (28, 28, 16) if t == 11 else (12, 15, 6)
    n = h * w

    def neighbors(j):
        y, x = divmod(j, w)
        return [
            u * w + v
            for u, v in [(y + 1, x), (y - 1, x), (y, x - 1), (y, x + 1)]
            if 0 <= u < h and 0 <= v < w
        ]

    a = [-1] * n
    queue = deque(r.sample(range(n), k))
    for j, x in enumerate(queue):
        a[x] = j
    while queue:
        x = queue.popleft()
        for j in neighbors(x):
            if a[j] < 0:
                a[j] = a[x]
                queue.append(j)
    b = [
        a[r.choice(neighbors(j))] if r.random() < 0.7 else r.randrange(k)
        for j in range(n)
    ]
    val = ints(r, n, 1, 40)

    def cuts(x):
        return [(x[j], x[v]) for j in range(n) for v in neighbors(j) if x[j] != x[v]]

    need = set(cuts(a))

    def score(x):
        valid(len(x) == n and set(x) == set(range(k)))
        for c in range(k):
            seen = {x.index(c)}
            stack = list(seen)
            while stack:
                for j in neighbors(stack.pop()):
                    if x[j] == c and j not in seen:
                        seen.add(j)
                        stack.append(j)
            valid(len(seen) == x.count(c))
        e = cuts(x)
        valid(set(e) == need)
        return sum(z for u, v, z in zip(x, b, val) if u == v) - 3 * (len(e) // 2)

    return contest(
        data(
            [h, w, k], *[arr[j : j + w] for arr in (a, b, val) for j in range(0, n, w)]
        ),
        score,
        a,
        False,
    )


def case104(r, t):
    m, h = (3, 4) if t == 0 else (8, 12) if t == 11 else (5, 6)
    n = m * h
    p = r.sample(range(n), n)
    init = [p[j : j + h] for j in range(0, n, h)]

    def replay(x=None):
        if x is not None:
            valid(len(x) == 3 * n)
        piles = [a.copy() for a in init]
        z = 0
        ref = []
        for t in range(n):
            u = next(j for j, v in enumerate(piles) if t in v)
            src = piles[u]
            b = len(src) - 1 - src.index(t)
            ops = (
                ([b, (u + 1) % m, -1] if b else [0, -1, -1])
                if x is None
                else x[3 * t : 3 * t + 3]
            )
            k, a, c = ops
            ref.extend(ops)
            valid((not b and ops == [0, -1, -1]) or 1 <= k <= b)
            for size, d in ((k, a), (b - k, c)):
                if not size:
                    valid(d == -1)
                    continue
                valid(0 <= d < m and d != u)
                tmp = [src.pop() for _ in range(size)]
                piles[d].extend(reversed(tmp))
                z += 5 + size * (1 + abs(u - d))
            valid(src.pop() == t)
        return z if x is not None else ref

    return contest(data([n, m], *[[h, *v] for v in init]), replay, replay())


def case105(r, t):
    h, w, n, l = (
        (4, 5, 6, 3) if t == 0 else (12, 12, 60, 7) if t == 11 else (7, 7, 20, 5)
    )
    chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"[: max(4, (h * w + 7) // 8)]
    b = "".join(r.sample((chars * (h * w))[: h * w], h * w))
    seq = "".join(r.choices(chars, k=n * l))
    words = [seq[j * (l - 1) : j * (l - 1) + l] for j in range(n)]
    r.shuffle(words)
    costs = ints(r, h * w, 1, 9)

    def score(out):
        m, *keys = out
        valid(1 <= m == len(keys) <= n * l and min(keys) >= 0 and max(keys) < h * w)
        text = "".join(b[j] for j in keys)
        valid(all(u in text for u in words))
        return sum(
            costs[j] + man(divmod(i, w), divmod(j, w)) for i, j in pairwise([0] + keys)
        )

    return contest(
        data(
            [h, w, n, l],
            *[b[j : j + w] for j in range(0, len(b), w)],
            *[costs[j : j + w] for j in range(0, len(b), w)],
            *words,
        ),
        score,
        [n * l] + [b.index(c) for c in "".join(words)],
    )


def case106(r, t):
    n, m, k, p = (
        (5, 3, 6, 13)
        if t == 0
        else (18, 20, 100, 97)
        if t == 11
        else (9, 7, 24, r.choice([7, 24, 41]))
    )
    a = mat(r, n, n, 0, p - 1)
    b = mat(r, n, n, 0, p - 1) if t != 1 else a
    masks = [mat(r, 3, 3, 0, p - 1) for _ in range(m)]

    def score(out):
        q, *v = out
        valid(0 <= q <= k and len(v) == q * 4)
        board = [row.copy() for row in a]
        for z in range(0, len(v), 4):
            i, d, x, y = v[z : z + 4]
            valid(0 <= i < m and 0 <= d < 4 and 0 <= x <= n - 3 and 0 <= y <= n - 3)
            stamp = masks[i]
            for _ in range(d):
                stamp = list(zip(*stamp[::-1]))
            for i in range(3):
                for j in range(3):
                    board[x + i][y + j] += stamp[i][j]
        return 7 * q + sum(
            min((u - v) % p, (v - u) % p) ** 2
            for x, y in zip(board, b)
            for u, v in zip(x, y)
        )

    return contest(
        data([n, m, k, p], *a, *b, *[row for stamp in masks for row in stamp]),
        score,
        [0],
    )


def case107(r, t):
    m = 4 if t == 0 else 30 if t == 11 else 10
    cap = 1 if t == 11 else r.randrange(4, 12)
    a = ints(r, m, 1, 20)
    b = a.copy()
    for _ in range(m):
        u, v = r.sample(range(m), 2)
        if b[u] > 1 and b[v] < 20:
            b[u] -= 1
            b[v] += 1
    x = a + [-v for v in b]
    r.shuffle(x)
    n = len(x)
    p = mat(r, n, 2, 0, 80)

    def score(out):
        count, *ops = out
        valid(1 <= count <= sum(a) and len(ops) == 3 * count)
        balance = x.copy()
        last = (0, 0)
        z = 0
        for i, j, q in zip(ops[::3], ops[1::3], ops[2::3]):
            valid(
                0 <= i < n
                and 0 <= j < n
                and 1 <= q <= min(cap, balance[i], -balance[j])
            )
            z += 20 * man(last, p[i]) + (20 + q) * man(p[i], p[j])
            last = p[j]
            balance[i] -= q
            balance[j] += q
        valid(not any(balance))
        return z + 20 * sum(last)

    rem = x.copy()
    ops = []
    while any(rem):
        u = next(j for j, v in enumerate(rem) if v > 0)
        v = next(j for j, v in enumerate(rem) if v < 0)
        q = min(rem[u], -rem[v], cap)
        ops.extend([u, v, q])
        rem[u] -= q
        rem[v] += q
    return contest(
        data([n, cap], *[[*s, y] for s, y in zip(p, x)]), score, [len(ops) // 3, *ops]
    )


def case108(r, t):
    n, T = (5, 8) if t == 0 else (12, 45) if t == 11 else (8, 18)
    a = ["".join(r.choices("....##123479", k=n)) for _ in range(n)]
    if t == 1:
        a = ["#" * n] * n

    def score(out):
        l, *x = out
        valid(0 <= l <= T and len(x) == 2 * l)
        b = list(map(list, a))
        z = 0
        prev = None
        for d, i in zip(x[::2], x[1::2]):
            valid(d in range(4) and i in range(n))
            if d >= 2:
                b = list(map(list, zip(*b)))
            row = b[i]
            if d % 2:
                c = row.pop()
                row.insert(0, ".")
            else:
                c = row.pop(0)
                row.append(".")
            if d >= 2:
                b = list(map(list, zip(*b)))
            valid(c != "#")
            z += (100 * int(c) if c != "." else 0) - 5
            if prev:
                z -= 8 * (prev[0] != d) + abs(prev[1] - i)
            prev = d, i
        return z

    return contest(data([n, T], *a), score, [0], False)


def case109(r, t):
    n, l, s = (7, 120, 2) if t == 0 else (80, 12000, 4) if t == 11 else (22, 900, 3)
    init = r.sample(range(n), s)
    weights = ints(r, n, 1, 18)
    target = Counter(r.choices(range(n), weights, k=l))
    allowed = [
        r.sample(range(n), 1 if t == 1 else r.randint(3, min(n, 9))) for _ in range(n)
    ]

    def score(x):
        valid(len(x) == 2 * n and all(v in allowed[j // 2] for j, v in enumerate(x)))
        total = 0
        for u in init:
            count = Counter()
            history = []
            for _ in range(l):
                if u in history[-2:]:
                    total += 5
                history.append(u)
                v = x[2 * u + count[u] % 2]
                count[u] += 1
                u = v
            total += sum(abs(count[j] - target[j]) for j in range(n))
        return total

    return contest(
        data(
            [n, l, s],
            init,
            [target[i] for i in range(n)],
            *[[len(v), *v] for v in allowed],
        ),
        score,
        [v[0] for v in allowed for _ in range(2)],
    )


def case110(r, t):
    n, k, T = (6, 3, 15) if t == 0 else (16, 10, 60) if t == 11 else (10, 6, 30)
    idx = r.sample(range(n * n), 3 * k)
    start = idx[:k]
    via = idx[k : 2 * k]
    goal = idx[2 * k :]
    b = "".join("." if j in idx or r.random() > 0.13 else "#" for j in range(n * n))
    limit = ints(r, k, T * 2 // 3, T)
    pay = ints(r, k, 250, 800)
    if t == 1:
        limit = [1] * k

    def score(out):
        valid(len(out) == k * (T + 2))
        paths = []
        used = set()
        z = 0
        for i in range(k):
            j, *p = out[i * (T + 2) : (i + 1) * (T + 2)]
            valid(p[0] == start[i] and all(0 <= v < n * n and b[v] == "." for v in p))
            valid(all(man(divmod(u, n), divmod(v, n)) <= 1 for u, v in pairwise(p)))
            if j == -1:
                valid(len(set(p)) == 1)
            else:
                valid(0 <= j < k and j not in used and p[-1] == goal[j])
                used.add(j)
                arrival = T
                while arrival > 0 and p[arrival - 1] == p[-1]:
                    arrival -= 1
                valid(arrival <= limit[j] and via[i] in p[:arrival])
                z += pay[j] - 3 * arrival
            paths.append(p)
        for j, row in enumerate(zip(*paths)):
            valid(len(set(row)) == k)
            if j:
                edges = {(p[j - 1], p[j]) for p in paths}
                valid(all(u == v or (v, u) not in edges for u, v in edges))
        return z

    return contest(
        data(
            [n, n, k, T],
            *[b[j : j + n] for j in range(0, n * n, n)],
            *zip(start, via),
            *zip(goal, limit, pay),
        ),
        score,
        [q for s in start for q in [-1] + [s] * (T + 1)],
        False,
    )
