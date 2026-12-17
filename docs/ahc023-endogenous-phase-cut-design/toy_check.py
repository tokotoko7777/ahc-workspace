"""Deterministic synthetic reachability and priced calendar checks; no external inputs."""
import itertools
import json
from functools import lru_cache

def examine(n, tmax, edges, crop, old):
    adj = [[] for _ in range(n)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)

    @lru_cache(None)
    def reach(blocked):
        if blocked & 1:
            return 0
        q, seen = [0], 1
        for a in q:
            for b in adj[a]:
                if not ((blocked | seen) >> b & 1):
                    seen |= 1 << b
                    q.append(b)
        return seen

    cuts = [[c for c in range(1 << n) if not ((c | reach(c)) >> u & 1)] for u in range(n)]

    def checks(plan):
        pl, hv = [[] for _ in range(tmax + 2)], [[] for _ in range(tmax + 1)]
        for i, x in enumerate(plan):
            if x is not None:
                pl[x[1]].append(i)
                hv[crop[i][1]].append(i)
        live = [-1] * n

        # The literal simulation has no phase cut or simultaneous-open assumption.
        def process(jobs, harvest):
            for order in itertools.permutations(jobs):
                tmp = live[:]
                for i in order:
                    v, _ = plan[i]
                    if tmp[v] != (i if harvest else -1):
                        break
                    blocked = sum(1 << u for u in range(n) if u != v and tmp[u] != -1)
                    if not (reach(blocked) >> v & 1):
                        break
                    tmp[v] = -1 if harvest else i
                else:
                    live[:] = tmp
                    return True
            return False

        literal = all(process(pl[d], False) and process(hv[d], True) for d in range(1, tmax + 1))
        phase, cut, naive = True, True, True
        for d in range(tmax + 1):
            blocked = sum(1 << x[0] for i, x in enumerate(plan)
                          if x is not None and x[1] <= d < crop[i][1])
            open_ = reach(blocked)
            for u in range(n):
                h = any(plan[i][0] == u for i in hv[d])
                p = any(plan[i][0] == u for i in pl[d+1])
                if not (h or p):
                    continue
                phase &= bool(open_ >> u & 1)
                for c in cuts[u]:
                    used = bin(c & blocked).count("1")
                    cap = bin(c).count("1")
                    cut &= used + max(h, p) <= cap
                    naive &= used + h + p <= cap
        return literal, phase, cut, naive

    choices = [[None] + [(v, p) for v in range(n) for p in range(1, s+1)] for (s,d) in crop]
    best = [None] * (len(crop) + 1)
    checked = feasible = 0
    best_unrestricted, example = -1, None
    for plan in itertools.product(*choices):
        occ = [0] * n
        for i, x in enumerate(plan):
            if x is None:
                continue
            v, p = x
            d = crop[i][1]
            m = ((1 << (d+1)) - 1) ^ ((1 << p) - 1)
            if occ[v] & m:
                break
            occ[v] |= m
        else:
            checked += 1
            lr, ph, cu, _ = checks(plan)
            assert lr == ph == cu
            if not lr:
                continue
            feasible += 1
            changes = sum(o is not None and o != a for o, a in zip(old, plan))
            score = sum(d-s+1 for (s,d), a in zip(crop, plan) if a is not None)
            for i in range(changes, len(best)):
                if best[i] is None or score > best[i]:
                    best[i] = score
            if score > best_unrestricted:
                best_unrestricted, example = score, plan
    return dict(checked=checked, legal=feasible, old_checks=list(checks(old)),
                best_by_old_change_cap=best, winner=example)

def calendar_checks():
    # Compare the prefix identity to literal interval enumeration inside fixed gaps.
    jobs = [(1, 3), (2, 4), (3, 4), (2, 6), (4, 6), (5, 6), (1, 6)]
    priced = 0
    for lo, hi in [(1,6),(2,6),(3,6),(2,4),(4,6),(5,6),(1,3)]:
        for variant in range(12):
            block = [(i*i+variant*i+2*variant) % 7 for i in range(7)]
            plant = [(3*i+variant*(i+1)) % 9 for i in range(7)]
            harvest = [(2*i*i+variant+3*i*variant) % 5 for i in range(7)]
            stock = [(3*i+variant) % 3 for i in range(len(jobs))]
            pref = [sum(block[:i]) for i in range(7)]
            f,m = [0]*7, [-10**9]*7
            for d in range(lo,hi+1):
                m[d] = max(m[d-1], f[d-1]+pref[d]-plant[d-1])
                f[d] = max([f[d-1]] + [
                    (D-S+1)-stock[i]-pref[D]-harvest[D]+m[S]
                    for i,(S,D) in enumerate(jobs) if D==d and lo<=S])
            cand = [(p,D,D-S+1-stock[i]-sum(block[p:D])-plant[p-1]-harvest[D])
                    for i,(S,D) in enumerate(jobs) if D<=hi for p in range(lo,S+1)]
            @lru_cache(None)
            def brute(d):
                return max([0] + [w+brute(p-1) for p,D,w in cand if D<=d])
            for d in range(lo,hi+1):
                assert f[d] == brute(d)
                priced += 1
    return priced

res = {
    "move_the_terminal": examine(3, 6, [(0,1),(1,2)], [(2,5),(3,6)], [(2,2),None]),
    "three_old_id_changes": examine(4, 5, [(0,1),(1,2),(2,3)], [(1,3),(1,4),(1,5),(1,2)],
                                  [(0,1),(1,1),(2,1),None]),
    "joint_cut_only": examine(4, 5, [(0,1),(0,2),(1,3),(2,3)], [(1,5),(1,5),(1,3)],
                              [(1,1),(2,1),(3,1)]),
    "coincident_events": examine(2, 4, [(0,1)], [(1,2),(3,4)], [(1,1),(1,3)]),
}
assert res["move_the_terminal"]["best_by_old_change_cap"] == [4,8,8]
assert res["three_old_id_changes"]["best_by_old_change_cap"] == [12,12,12,14,14]
assert res["joint_cut_only"]["old_checks"] == [False,False,False,False]
assert res["coincident_events"]["old_checks"] == [True,True,True,False]
res["priced_prefix_vs_all_starts"] = calendar_checks()
print(json.dumps(res, ensure_ascii=False, indent=2))

