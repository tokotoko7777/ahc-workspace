#!/usr/bin/env python3
"""Independent exhaustive oracle for the frozen artificial worlds; no natural assets."""
from dataclasses import dataclass
from functools import lru_cache
from itertools import combinations, product
from math import isqrt
import sys


def fields(*args):
    print(*args, sep="\t")


def packed(xs):
    return ",".join(map(str, xs)) if xs else "_"


def maybe(x):
    return "_" if x is None else str(x)


def members(n, mask):
    return tuple(i for i in range(n) if mask & (1 << i))


def cmb_masks(xs, k):
    return tuple(sum(1 << i for i in p) for p in combinations(xs, k))


def bits(n, edges):
    return sum(1 << (i * n + j) for i, j in edges)


def connected(vertices, edges):
    if not vertices:
        return False
    seen = {vertices[0]}
    frontier = list(seen)
    while frontier:
        a = frontier.pop()
        for x, y in edges:
            b = y if a == x else x if a == y else None
            if b is not None and b not in seen:
                seen.add(b)
                frontier.append(b)
    return len(seen) == len(vertices)


@lru_cache(None)
def graphs(n, mask):
    v = members(n, mask)
    if not v:
        raise ValueError("empty group")
    undirected = tuple(combinations(v, 2))
    out = tuple(e for e in combinations(undirected, len(v) - 1) if connected(v, e))
    assert len(out) == (len(v) ** (len(v) - 2) if len(v) >= 2 else 1)
    return out


def edge_cost(xs, e):
    i, j = e
    return isqrt(sum((a - b) ** 2 for a, b in zip(xs[i], xs[j])))


@lru_cache(None)
def true_group(xs, m):
    options = []
    for edge_set in graphs(len(xs), m):
        ordered = tuple(sorted((edge_cost(xs, e), *e) for e in edge_set))
        options.append((sum(e[0] for e in ordered), ordered, edge_set))
    length, _, chosen = min(options)
    return (length, chosen)


@dataclass(frozen=True)
class Fixture:
    name: str
    n: int
    k: int
    L: int
    sizes: tuple
    old: tuple
    fixed: tuple
    prior: tuple
    plans: tuple
    budgets: tuple
    worlds: tuple


def parse(f):
    toks = iter(f.read().split())

    def z(n):
        return tuple(int(next(toks)) for _ in range(n))

    def fixture():
        name = next(toks)
        n, k, L, nw, ng, nf, np, nq, nb = z(9)
        sizes, old, fixed, prior, budgets = z(ng), z(ng), z(nf), z(np), z(nb)
        plans = tuple(z(z(1)[0]) for _ in range(nq))
        worlds = tuple(tuple(z(2) for _ in range(n)) for _ in range(nw))
        return Fixture(name, n, k, L, sizes, old, fixed, prior, plans, budgets, worlds)
    out = tuple(fixture() for _ in range(z(1)[0]))
    assert next(toks, None) is None
    return out


class Oracle:
    def __init__(self, fixture, b):
        self.f = fixture
        self.b = b
        # Enumerate the whole labeled product then use only each same-size class's
        # mask-sorted representative. No dynamic programming over subsets.
        all_groups = [cmb_masks(range(fixture.k), i) for i in fixture.sizes]
        self.partition = tuple(gs for gs in product(*all_groups)
                               if self.is_partition(gs))
        self.obs = tuple((q, true_group(fixture.worlds[0], q)[1]) for q in fixture.prior)
        assert all(true_group(s, q)[1] == a for s in fixture.worlds for q, a in self.obs)
        assert fixture.old in self.partition
        outside = set(i for g in fixture.fixed for i in members(fixture.n, g))
        assert outside == set(range(fixture.k, fixture.n))
        for q in (*fixture.prior, *(q for s in fixture.plans for q in s)):
            assert 2 <= q.bit_count() <= fixture.L and len(members(fixture.n, q)) == q.bit_count()
        self.base_dist = tuple(
            {p: sum(true_group(s, m)[0] for m in p + fixture.fixed) for p in self.partition}
            for s in fixture.worlds
        )
        self.table = {}

    def is_partition(self, gs):
        if tuple(g.bit_count() for g in gs) != self.f.sizes:
            return False
        if any(a >= b and k == n for a, b, k, n in zip(gs, gs[1:], self.f.sizes, self.f.sizes[1:])):
            return False
        vals = sorted(i for g in gs for i in members(self.f.n, g))
        return vals == list(range(self.f.k))

    def witness(self, group, seen):
        nodes = members(self.f.n, group)
        if len(nodes) <= 2:
            return tuple(combinations(nodes, 2))
        for query, edges in seen:
            if not set(nodes) <= set(members(self.f.n, query)):
                continue
            local = tuple((u, v) for u, v in edges if u in nodes and v in nodes)
            if connected(nodes, local):
                return local
        return None

    def can(self, candidate, seen, remain, guaranteed=()):
        if remain < 0:
            return False
        todo = [g for g in candidate + self.f.fixed
                if self.witness(g, seen) is None and g not in guaranteed]
        return len(todo) <= remain and all(g.bit_count() <= self.f.L for g in todo)

    def cost(self, worlds, p):
        return sum(self.base_dist[w][p] for w in worlds)

    def optimum(self, ids, condition=lambda p: True):
        ranked = [(self.cost(ids, p), p) for p in self.partition if condition(p)]
        return min(ranked) if ranked else (None, ())

    def add(self, plan, answers):
        return self.obs + tuple(zip(plan, answers))

    def answer(self, idx, plan):
        return tuple(true_group(self.f.worlds[idx], q)[1] for q in plan)

    def table_row(self, plan):
        wids = range(len(self.f.worlds))
        left = self.b - len(plan)
        _, fallback = self.optimum(wids, lambda p: self.can(p, self.obs, left, plan))
        branches = {}
        for i in wids:
            branches.setdefault(self.answer(i, plan), []).append(i)
        unconstrained = 0
        legal = []
        opt = {}
        for reply, ids in branches.items():
            unconstrained += self.optimum(ids)[0]
            obs = self.add(plan, reply)
            length, partition = self.optimum(ids, lambda p: self.can(p, obs, left))
            legal.append(length)
            opt[reply] = partition
        hard = sum(legal) if all(x is not None for x in legal) else None
        assert not fallback or hard is not None
        result = (fallback, opt, unconstrained, hard)
        self.table[plan] = result
        return result

    def choice(self, plans, mode, interrupted_at=None):
        # Atomic bank policy: a partial selection is never delivered.
        if interrupted_at is not None and interrupted_at < len(plans):
            return ()
        allowed = (p for p in plans if self.table[p][0])
        return min(allowed, key=lambda p: (self.table[p][mode], len(p), p))

    def run_world(self, stand, plan, i, stop=False, prefix=None):
        fallback, leaves, _, _ = self.table[plan]
        r = self.answer(i, plan if prefix is None else plan[:prefix])
        partition = (self.f.old if stand == "FIXED" else
                     fallback if stop or r not in leaves else leaves[r])
        assert self.is_partition(partition)
        groups = partition + self.f.fixed
        todo = []
        trees = []
        obs = self.add(plan, r)
        true_world = self.f.worlds[i]
        length = 0
        for group in groups:
            oracle_cost, oracle_edges = true_group(true_world, group)
            actually_proved = self.witness(group, obs)
            if actually_proved is None:
                assert 2 <= group.bit_count() <= self.f.L and group not in plan[:len(r)] and group not in todo
                actually_proved = oracle_edges
                obs += ((group, actually_proved),)
                todo.append(group)
            assert actually_proved == oracle_edges
            length += oracle_cost
            trees.append(bits(self.f.n, oracle_edges))
        assert length == self.cost((i,), partition)
        assert len(r) + len(todo) <= self.b
        return r, groups, trees, todo, length, len(r) + len(todo)

    def qa(self, plans):
        stopped, actual, possible, unseen, unsafe = 0, 0, 0, 0, 0
        for cut in range(len(plans)):
            for value_index in (2, 3):
                assert not self.choice(plans, value_index, cut)
                stopped += 1
        for q in plans:
            f, leaves, _, hard = self.table[q]
            if not f:
                unsafe += hard is not None
                continue
            for k, i in product(range(len(q) + 1), range(len(self.f.worlds))):
                r0, groups, _, _, _, _ = self.run_world("CERT", q, i, stop=True, prefix=k)
                assert len(r0) == k and groups == f + self.f.fixed
                actual += 1
            for k in range(len(q) + 1):
                for r in product(*(graphs(self.f.n, sub) for sub in q[:k])):
                    assert self.can(f, self.add(q, r), self.b - k)
                    possible += 1
                    if k == len(q) and r not in leaves:
                        unseen += 1
        return stopped, actual, possible, unseen, unsafe

    def run(self):
        f, b = self.f, self.b
        fields("CASE", f.name, b, len(f.worlds), len(self.partition), len(f.plans))
        for p in f.plans:
            fallback, opt, soft, hard = self.table_row(p)
            status = "OK" if fallback else "TOO_MANY" if len(p) > b else "NO_SAFE"
            chosen_questions = old_length = old_questions = None
            if fallback:
                ids = range(len(f.worlds))
                chosen_questions = sum(self.run_world("CERT", p, i)[-1] for i in ids)
                if self.can(f.old, self.obs, b - len(p), p):
                    old = [self.run_world("FIXED", p, i)[-2:] for i in ids]
                    old_length, old_questions = (sum(x) for x in zip(*old))
            fields("PLAN", f.name, b, packed(p), status, soft, maybe(hard), packed(fallback), len(opt),
                   maybe(chosen_questions), maybe(old_length), maybe(old_questions))
        geo = self.choice(f.plans, 2)
        cert = self.choice(f.plans, 3)
        safe = geo if self.table[geo][3] < self.table[()][3] else ()
        for stand, p in (("FIXED", ()), ("GEO_EAGER", geo), ("GEO_SAFE", safe), ("CERT", cert)):
            length = used = 0
            for i in range(len(f.worlds)):
                r, groups, trees, todo, cost, commands = self.run_world(stand, p, i)
                length += cost
                used += commands
                fields("PLAY", f.name, b, stand, i, packed(p), packed([bits(f.n, e) for e in r]),
                       packed(groups), packed(trees), packed(todo), cost, commands)
            assert stand == "FIXED" or length == self.table[p][3]
            fields("ARM", f.name, b, stand, packed(p), length, used)
        fields("CHECK", f.name, b, *self.qa(f.plans))


def lemma(f):
    subsets = considered = accepted = 0
    questions = set(f.prior) | {x for xs in f.plans for x in xs}
    for q, w in product(sorted(questions), f.worlds):
        vv = members(f.n, q)
        answer = true_group(w, q)[1]
        for c in range(2, len(vv)):
            for v in combinations(vv, c):
                induced = tuple(e for e in answer if set(e) <= set(v))
                considered += 1
                if connected(v, induced):
                    accepted += 1
                    subsets += c >= 3
                    s = sum(1 << u for u in v)
                    assert induced == true_group(w, s)[1]
    fields("LEMMA", f.name, considered, accepted, subsets)


def main():
    for f in parse(sys.stdin):
        lemma(f)
        for b in f.budgets:
            Oracle(f, b).run()


if __name__ == "__main__":
    main()
