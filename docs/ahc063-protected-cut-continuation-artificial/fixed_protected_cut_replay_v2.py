#!/usr/bin/env python3
"""AHC063 artificial only; exact word replay, not the solver or official evaluator."""
from collections import Counter, deque
from dataclasses import dataclass, replace
from hashlib import sha256
from itertools import product
import json

DIR = "URDL"
DR = (-1, 0, 1, 0)
DC = (0, 1, 0, -1)

@dataclass(frozen=True, slots=True)
class State:
    body: tuple
    col: tuple
    food: bytes

@dataclass(frozen=True, slots=True)
class Record:
    state: State            # last *allowed* endpoint, even after refusal
    nsteps: int
    status: str
    feed: tuple
    cuts: tuple
    refused_length: int
    old_tail_hits: int
    neutral_tail_matches: int

@dataclass(frozen=True, slots=True)
class Root:
    label: str
    s: State
    t: int

@dataclass(frozen=True, slots=True)
class Fixture:
    name: str
    n: int
    target: tuple
    floor: int
    depth: int
    cap: int
    roots: tuple

def dense_step(s, n, direction):
    d = DIR.index(direction)
    r,c = divmod(s.body[0], n)
    rr,cc = r + DR[d], c + DC[d]
    if not (0 <= rr < n and 0 <= cc < n):
        return s, "boundary", 0, (), 0, 0
    h = rr*n+cc
    if h == s.body[1]:
        return s, "neck", 0, (), 0, 0
    eat = s.food[h]
    if eat:
        b = bytearray(s.food)
        b[h] = 0
        return State((h,)+s.body,s.col+(eat,),bytes(b)), "ok", eat, (), 0, 0
    b = (h,)+s.body[:-1]
    old_tail = int(h == s.body[-1])
    for j in range(1,len(b)-1):
        if b[j] == h:
            released = tuple(zip(b[j+1:],s.col[j+1:]))
            f = bytearray(s.food)
            for pos, color in released:
                assert not f[pos]
                f[pos] = color
            return State(b[:j+1],s.col[:j+1],bytes(f)), "ok", 0, released, old_tail, 0
    return State(b,s.col,s.food), "ok", 0, (), old_tail, int(b[-1] == h)

def dense_replay(s,n,word,floor,remain):
    used = 0; feed = []; cuts = []; tails = neutral = refused = work = 0
    status = "ok"
    for d in word:
        if used == remain:
            status = "horizon"
            break
        work += 1
        child,status,eat,release,tail,no_change = dense_step(s,n,d)
        if status != "ok":
            break
        if len(child.col) < floor:
            assert release
            status = "floor"; refused = len(child.col)
            break
        used += 1; s = child; tails += tail; neutral += no_change
        if eat:
            feed.append((used,s.body[0],eat))
        if release:
            cuts.append((used,len(s.col),release))
    return Record(s,used,status,tuple(feed),tuple(cuts),refused,tails,neutral),work

def oracle(s,n,word,floor,remain):
    # Independent orientation/encoding: tail first deque, position tuples,
    # sparse food and truncation from the tail rather than forward slicing.
    chain = deque(divmod(x,n) for x in reversed(s.body))
    colors = list(s.col)
    plate = {divmod(i,n): x for i,x in enumerate(s.food) if x}
    done = 0; fate = "ok"; stop_r = 0
    feed = []; cuts = []; tail_hits = neutral = 0
    for i,d in enumerate(word,1):
        if i > remain:
            fate = "horizon"
            break
        r,c = chain[-1]
        next_cell = {"U":(r-1,c),"D":(r+1,c),"L":(r,c-1),"R":(r,c+1)}[d]
        if any(x < 0 or x >= n for x in next_cell):
            fate = "boundary"
            break
        if next_cell == chain[-2]:
            fate = "neck"
            break
        if next_cell in plate:
            assert next_cell not in chain
            eat = plate.pop(next_cell)
            chain.append(next_cell)
            colors.append(eat)
            feed.append((i,next_cell[0]*n+next_cell[1],eat))
        else:
            previous_tail = chain.popleft()
            collision = chain.index(next_cell) if next_cell in chain else 0
            if len(colors)-collision < floor:
                assert collision > 0
                chain.appendleft(previous_tail)
                fate = "floor"
                stop_r = len(colors)-collision
                break
            chain.append(next_cell)
            tail_hits += next_cell == previous_tail
            if collision:
                release = []
                for _ in range(collision):
                    spot = chain.popleft()
                    color = colors.pop()
                    assert spot not in plate
                    plate[spot] = color
                    release.append((spot[0]*n+spot[1],color))
                cuts.append((i,len(colors),tuple(reversed(release))))
            else:
                neutral += next_cell == chain[0]
        done += 1
    restored = bytes(plate.get(divmod(p,n),0) for p in range(n*n))
    final_state = State(tuple(r*n+c for r,c in reversed(chain)),tuple(colors),restored)
    return Record(final_state,done,fate,tuple(feed),tuple(cuts),stop_r,tail_hits,neutral)

def dense_score(s,t,g):
    wrong = sum(s.col[i] != g[i] for i in range(len(s.col)))
    missing = len(g)-len(s.col)
    return t + 10000*wrong + 20000*missing, (t,wrong,missing)

def oracle_score(s,t,g):
    right = sum(x == y for x,y in zip(s.col,g))
    # 2M-K-right = wrong + 2*missing. Arithmetic is independent of dense_score.
    return t + 10000*(2*len(g)-len(s.body)-right)

def progress(s,g):
    return next((i for i,(a,b) in enumerate(zip(s.col,g)) if a != b),len(s.col))

def prefix_error(s,g,F):
    return sum(x != y for x,y in zip(s.col[:F],g[:F]))

def state_check(n,s,g):
    assert len(s.col) == len(s.body) and 4 <= len(s.body) <= len(g)
    assert len(s.food) == n*n and not any(s.food[p] for p in s.body)
    assert all(0 <= p < n*n for p in s.body)
    assert all(sum(abs(x-y) for x,y in zip(divmod(a,n),divmod(b,n))) == 1
               for a,b in zip(s.body,s.body[1:]))
    body_unique = len(set(s.body))
    assert len(set(s.body[:-1])) == len(s.body)-1
    assert Counter(s.col) + Counter(c for c in s.food if c) == Counter(g)

def initial(n,items):
    a = bytearray(n*n)
    for (r,c),co in items:
        assert not a[r*n+c] and 1 <= co <= 4
        a[r*n+c] = co
    return State(tuple(x*n for x in range(4,-1,-1)),(1,)*5,bytes(a))

def with_target(s,g):
    c = Counter(s.col) + Counter(x for x in s.food if x)
    c.subtract(g)
    assert all(x >= 0 for x in c.values())
    return tuple(g)+tuple(sorted(c.elements()))

def root(s,n,g,label,history):
    x,_ = dense_replay(s,n,history,4,200)
    y = oracle(s,n,history,4,200)
    assert x == y and x.status == "ok"
    state_check(n,y.state,g)
    return Root(label,y.state,len(history))

def remaining(f,r):
    assert 0 <= r.t <= f.cap and f.floor <= len(r.s.col)
    return min(f.depth,f.cap-r.t)

def physical_key(f,r):
    return (f.floor, f.depth, remaining(f,r), r.s.body, r.s.food)

def full_key(f,r):
    return physical_key(f,r) + (r.s.col,)

def protected_key(f,r):
    return physical_key(f,r) + (r.s.col[f.floor:],)

def words(depth):
    for h in range(depth+1):
        for p in product(DIR,repeat=h):
            yield "".join(p)

def sig_add(h,rl,word,a,sc):
    v = (rl,word,a.status,a.nsteps,a.state.body,a.state.col,a.state.food.hex(),
         a.feed,a.cuts,a.refused_length,a.old_tail_hits,a.neutral_tail_matches,sc)
    h.update((json.dumps(v,separators=(",",":"))+"\n").encode())

def try_better(best,cost,word):
    return (cost,word) if cost < best[0] else best

def check_family(f):
    named = ("complete", "no_cut_sync", "floor_key")
    mem = {k:{} for k in named}
    work = {k:Counter({x:0 for x in ("requests","literal","step_attempts","hit_exact",
                                      "hit_no_cut","hit_floor","valid_hit","valid_cut_hit",
                                      "refusal_hit")}) for k in named}
    aggregate = Counter({x:0 for x in ("ok","ok_cut","floor","horizon","neck","boundary")})
    by_root = {}
    twins = {}
    eq_pairs = Counter({"all":0,"valid":0,"valid_cut":0,"refused":0})
    hsh = {k:sha256() for k in (*named,"oracle")}
    for r in f.roots:
        rem = remaining(f,r)
        exact,pure,fk = full_key(f,r),physical_key(f,r),protected_key(f,r)
        group = twins.setdefault(fk,{})
        addendum = r.t+10000*prefix_error(r.s,f.target,f.floor)
        best = {k:(oracle_score(r.s,r.t,f.target),"") for k in (*named,"oracle")}
        rr = Counter()
        for w in words(f.depth):
            o = oracle(r.s,f.n,w,f.floor,rem)
            truth = oracle_score(o.state,r.t+o.nsteps,f.target)
            projected = replace(o,state=replace(o.state,col=o.state.col[f.floor:]))
            invariant = (projected,truth-addendum)
            if w in group:
                assert invariant == group[w], ("oracle_quotient_invariance",f.name,r.label,w)
                eq_pairs["all"] += 1
                eq_pairs["valid"] += o.status == "ok"
                eq_pairs["valid_cut"] += o.status == "ok" and bool(o.cuts)
                eq_pairs["refused"] += o.status != "ok"
            else:
                group[w] = invariant
            rr[o.status] += 1
            if o.status == "ok" and o.cuts:
                rr["ok_cut"] += 1
            if o.status == "ok":
                best["oracle"] = try_better(best["oracle"],truth,w)
            sig_add(hsh["oracle"],r.label,w,o,truth)
            for k in named:
                x = work[k]
                x["requests"] += 1
                primary = (exact,w) if k != "floor_key" else (fk,w)
                secondary = (pure,w)
                lookup = mem[k]
                hit = None
                if primary in lookup:
                    got = lookup[primary]
                    hit = "hit_exact" if k != "floor_key" else "hit_floor"
                    if k == "floor_key":
                        got = replace(got,state=replace(got.state,col=r.s.col[:f.floor]+got.state.col[f.floor:]))
                elif k == "no_cut_sync" and secondary in lookup:
                    prior = lookup[secondary]
                    assert not prior.cuts and prior.status != "floor"
                    got = replace(prior,state=replace(prior.state,col=r.s.col+prior.state.col[len(r.s.col):]))
                    hit = "hit_no_cut"
                else:
                    got,ops = dense_replay(r.s,f.n,w,f.floor,rem)
                    x["literal"] += 1; x["step_attempts"] += ops
                    lookup[primary] = got
                    if k == "no_cut_sync" and not got.cuts and got.status != "floor":
                        lookup[secondary] = got
                if hit:
                    x[hit] += 1
                    x["valid_hit"] += got.status == "ok"
                    x["valid_cut_hit"] += got.status == "ok" and bool(got.cuts)
                    x["refusal_hit"] += got.status != "ok"
                sc,_ = dense_score(got.state,r.t+got.nsteps,f.target)
                assert (got,sc) == (o,truth), (f.name,r.label,w,k,got,o,sc,truth)
                sig_add(hsh[k],r.label,w,got,sc)
                if got.status == "ok":
                    best[k] = try_better(best[k],sc,w)
        assert len(set(best.values())) == 1
        by_root[r.label] = {"T":r.t,"h":rem,"best":best["oracle"],
                            "E_F":prefix_error(r.s,f.target,f.floor),
                            "counts":dict(rr)}
        aggregate.update(rr)
    digest = {k:h.hexdigest() for k,h in hsh.items()}
    assert len(set(digest.values())) == 1
    return {"F":f.floor,"depth":f.depth,"T_cap":f.cap,"roots":by_root,
            "engine_work":{k:dict(v) for k,v in work.items()},
            "stop_counts":dict(aggregate),"quotient_oracle_pairs":dict(eq_pairs),
            "trace_sha256":digest["oracle"]}

def witness(r,f,w):
    s,ops = dense_replay(r.s,f.n,w,f.floor,remaining(f,r))
    assert oracle(r.s,f.n,w,f.floor,remaining(f,r)) == s
    c,args = dense_score(s.state,r.t+s.nsteps,f.target)
    assert c == oracle_score(s.state,r.t+s.nsteps,f.target)
    state_check(f.n,s.state,f.target)
    return {"word":w,"status":s.status,"T_accepted_end":args[0],"K":len(s.state.col),
            "errors":args[1],"missing":args[2],"cost":c,"feed":s.feed,
            "cuts":s.cuts,"refused_length":s.refused_length,
            "old_tail_hits":s.old_tail_hits,"neutral_tail_matches":s.neutral_tail_matches}

def run():
    n = 10
    main_items = [((4,2),2),((5,1),3),((5,3),4),((3,9),3)]
    main_items += [((7+i//10,i%10),(2,3,4,1)[i%4]) for i in range(21)]
    si = initial(n,main_items)
    ga = with_target(si,(1,)*5+(2,2,4))
    gb = with_target(si,(1,)*5+(2,3,4))
    assert len(ga) == len(gb) == 30
    pa,pb,sync = "RRDLDRRU","DRURRD","RRRRRUUU"
    a,b = root(si,n,ga,"A",pa+sync),root(si,n,ga,"B",pb+sync)
    a0,b0 = root(si,n,ga,"A-pre",pa),root(si,n,ga,"B-pre",pb)
    ca,cb = root(si,n,ga,"A-cut",pa+sync+"URDL"),root(si,n,ga,"B-cut",pb+sync+"URDL")
    f0 = Fixture("fork",n,ga,7,7,100,(a,b))
    f1 = Fixture("full_equal_control",n,ga,7,3,100,(a,replace(a,label="A-clone")))
    f2 = Fixture("same_head_different_body",n,ga,7,4,100,(a0,b0))
    f3 = Fixture("same_occupied_food_cells_different_colors",n,ga,5,4,100,(ca,cb))
    f4 = Fixture("same_geometry_different_live_tail",n,ga,5,5,100,(a,b))
    f5 = Fixture("unequal_remaining_operation_budget",n,gb,7,7,17,(a,b))
    grid_path = ([(4,c) for c in range(2,10)] + [(5,c) for c in range(9,1,-1)]
                  +[(6,c) for c in range(2,10)] + [(7,9)])
    eitems = [(p,(2,3,4)[i%3]) for i,p in enumerate(grid_path)]
    ei = initial(n,eitems)
    gt = (1,)*5+tuple(co for p,co in eitems)
    ep = "R"*9+"D"+"L"*7+"D"+"R"*6
    late = "DRUR"+ep[2:]
    e1,e2 = root(ei,n,gt,"fast-prefinish",ep),root(ei,n,gt,"slow-prefinish",late)
    f6 = Fixture("exact_terminal_time",n,gt,28,3,40,(e1,e2))
    f7 = Fixture("terminal_at_cap",n,gt,28,3,26,(e1,))
    it,bt = root(ei,n,gt,"initial",""),root(ei,n,gt,"old-tail-approach","RR")
    f8 = Fixture("tail_overlap_boundary_neck",n,gt,5,4,100,(it,))
    assert a.t == 16 and b.t == 14
    assert tuple(divmod(p,n) for p in a.s.body) == ((2,8),(3,8),(4,8),(5,8),(5,7),(5,6),(5,5),(5,4))
    assert full_key(f0,a) != full_key(f0,b)
    assert physical_key(f0,a) == physical_key(f0,b) and protected_key(f0,a) == protected_key(f0,b)
    assert a0.s.body[0] == b0.s.body[0] and a0.s.body != b0.s.body and a0.s.food == b0.s.food
    assert ca.s.body == cb.s.body and ca.s.col == cb.s.col and ca.s.food != cb.s.food
    assert tuple(bool(x) for x in ca.s.food) == tuple(bool(x) for x in cb.s.food)
    assert physical_key(f4,a) == physical_key(f4,b) and protected_key(f4,a) != protected_key(f4,b)
    assert physical_key(f5,a) != physical_key(f5,b)
    assert e1.t == 24 and e2.t == 26 and len(e1.s.col)==len(e2.s.col)==28
    w = {"safe":[witness(r,f0,"UURDDLD") for r in (a,b)],
         "floor_refuses":[witness(r,f0,"URDLD") for r in (a,b)],
         "same_word_outside_floor":[witness(r,f4,"URDLD") for r in (a,b)],
         "budget":[witness(r,f5,"UU") for r in (a,b)],
         "correct_full":[witness(r,f6,"RD") for r in (e1,e2)],
         "correct_full_then_extra":witness(e1,f6,"RDD"),
         "full_wrong":witness(e1,f6,"DRU"),
         "full_at_cap":witness(e1,f7,"RD"),
         "full_plus_one_rejected":witness(e1,f7,"RDD"),
         "head_matches_new_tail_without_cut":witness(it,f8,"RDLU"),
         "move_to_old_tail_legal":witness(bt,replace(f8,depth=7),"UULDDR"),
         "neck":witness(it,f8,"U"),
         "boundary":witness(it,f8,"L")}
    assert [v["cost"] for v in w["safe"]] == [450023,450021]
    assert w["safe"][0]["cuts"] == w["safe"][1]["cuts"] == ((6,7,((38,4),)),)
    assert all(v["status"] == "floor" and v["refused_length"] == 5 and not v["cuts"]
               and v["T_accepted_end"]-r.t == 3 for v,r in zip(w["floor_refuses"],(a,b)))
    assert [v["cost"] for v in w["same_word_outside_floor"]] == [480021,490019]
    assert [v["feed"][-1][2] for v in w["same_word_outside_floor"]] == [2,3]
    assert [v["status"] for v in w["budget"]] == ["horizon","ok"]
    assert (prefix_error(a.s,gb,7),prefix_error(b.s,gb,7)) == (0,2)
    assert a.t+10000*prefix_error(a.s,gb,7) < b.t+10000*prefix_error(b.s,gb,7)
    assert remaining(f5,a) == 1 and remaining(f5,b) == 3
    assert [v["cost"] for v in w["correct_full"]] == [26,28]
    assert all(v["errors"] == v["missing"] == 0 for v in w["correct_full"])
    assert w["correct_full_then_extra"]["cost"] == 27
    assert w["full_wrong"]["cost"] == 20027 and w["full_wrong"]["missing"] == 0
    assert w["full_at_cap"]["cost"] == 26 and w["full_at_cap"]["status"] == "ok"
    assert w["full_plus_one_rejected"]["cost"] == 26 and w["full_plus_one_rejected"]["status"] == "horizon"
    assert w["head_matches_new_tail_without_cut"]["neutral_tail_matches"] == 1
    assert w["head_matches_new_tail_without_cut"]["cuts"] == ()
    assert w["move_to_old_tail_legal"]["status"] == "ok" and w["move_to_old_tail_legal"]["old_tail_hits"] >= 1
    assert w["neck"]["status"] == "neck" and w["boundary"]["status"] == "boundary"
    assert try_better((26,"unchanged_old"),26,"tied_new") == (26,"unchanged_old")
    safe_end = [oracle(r.s,n,"UURDDLD",7,8).state for r in (a,b)]
    ps = [progress(t,ga) for t in safe_end]
    hs = [oracle(t,n,"R",7,1) for t in safe_end]
    assert ps == [6,5] and [j.status for j in hs] == ["ok","ok"]
    assert hs[0].feed == hs[1].feed == ((1,39,3),)
    p_accepts = [len(j.state.col) <= p+3 for j,p in zip(hs,ps)]
    assert p_accepts == [True,False]
    w["p_filter"] = {"p":ps,"legal_feed":[j.feed for j in hs],
                     "new_K":[len(j.state.col) for j in hs],"legacy_local_gate":p_accepts,
                     "can_reuse_legacy_policy_with_floor_key":False}
    result = {f.name:check_family(f) for f in (f0,f1,f2,f3,f4,f5,f6,f7,f8)}
    k0 = result["fork"]["engine_work"]
    assert k0["complete"]["valid_hit"] == 0
    assert k0["no_cut_sync"]["valid_hit"] > 0 and k0["no_cut_sync"]["valid_cut_hit"] == 0
    assert k0["floor_key"]["valid_cut_hit"] > 0
    assert result["fork"]["quotient_oracle_pairs"]["valid_cut"] == k0["floor_key"]["valid_cut_hit"]
    assert result["full_equal_control"]["engine_work"]["complete"]["hit_exact"] > 0
    for nm in ("same_head_different_body","same_occupied_food_cells_different_colors",
               "same_geometry_different_live_tail","unequal_remaining_operation_budget"):
        assert result[nm]["engine_work"]["floor_key"]["hit_floor"] == 0, nm
    assert result["exact_terminal_time"]["roots"]["fast-prefinish"]["best"] == (26,"RD")
    assert result["exact_terminal_time"]["roots"]["slow-prefinish"]["best"] == (28,"RD")
    assert result["terminal_at_cap"]["roots"]["fast-prefinish"]["best"] == (26,"RD")
    print(json.dumps({"status":"pass","scope":"artificial_only_no_wall_no_official_no_solver",
                      "worlds":3,"families":len(result),"candidate_requests_per_arm":
                      sum(v["engine_work"]["complete"]["requests"] for v in result.values()),
                      "families_report":result,"witness":w},indent=2,sort_keys=True))

if __name__ == "__main__":
    run()
