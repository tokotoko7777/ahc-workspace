#!/usr/bin/env python3
"""Fixed toy checks for the AHC066 FRL prefilter; no IO for contest cases or clocks."""
from collections import Counter, deque
from dataclasses import dataclass
from itertools import combinations, product

DIR = ((0, 1), (1, 0), (0, -1), (-1, 0))
ALPHABET = "FLR"


def require(ok, msg):
    if not ok:
        raise AssertionError(msg)


def wall(a, b):
    return min(a, b), max(a, b)


@dataclass(frozen=True)
class Case:
    h: int
    w: int
    walls: frozenset = frozenset()


class Ahead:
    """The contemplated prefilter side: indexed cells, explicit forward steps."""
    def __init__(self, b):
        self.b = b
        self.tip = {}
        for y, x, d in product(range(b.h), range(b.w), range(4)):
            dr, dc = DIR[d]
            r, c, steps = y, x, 0
            while 0 <= r + dr < b.h and 0 <= c + dc < b.w:
                edge = wall(r * b.w + c, (r + dr) * b.w + c + dc)
                if edge in b.walls:
                    break
                r, c = r + dr, c + dc
                steps += 1
            self.tip[y, x, d] = steps

    def literal_f(self, starts, q):
        """Fast branch when old is verified F^q. Targets from separate replay in QA."""
        return max(min(self.tip[p], q) for p in starts)


def spin_minimum(delta, required):
    """Unit rotation graph on (relative direction, visited direction mask)."""
    begin = (0, 1)
    que = deque([(begin, 0)])
    seen = {begin}
    while que:
        (d, mask), l = que.popleft()
        if d == delta and mask & required == required:
            return l
        for step in (-1, 1):
            q = (d + step) % 4
            state = (q, mask | (1 << q))
            if state not in seen:
                seen.add(state)
                que.append((state, l + 1))
    raise AssertionError("four-cycle always connected")


ROT = {(delta, mask):spin_minimum(delta, mask)
       for delta, mask in product(range(4), range(16))}


@dataclass(frozen=True)
class Filter:
    status: str
    literal: str | None
    fw: tuple
    turns: int
    bound: int
    weak: int


def inspect(table, starts, targets, old_len):
    """Conservative procedure; the immutable old word is witnessed by caller."""
    bad = Filter("inconsistent", None, (), 0, 0, 0)
    if not starts or len(starts) != len(targets) or old_len < 0:
        return bad
    seen = {}
    m = [0,0,0,0]
    likely_f, shift, weak = True, None, 0
    ahead = []
    for start, end in zip(starts, targets):
        if start not in table.tip or end not in table.tip:
            return bad
        if start in seen and seen[start] != end:
            return bad
        seen[start] = end
        y, x, d = start
        r, c, e = end
        delta = (e-d) % 4
        if shift is not None and shift != delta:
            return bad
        shift = delta
        dy, dx = r-y, c-x
        fy, fx = DIR[d]
        sy, sx = DIR[(d+1)%4]
        f, s = dy*fy + dx*fx, dy*sy + dx*sx
        for a, v in enumerate((f,s,-f,-s)):
            m[a] = max(m[a], v)
        ahead.append(f)
        likely_f &= delta == 0 and s == 0 and f >= 0
        weak = max(weak, abs(dy)+abs(dx)+min(delta,4-delta))
    if likely_f:
        n = max(ahead)
        if all(min(n,table.tip[p]) == a for p,a in zip(starts,ahead)):
            if n > old_len:
                return bad
            return Filter("exact_f", "F"*n, tuple(m), 0, n, weak)
    mask = sum(1 << d for d,n in enumerate(m) if n)
    turns = max(ROT[shift,mask], 2 if shift == 0 else 0)
    joint = sum(m) + turns
    if joint > old_len:
        return bad
    return Filter("cannot_shorten" if joint == old_len else "need_product",
                  None, tuple(m), turns, joint, weak)


def ref(g, start, word):
    """Independent: named compass and undirected coordinate walls; no Ahead table."""
    h, w, blocked = g
    row,col,d = start
    head = "eswn"[d]
    left = {"e":"n","n":"w","w":"s","s":"e"}
    right = {v:k for k,v in left.items()}
    for a in word:
        if a == "L":
            head = left[head]
        elif a == "R":
            head = right[head]
        else:
            require(a == "F","invalid oracle word")
            nr,nc = {"e":(row,col+1), "s":(row+1,col), "w":(row,col-1), "n":(row-1,col)}[head]
            if 0 <= nr < h and 0 <= nc < w and frozenset(((row,col),(nr,nc))) not in blocked:
                row,col = nr,nc
    return row,col,"eswn".index(head)


def reference_board(b):
    return b.h, b.w, {frozenset((divmod(a,b.w),divmod(c,b.w))) for a,c in b.walls}


def words(maximum):
    for length in range(maximum+1):
        yield from map("".join,product(ALPHABET,repeat=length))


def linked(b, edges):
    adj = [[] for _ in range(b.h*b.w)]
    for a,c in edges:
        if (a,c) not in b.walls:
            adj[a].append(c)
            adj[c].append(a)
    seen, stack = {0}, [0]
    for p in stack:
        for q in adj[p]:
            if q not in seen:
                seen.add(q)
                stack.append(q)
    return len(seen) == b.h*b.w


def frozen_corpus():
    w,h = 3,2
    edges = [(i,j) for i,j in combinations(range(h*w),2)
             if sum(abs(a-b) for a,b in zip(divmod(i,w),divmod(j,w))) == 1]
    boards = [b for num in (0,1,2)
              for cut in combinations(edges,num)
              if linked(b := Case(h,w,frozenset(cut)),edges)]
    samples = ((0,0,0),(0,1,0),(1,2,2),(1,0,1))
    masks = [c for length in range(1,5) for c in combinations(range(4),length)]
    old_words = list(words(4))
    stats = Counter()
    for b in boards:
        prep, g = Ahead(b), reference_board(b)
        endpoints = [tuple(ref(g,p,w0) for p in samples) for w0 in old_words]
        for inds in masks:
            starts = tuple(samples[i] for i in inds)
            tr = [tuple(e[i] for i in inds) for e in endpoints]
            best, tied = {}, Counter()
            for old, ends in zip(old_words,tr):
                pick = best.setdefault(ends,old)
                if len(pick)==len(old):
                    tied[ends] += 1
            for old, ends in zip(old_words,tr):
                shortest = best[ends]
                got = inspect(prep,starts,ends,len(old))
                direct = next((q for q in range(max(b.h,b.w)+1)
                               if tuple(ref(g,s,"F"*q) for s in starts)==ends),None)
                require(got.status!="inconsistent","replayed literal cannot conflict")
                require(got.bound<=len(shortest),"unsound joint lower bound")
                require(got.weak<=got.bound,"joint bound lost Manhattan and spin")
                require((direct is not None)==(got.status=="exact_f"),"F iff actual all-F word exists")
                if direct is not None:
                    require(got.literal==shortest=="F"*direct and tied[ends]==1,"F exact and unique shortest")
                    stats["pureF_proved"] += 1
                    stats["pureF_strict"] += direct<len(old)
                elif got.status=="cannot_shorten":
                    require(len(shortest)==len(old),"invalid no-shorter proof")
                    stats["joint_closes"] += 1
                    stats["improves_simple_prune"] += got.weak<len(old)
                else:
                    stats["product_needed"] += 1
                    stats["product_has_real_shortening"] += len(shortest)<len(old)
                    if all(p[2]==z[2] for p,z in zip(starts,ends)):
                        stats["same_heading_product_real_shortening"] += len(shortest)<len(old)
                if set(old) <= {"F"}:
                    require(got.literal=="F"*prep.literal_f(starts,len(old)),"literal F^q path and generic F certificate agree")
                    stats["literalF_rule"] += 1
                stats["queries"] += 1
    require(len(boards)==23 and len(masks)==15 and len(old_words)==121,"case roster changed")
    require(stats["queries"]==len(boards)*len(masks)*len(old_words),"missing case")
    require(sum(stats[k] for k in ("pureF_proved","joint_closes","product_needed"))==stats["queries"],"missing outcome")
    return len(boards),len(masks),len(old_words),stats


def named_witnesses():
    east = 0
    opened = Case(3,3)
    behind = Case(2,2,frozenset({wall(0,1)}))
    roster = [
        ("ray-incompatible",opened,((0,0,east),(0,1,east)),"RRFFRRF",6,None),
        ("forward-detour",behind,((0,0,east),),"RFFLFLFR",7,None),
        ("front-and-back",opened,((0,0,east),(0,2,east)),"LLFFLLF",7,(1,0,1,0)),
        ("right-and-left",opened,((0,0,east),(2,0,east)),"RFFRRFR",7,(0,1,0,1)),
    ]
    for name,b,starts,old,wanted,directions in roster:
        g = reference_board(b)
        goals = tuple(ref(g,p,old) for p in starts)
        got = inspect(Ahead(b),starts,goals,len(old))
        best = next(z for z in words(len(old)) if tuple(ref(g,p,z) for p in starts) == goals)
        require(len(best)==wanted and got.literal is None and got.status=="need_product","fixed geometric witness")
        require(got.bound<=len(best) and all(p[2]==q[2] for p,q in zip(starts,goals)),"same headings / sound witness")
        if directions:
            require(got.fw==directions and got.turns==4 and got.bound==6,"opposite relative motion bound")
        if name == "ray-incompatible":
            require(goals==((0,1,east),(0,1,east)) and best=="LLFLLF","both on original forward rays")
        if name == "forward-detour":
            require(goals==((0,1,east),) and best=="RFLFLFR","forward ray crosses wall")
        print(name, old+" -> "+best, "lower="+str(got.bound), "targets="+str(goals))
    g,prep = reference_board(opened),Ahead(opened)
    rows = [
        ("saturated",((0,1,east),(0,2,east)),"FFFF","F"),
        ("partial",((0,0,east),(0,2,east)),"F","F"),
        ("all-blocked",((0,2,east),(2,2,east)),"FFFF",""),
        ("mixed-FLR",((2,0,east),(2,1,east)),"RFLF","F"),
    ]
    for name, starts, old, want in rows:
        goals = tuple(ref(g,p,old) for p in starts)
        proof = inspect(prep,starts,goals,len(old))
        optimum = next(w for w in words(len(old)) if tuple(ref(g,p,w) for p in starts)==goals)
        require(proof.status=="exact_f" and proof.literal==want==optimum,"forward strict proof")
        print(name,repr(old),"->",repr(proof.literal),"strict =",len(proof.literal)<len(old))
    require(ref(g,(0,0,east),"FFFF")!=ref(g,(0,0,east),"F"),"scope-specific not full atlas equality")
    mixed = inspect(prep,((0,0,east),(0,1,east)),((0,0,east),(0,1,1)),3)
    duplicate = inspect(prep,((0,0,east),(0,0,east)),((0,0,east),(0,1,east)),3)
    non_witness = inspect(prep,((0,0,east),),((0,2,east),),1)
    require(all(r.status=="inconsistent" for r in (mixed,duplicate,non_witness)),"fail closed contradictory input")
    print("outside-scope global difference retained; 3 inconsistent records refused")


if __name__ == "__main__":
    named_witnesses()
    boards, sub, old_count, counters = frozen_corpus()
    print(f"all connected 2x3: {boards} boards x {sub} anchor subsets x {old_count} words")
    for key in ("queries","literalF_rule","pureF_proved","pureF_strict","joint_closes","improves_simple_prune",
                "product_needed","product_has_real_shortening","same_heading_product_real_shortening"):
        print(key,counters[key])
    print("Exact synthetic checks only; no real traces, official inputs, scoring, timers, or integration.")

