# 固定テスト用の共通関数
from itertools import (
    permutations as perms,
    combinations as comb,
    product,
    accumulate,
    pairwise,
)
from collections import Counter, deque
from math import inf, gcd, isqrt, dist
from functools import lru_cache
import random, operator, functools


def line(*a):
    def f(t):
        if isinstance(t, (list, tuple, range)):
            return " ".join(map(f, t))
        else:
            return str(t)

    return " ".join(map(f, a))


def data(*rows):
    return "\n".join(x for x in (line(r) for r in rows) if x) + "\n"


def ints(r, n, a=0, b=12):
    return [r.randint(a, b) for _ in range(n)]


def mat(r, h, w, a=0, b=12):
    return [ints(r, w, a, b) for _ in range(h)]


def pathcost(v, f):
    return sum(f(a, b) for a, b in pairwise(v))


def man(a, b):
    return sum(abs(x - y) for x, y in zip(a, b))


def digraph(r, n, d=0.32, undir=False):
    return [
        (i, j)
        for i in range(n)
        for j in range(n)
        if (i < j if undir else i != j) and r.random() < d
    ]


def subsets(n):
    return (s for k in range(n + 1) for s in comb(range(n), k))


def mask(n, x):
    return [i for i in range(n) if x >> i & 1]


def valid(cond):
    if not cond:
        raise ValueError("制約を満たさない出力")


def check(out, expect):
    if callable(expect):
        return expect(out)
    valid(out == [expect])
    return expect


def order(v, n):
    valid(sorted(v) == list(range(n)))


def rng(n, t):
    return random.Random(740000 + n * 100 + t)
