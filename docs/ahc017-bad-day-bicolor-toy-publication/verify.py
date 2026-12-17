#!/usr/bin/env python3
"""Only handcrafted / synthetic graph certificates. No official cases or scoring."""
import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass
from functools import lru_cache
from itertools import combinations
import json
from pathlib import Path

INF = 10**9
ARMS = ("A4", "Bstrong", "Breplay", "Hwork", "C")
CAPS = (-1, 2, 0)


@dataclass(frozen=True)
class Case:
    name: str
    n: int
    d: int
    k: int
    days: tuple
    edges: tuple
    work: tuple
    roots: tuple


def k4(one, swap=False):
    # h/u/v/x: 0/1/2/3. e and f change days; r remains 0.
    edge = ((0, 1, 10, 2), (0, 2, 10, 3), (0, 3, 30, int(not swap)),
            (1, 2, 4, int(swap)), (1, 3, 3, 0), (2, 3, 3, 4))
    return Case(one, 4, 6, 2, (1, 0) if swap else (0, 1), edge,
                (2, 3), ((1,), (0,)) if swap else ((0,), (0,)))


def three_k4(name, sparse):
    # Three independent pairs. Closing f never changes h-x because h-v-x is open
    # on both target days. All h-to-core distances stay the same in the target days.
    edge, work = [], []
    for m in (1, 4, 7):
        edge.extend(((0, m, 10, 2), (0, m+1, 10, 3), (0, m+2, 30, 1),
                     (m, m+1, 4, 0), (m, m+2, 3, 0), (m+1, m+2, 3, 4)))
        work += [len(edge)-4, len(edge)-3]
    sample = (0,) if sparse else tuple(range(1, 10))
    return Case(name, 10, 5, 6, (0, 1), tuple(edge), tuple(work), (sample, sample))


def exact_round_wheel():
    # Core h=0 with 64 wheel vertices. Independent wheel construction days:
    # spokes with an 8-cycle gap in each day, and rim removals with all spokes open.
    wheel = list(k4("unused").edges)
    for z in range(64):
        wheel.append((0, 4+z, 1, 5+z%8))
        wheel.append((4+z, 4+(z+1)%64, 1, 13+z%8))
    return Case("rounded_tie_wheel", 68, 30, 8, (0, 1), tuple(wheel), (2, 3), ((0,), (0,)))


def small_complete(z):
    n = 5+z%4
    k = 3 if z%3 else 2
    raw = list(combinations(range(n), 2))
    m = len(raw)
    rotation = (3*z+1) % m
    nb = (m+k-1)//k
    edge = tuple((u, v, 1+(7*u + 13*v + 5*z+u*v)%17, ((i+rotation)%m)//k)
                 for i, (u, v) in enumerate(raw))
    a = (2*z+1) % (nb-1)
    b = (a+1+(z%2)) % (nb-1)
    if b == a:
        b = (a+1) % (nb-1)
    ja = [i for i, (_u, _v, _w, d) in enumerate(edge) if d == a]
    jb = [i for i, (_u, _v, _w, d) in enumerate(edge) if d == b]
    if z%3 == 1:
        ja = ja[:-1]
    if z%3 == 2:
        jb = jb[1:]
    assert ja and jb
    sa = (0, n-1) if z%2 else (1,)
    sb = (1, n-1) if z%2 else (() if z==4 else (0,))
    return Case(f"small_complete_{z}", n, nb+1, k, (a, b),
                edge, tuple(sorted(ja+jb)), (sa, sb))


def definitions():
    bridge = ((0, 1, 5, 0), (1, 2, 6, 1), (0, 2, 7, 2),
              (2, 3, 4, 0), (3, 4, 5, 3), (2, 4, 6, 4))
    capacities = tuple((u, v, 1+(3*u+5*v)%9, 0 if j==4 else j//2)
                       for j, (u, v) in enumerate(combinations(range(5), 2)))
    return (k4("sample_zero_win"), k4("receiver_reject", True),
            Case("bridge_only", 5, 5, 2, (0, 1), bridge, (1, 3), ((0,), (4,))),
            Case("capacity_and_count", 5, 5, 3, (0, 1), capacities, (1, 2, 3), ((), ())),
            three_k4("six_dense", False), three_k4("six_dense_zero_root", True),
            exact_round_wheel(), *(small_complete(z) for z in range(8)))


NUMERIC = ((0, 16, 20), (10, 16, 20), (12, 16, 20), (14, 16, 20),
           (24, 16, 20), (36, 16, 20), (9312, 68, 30), (9252, 68, 30),
           (29_970_000_000_000_000, 1000, 30), (72, 4, 6), (12, 4, 6))


def points(raw, n, d):
    de = d*n*(n-1)
    q, r = divmod(1000*raw, de)
    return q + (r >= de-r)


def numeric_cutoff(p, n, d):
    # Independent integer monotone inverse from the divmod-based scoring oracle.
    lo, hi = 0, (p+2)*d*n*(n-1)+1
    while lo < hi:
        mid = (lo+hi+1)//2
        if points(mid, n, d) <= p:
            lo = mid
        else:
            hi = mid-1
    return lo


def fixture_file(path):
    fs = definitions()
    ss = [str(len(fs))]
    for t in fs:
        ss.append(" ".join(map(str, (t.name, t.n, t.d, t.k, *t.days, len(t.edges), len(t.work)))))
        ss.extend(" ".join(map(str, e)) for e in t.edges)
        ss.append(" ".join(map(str, t.work)))
        ss.extend(" ".join(map(str, (len(q), *q))) for q in t.roots)
    ss += [str(len(NUMERIC)), *(" ".join(map(str, r)) for r in NUMERIC)]
    path.write_text("\n".join(ss)+"\n", encoding="utf-8")


class Oracle:
    def __init__(self, case):
        self.t = t = case
        self.closed_old = tuple(frozenset(i for i, e in enumerate(t.edges) if e[3]==d)
                                for d in range(t.d))
        self.fixed = tuple(self.closed_old[d]-frozenset(t.work) for d in t.days)
        self.old = sum(1<<j for j, i in enumerate(t.work) if t.edges[i][3] == t.days[0])
        self.full = (1<<len(t.work))-1
        self.old_count = (self.old.bit_count(), (self.full^self.old).bit_count())
        self.base = self.paths(frozenset())
        assert self.connected(frozenset())
        self.other = 0
        raw = 0
        for d in range(t.d):
            co = self.closed_old[d]
            assert len(co)<=t.k and self.connected(co)
            raw += self.loss(co)
            if d not in t.days:
                self.other += self.loss(co)
        self.raw = raw
        self.score = self.p(raw)
        self.root0 = tuple(self.loss(z) for z in self.fixed)
        self.aold, self.bold = [self.closed_old[d] & frozenset(t.work) for d in t.days]

        self.mathematical = {a: self.eval(a) for a in range(self.full+1)
                             if a.bit_count()==self.old_count[0]}
        self.valid = {a: v for a, v in self.mathematical.items() if self.legal_pair(a)}
        assert self.valid[self.old][2:]==(self.raw, self.score)
        self.price = [[self.delta(s, 1<<i) for i in range(len(t.work))] for s in (0,1)]
        self.order = sorted(range(len(t.work)), key=lambda i:
                            (-abs(self.price[0][i]-self.price[1][i]), i))

    def p(self, raw):
        return points(raw, self.t.n, self.t.d)

    @lru_cache(None)
    def paths(self, closed):
        n = self.t.n
        ds = [[INF]*n for _ in range(n)]
        for i in range(n):
            ds[i][i] = 0
        for k, (u,v,w,_) in enumerate(self.t.edges):
            if k not in closed:
                ds[u][v] = min(ds[u][v], w)
                ds[v][u] = min(ds[v][u], w)
        for h in range(n):
            rh = ds[h]
            for row in ds:
                a = row[h]
                if a >= INF:
                    continue
                for v,b in enumerate(rh):
                    if a+b < row[v]:
                        row[v] = a+b
        return tuple(tuple(row) for row in ds)

    def connected(self, closed):
        return INF not in self.paths(closed)[0]

    def loss(self, closed):
        a = self.paths(closed)
        return sum(x-y for ar, br in zip(a,self.base) for x,y in zip(ar,br))

    def close(self, side, mask):
        return self.fixed[side] | frozenset(e for j,e in enumerate(self.t.work) if mask>>j&1)

    def delta(self, side, mask):
        a = self.paths(self.close(side,mask))
        b = self.paths(self.fixed[side])
        return sum(sum(x-y for x,y in zip(a[i], b[i])) for i in self.t.roots[side])

    def legal_pair(self, a):
        co = [self.close(0,a),self.close(1,self.full^a)]
        if any(len(r)>self.t.k or not self.connected(r) for r in co):
            return False
        # Check calendar, not just each residual; move exactly the chosen W.
        ds = [co[self.t.days.index(d)] if d in self.t.days else self.closed_old[d]
              for d in range(self.t.d)]
        if set().union(*ds) != set(range(len(self.t.edges))):
            return False
        used = Counter(i for row in ds for i in row)
        return all(x==1 for x in used.values()) and all(len(r)<=self.t.k for r in ds)

    def eval(self,a):
        x,y = self.loss(self.close(0,a)), self.loss(self.close(1,self.full^a))
        raw = self.other+x+y
        return x,y,raw,self.p(raw)

    def lower(self,a,b):
        return self.other+sum(self.root0)+self.delta(0,a)+self.delta(1,b)

    def tail(self,a,b):
        return {z:v for z,v in self.valid.items() if z&a==a and z&b==0}

    def candidate_order(self, arm):
        def proxy(a):
            return sum(self.price[0 if a>>j&1 else 1][j] for j in range(len(self.t.work)))
        select = [a for a in self.mathematical if
                  arm!="A4" or (a^self.old).bit_count()<=4]
        return sorted(select, key=lambda a:(proxy(a),a))


def il(payload):
    return [] if payload == "-" else list(map(int,payload.split(",")))


def parse(path):
    m,p,o,n,l,r,h,q = {},defaultdict(dict),{},defaultdict(list),defaultdict(list),{}, {},[]
    for line in path.read_text(encoding="utf-8").splitlines():
        typ,*a = line.split("\t")
        if typ == "M":
            assert len(a)==16 and a[0] not in m
            m[a[0]]=(*map(int,a[1:-1]), il(a[-1]))
        elif typ == "P":
            f,j,s,t = a
            assert int(j) not in p[f]
            p[f][int(j)] = (int(s),int(t))
        elif typ=="O":
            f,arm,cap,s = a
            key=(f,arm,int(cap)); assert key not in o
            o[key]=il(s)
        elif typ=="N":
            f,arm,cap,dep,x,y,kind,lower,cur,top = a
            n[f,arm,int(cap)].append((int(dep),int(x),int(y),kind,int(lower),int(cur),int(top)))
        elif typ=="L":
            f,arm,cap,*v=a; assert len(v)==5
            l[f,arm,int(cap)].append(tuple(map(int,v)))
        elif typ=="R":
            f,arm,cap,*v=a; assert len(v)==16
            key=(f,arm,int(cap)); assert key not in r
            vals=[int(w) if i not in (4,6) else il(w) for i,w in enumerate(v)]
            cols=("selected","raw","points","raw_min","raw_opt","point_min","point_opt","leaves",
                  "bound_sssp","score_prune","bridge_test","capacity_prune","count_prune",
                  "bridge_prune","ordered_reach","complete")
            # Compile evidence is checked before any incomplete/malformed row is accepted.
            assert len(cols)==len(vals)
            r[key]=dict(zip(cols,vals))
        elif typ=="H":
            f,cap,*v=a; assert len(v)==3 and (f,int(cap)) not in h
            h[f,int(cap)]=tuple(map(int,v))
        elif typ=="T":
            assert len(a)==5
            q.append(tuple(map(int,a)))
        else:
            raise AssertionError(("unknown record",line))
    return m,p,o,n,l,r,h,q


def result_key(ref, values):
    lows = min(v[2] for v in values.values())
    small = min(v[3] for v in values.values())
    best_raw = sorted(z for z,v in values.items() if v[2]==lows)
    best_score = sorted(z for z,v in values.items() if v[3]==small)
    pick = ref.old if ref.old in best_score else min(best_score,key=lambda z:(values[z][2],z))
    return (pick, *values[pick][2:], lows,best_raw,small,best_score)


def run_certificate(path):
    meta,prices,sorts,nodes,leaves,results,shadow,num = parse(path)
    cases = definitions()
    nc = len(cases)
    assert set(meta)=={c.name for c in cases}
    assert len(results)==nc*len(CAPS)*len(ARMS) and len(shadow)==nc*len(CAPS)
    assert len(sorts)==2*nc*len(CAPS)
    assert set(nodes)=={(t.name,a,c) for t in cases for a in ("Breplay","Hwork","C") for c in CAPS}
    assert set(leaves) <= set(results)
    assert [a[:3] for a in num]==list(NUMERIC)
    for raw,n,d,sc,cap in num:
        assert sc==points(raw,n,d) and cap==numeric_cutoff(sc,n,d)
    assert [q[3] for q in num[:6]]==[0,2,3,3,5,8]
    report,stats,refs = [],Counter(),{}
    for t in cases:
        f=t.name; ref=Oracle(t); refs[f]=ref
        assert meta[f]==(ref.old,ref.raw,ref.score,ref.other,*ref.root0,*map(len,ref.fixed),
                         *ref.old_count,t.n,t.n*t.d,2*t.n,len(t.work)*sum(map(len,t.roots)),ref.order), f
        assert prices[f]=={i:(ref.price[0][i],ref.price[1][i]) for i in range(len(t.work))}
        stats["masks_all"]+=1<<len(t.work)
        stats["calendar_candidates"]+=len(ref.mathematical)
        stats["connected_calendar_candidates"]+=len(ref.valid)
        report.append({"name":f,"W":len(t.work),"old_mask":ref.old,"old_raw":ref.raw,
                       "old_score":ref.score,"calendar":len(ref.mathematical),
                       "legal":len(ref.valid),"restricted_opt":result_key(ref,ref.valid),"arms":{}})
        for cap in CAPS:
            key_a=(f,"A4",cap); ar=results[key_a]
            assert shadow[f,cap]==tuple(ar[v] for v in ("selected","raw","points"))
            assert nodes[f,"C",cap]==nodes[f,"Hwork",cap]
            assert leaves[f,"C",cap]==leaves[f,"Hwork",cap]
            assert results[f,"C",cap]==results[f,"Hwork",cap]
            for arm in ARMS:
                key=(f,arm,cap)
                a=results[key]; vals={ref.old:ref.valid[ref.old]}
                lk=leaves[key]
                lset=[row[0] for row in lk]
                assert len(lset)==len(set(lset))
                for mask, *measured in lk:
                    assert mask!=ref.old and tuple(measured)==ref.valid[mask]
                    vals[mask]=tuple(measured)
                assert a["leaves"]==len(lk)
                (select,raw,ps,rv,rt,pv,pt)=result_key(ref,vals)
                assert (a["selected"],a["raw"],a["points"],a["raw_min"],a["raw_opt"],
                        a["point_min"],a["point_opt"])==(select,raw,ps,rv,rt,pv,pt), (f,arm,cap)
                if cap>=0:
                    assert a["leaves"]<=cap
                if cap==0:
                    assert select==ref.old
                if cap<0:
                    assert a["complete"]
                if arm in ("A4","Bstrong"):
                    cand = ref.candidate_order(arm)
                    assert sorts[key]==cand
                    legal = [z for z in cand if z in ref.valid and z!=ref.old]
                    assert lset==legal if cap<0 else lset==legal[:cap]
                    assert bool(a["complete"])==(cap<0 or len(legal)<=cap)
                    if cap<0:
                        exp = {z:ref.valid[z] for z in cand if z in ref.valid}
                        assert result_key(ref,exp)==result_key(ref,vals)
                    assert not any(a[z] for z in ("bound_sssp","score_prune","bridge_test",
                                                   "capacity_prune","count_prune","bridge_prune"))
                else:
                    seen_leaf=[]; ct=Counter(); live=ref.score; live_seen=0; bss=0
                    local_nodes=nodes[key]
                    assert local_nodes and local_nodes[0][:3]==(0,0,0)
                    assert len({(dep,A,B) for dep,A,B,*_ in local_nodes})==len(local_nodes)
                    visited=set()
                    for depth,x,y,kind,lower,inc,top in local_nodes:
                        ct[kind]+=1
                        assert inc==live and top==numeric_cutoff(live,t.n,t.d)
                        assert x&y==0 and (x|y)==sum(1<<z for z in ref.order[:depth])
                        cand = ref.tail(x,y)
                        pi = 1<<ref.order[depth-1] if depth else 0
                        if depth:
                            assert (depth-1,x&~pi,y&~pi) in visited
                        left=len(t.work)-depth
                        nx,ny=x.bit_count(),y.bit_count()
                        free=(t.k-len(ref.fixed[0])-nx, t.k-len(ref.fixed[1])-ny)
                        violates_k = min(free)<0 or left>sum(free)
                        violates_count = (nx>ref.old_count[0] or ny>ref.old_count[1]
                                          or nx+left<ref.old_count[0] or ny+left<ref.old_count[1])
                        if kind=="capacity":
                            assert violates_k and lower == -1 and not cand
                        elif kind=="old_count":
                            assert not violates_k and violates_count and lower==-1 and not cand
                        elif kind=="bridge":
                            assert depth>0 and not violates_k and not violates_count and lower==-1 and not cand
                            side=0 if x&pi else 1
                            j=ref.order[depth-1]
                            u,v,*_ = t.edges[t.work[j]]
                            mask=(x,y)[side]
                            assert ref.paths(ref.close(side,mask&~pi))[u][v]<INF
                            assert ref.paths(ref.close(side,mask))[u][v]==INF
                        else:
                            assert not violates_k and not violates_count
                            assert all(ref.connected(ref.close(s,zz)) for s,zz in enumerate((x,y)))
                            if arm=="Breplay":
                                assert kind!="bound" and lower==-1
                            else:
                                assert lower==ref.lower(x,y)
                                if depth:
                                    bss += len(t.roots[0 if x&pi else 1])
                                if cand:
                                    assert lower<=min(v[2] for v in cand.values()),(f,x,y,lower,cand)
                                if kind=="bound":
                                    assert lower>top
                                    assert all(v[3]>live for v in cand.values()),(f,x,y)
                                else:
                                    assert lower<=top
                            if kind=="visit":
                                assert left>0
                                visited.add((depth,x,y))
                            if kind=="old":
                                assert left==0 and x==ref.old
                            if kind=="leaf":
                                assert left==0 and x!=ref.old and len(cand)==1
                                assert lk[live_seen][0] == x
                                live=min(live,lk[live_seen][-1]); live_seen+=1
                                seen_leaf.append(x)
                            if kind=="stop":
                                assert left==0 and x!=ref.old and cap>=0 and live_seen==cap
                    assert seen_leaf==lset
                    assert bool(a["complete"]) == (ct["stop"]==0)
                    assert ct["stop"]<=1 and a["bound_sssp"]==bss and a["ordered_reach"]==0
                    assert a["score_prune"]==ct["bound"] and a["bridge_prune"]==ct["bridge"]
                    assert a["capacity_prune"]==ct["capacity"] and a["count_prune"]==ct["old_count"]
                    assert a["bridge_test"]==len(local_nodes)-1-ct["capacity"]-ct["old_count"]
                    stats["node_records"]+=len(local_nodes)
                    stats["score_prunes"]+=ct["bound"]
                    stats["bridge_prunes"]+=ct["bridge"]
                    stats["capacity_prunes"]+=ct["capacity"]
                    stats["count_prunes"]+=ct["old_count"]
                    if cap==-1:
                        assert result_key(ref,ref.valid)==result_key(ref,vals)
                        if arm=="Breplay":
                            assert set(vals)==set(ref.valid)
                stats["evaluated_leaf_records"]+=len(lk)
                if arm=="C":
                    stats["candidate_exact_all_points"]+=a["leaves"]
                    stats["candidate_exact_dijkstra"]+=2*t.n*a["leaves"]
                report[-1]["arms"][f"{arm}:{cap}"]=a
        assert results[f,"C",-1]["point_min"]==min(q[3] for q in ref.valid.values())
        assert results[f,"C",-1]["leaves"]<=results[f,"Breplay",-1]["leaves"]
    wf=refs["sample_zero_win"]; before=wf.old; after=wf.full^before
    dv=tuple(wf.valid[after][i]-wf.valid[before][i] for i in range(3))
    assert dv==(-64,4,-60)
    assert tuple(wf.delta(s,[after,wf.full^after][s])-wf.delta(s,[before,wf.full^before][s])
                 for s in (0,1))==(0,0)
    assert results["sample_zero_win","C",-1]["selected"]==after
    rf=refs["receiver_reject"]; before=rf.old; after=rf.full^before
    reverse=tuple(rf.valid[after][i]-rf.valid[before][i] for i in range(3))
    assert reverse==(-4,64,60)
    assert rf.delta(0,after)-rf.delta(0,before)==-2
    assert rf.delta(1,rf.full^after)-rf.delta(1,rf.full^before)==0
    assert results["receiver_reject","C",-1]["selected"]==before
    bf=refs["bridge_only"]; bad=bf.full^bf.old
    assert bad in bf.mathematical and bad not in bf.valid
    assert bf.paths(frozenset({bf.t.work[0]}))[1][2]<INF
    assert results["bridge_only","C",-1]["bridge_prune"]>=1
    assert results["capacity_and_count","C",-1]["capacity_prune"]>=1
    assert results["capacity_and_count","C",-1]["count_prune"]>=1
    rd=refs["rounded_tie_wheel"]; best=rd.full^rd.old
    assert (rd.raw,rd.valid[best][2],rd.score,rd.valid[best][3])==(9312,9252,68,68)
    assert results["rounded_tie_wheel","C",-1]["selected"]==rd.old
    assert results["rounded_tie_wheel","C",-1]["raw_opt"]==[best]
    assert results["rounded_tie_wheel","C",-1]["point_opt"]==sorted([best,rd.old])
    sx=refs["six_dense"]
    ra,rc=(results["six_dense",k,-1] for k in ("A4","C"))
    assert (ra["raw_min"]-sx.raw,rc["raw_min"]-sx.raw)==(-120,-180)
    assert rc["leaves"]<results["six_dense","Breplay",-1]["leaves"]
    assert results["six_dense_zero_root","C",-1]["leaves"]==results["six_dense_zero_root","Breplay",-1]["leaves"]
    assert stats["score_prunes"]>0
    totals={}
    for cap in CAPS:
        totals[str(cap)]={}
        for arm in ARMS:
            rr=[results[t.name,arm,cap] for t in cases]
            totals[str(cap)][arm]={"complete":sum(z["complete"] for z in rr),
                                  **{x:sum(z[x] for z in rr) for x in ("leaves","bound_sssp",
                                      "score_prune","bridge_test","capacity_prune",
                                      "count_prune","bridge_prune","ordered_reach")},
                                  "leaf_dijkstra":sum(2*t.n*z["leaves"] for t,z in zip(cases,rr))}
    old6={z:{"full":results["six_dense",z,-1],"quota2":results["six_dense",z,2]}
          for z in ARMS}
    return {"scope":"synthetic only; no scoring or timing of the real task",
            "fixtures":nc,"arm_outputs":len(results),"numeric_rounding":len(NUMERIC),
            "audit":dict(sorted(stats.items())),"totals":totals,
            "witness":{"sample_zero":dv,"recipient":reverse,
                       "rounded_tie":[9312,9252,68,68],"six_dense":old6},
            "records":report}


def main():
    p=argparse.ArgumentParser()
    g=p.add_mutually_exclusive_group(required=True)
    g.add_argument("--write-fixtures",type=Path)
    g.add_argument("--verify",type=Path)
    a=p.parse_args()
    if a.write_fixtures:
        fixture_file(a.write_fixtures)
    else:
        print(json.dumps(run_certificate(a.verify), indent=2, ensure_ascii=False))


if __name__=="__main__":
    main()
