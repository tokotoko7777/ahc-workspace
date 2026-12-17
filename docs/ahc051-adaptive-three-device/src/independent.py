"""Exact-rational replay and all-installed geometry from the own frozen audit.
https://github.com/tokotoko7777/ahc-workspace/blob/f5ac7efb491be927e38eaae17aeb4620a3c8a964/problems/ahc051/benchmark.py
"""
from fractions import Fraction as F

def replay(data, output):
    n, m, k = map(int, data[0].split())
    count = n + m
    points = [tuple(map(int, x.split())) for x in data[1:1+count]] + [(0, 5000)]
    p = [[F(z.decode()) for z in x.split()] for x in data[1+count:]]
    assert len(p) == k
    values = [list(map(int, x.split())) for x in output.splitlines()]
    assert len(values) == m + 2
    assignment = values[0]
    assert sorted(assignment) == list(range(n)) and len(values[1]) == 1
    rows = values[2:]
    assert all(r == [-1] or len(r) == 3 and 0 <= r[0] < k for r in rows)
    g = [[] if r == [-1] else r[1:] for r in rows]
    g = [[] for _ in range(n)] + g + values[1:2]
    edges = [(a,b) for a, to in enumerate(g) for b in to]
    assert all(0 <= b < count and (b < n or g[b]) for a,b in edges)

    def orientation(a, b, c):
        return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])

    def intersect(i, j, k, l):
        a,b,c,d = (points[t] for t in (i,j,k,l))
        box = all(max(min(a[i],b[i]),min(c[i],d[i])) <= min(max(a[i],b[i]),max(c[i],d[i]))
                  for i in range(2))
        return box and orientation(a,b,c)*orientation(a,b,d) <= 0 and orientation(c,d,a)*orientation(c,d,b) <= 0

    for j,(a,b) in enumerate(edges):
        assert all(len({a,b,c,d}) < 4 or not intersect(a,b,c,d) for c,d in edges[:j])
    state = [0]*len(g)
    order=[]
    def dfs(v):
        assert state[v] != 1
        if state[v] == 2:
            return
        state[v] = 1
        for b in g[v]:
            dfs(b)
        state[v] = 2
        order.append(v)
    dfs(count)
    reachable=sum(state[v] == 2 for v in range(n))
    for v in range(count):
        dfs(v)
    correct = F(0)
    for c in range(n):
        prob = [F(0)]*len(g)
        prob[count]=1
        for v in reversed(order):
            if v == count:
                prob[g[v][0]] += prob[v]
            elif v >= n and g[v]:
                chance = p[rows[v-n][0]][c]
                a,b=g[v]
                prob[a] += prob[v]*chance
                prob[b] += prob[v]*(1-chance)
        correct += prob[assignment.index(c)]
    raw = (1-correct/n)*10**9
    return (2*raw.numerator+raw.denominator)//(2*raw.denominator), reachable

