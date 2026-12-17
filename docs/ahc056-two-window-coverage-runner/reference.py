#!/usr/bin/env python3
"""Independent AHC056 structural evidence check. Does not run a solver or scorer."""
import argparse
import bisect
from collections import defaultdict, deque
import itertools
import json
from pathlib import Path

DIR = "UDLRS"


def parsed_input(path, fake=False):
    it = iter(Path(path).read_text().split())
    n, k, T = (int(next(it)) for _ in range(3))
    assert (2 if fake else 10) <= n <= 20 and (2 if fake else n) <= k <= n*n and T >= 1
    vertical = [next(it) for _ in range(n)]
    horizontal = [next(it) for _ in range(n-1)]
    assert all(len(s) == n-1 and set(s) <= {"0", "1"} for s in vertical)
    assert all(len(s) == n and set(s) <= {"0", "1"} for s in horizontal)
    goals = []
    for _ in range(k):
        i, j = int(next(it)), int(next(it))
        assert max(i, j) < n and min(i, j) >= 0
        goals.append(i*n+j)
    assert len(goals) == len(set(goals)) and next(it,None) is None
    adj = []
    for p in range(n*n):
        i, j = divmod(p,n)
        adj.append([
            p-n if i and horizontal[i-1][j] == '0' else p,
            p+n if i+1<n and horizontal[i][j] == '0' else p,
            p-1 if j and vertical[i][j-1] == '0' else p,
            p+1 if j+1<n and vertical[i][j] == '0' else p,
            p,
        ])
    def from_one(x):
        d = {x:0}
        pending = deque([x])
        while pending:
            p = pending.popleft()
            for y in adj[p]:
                if y not in d: d[y] = d[p]+1; pending.append(y)
        return d
    assert len(from_one(goals[0])) == n*n
    legs = [from_one(a)[b] for a,b in zip(goals,goals[1:])]
    arrivals = list(itertools.accumulate(legs,initial=0))
    assert arrivals[-1] <= T <= 2*arrivals[-1]
    return n,k,T,adj,goals,arrivals


def parsed_parent(path,n,T):
    it = iter(Path(path).read_text().split())
    C,Q,M = (int(next(it)) for _ in range(3))
    assert 1<=C<=n**4 and 1<=Q<=n**4 and 0<=M<=T
    initial = tuple(int(next(it)) for _ in range(n*n))
    assert all(0<=c<C for c in initial)
    table={}
    for _ in range(M):
        c,q,a,s = (int(next(it)) for _ in range(4))
        d = next(it)
        assert 0<=c<C and 0<=a<C and 0<=q<Q and 0<=s<Q and d in tuple(DIR)
        assert (c,q) not in table
        table[c,q]=(a,s,DIR.index(d))
    assert next(it,None) is None
    return C,Q,initial,table


def trace(f,p):
    n,k,T,adj,goals,arrivals = f
    C,Q,initial,table = p
    board=list(initial)
    pos,q,k_seen=goals[0],0,1
    result=[]
    hits=[0]
    for t in range(T):
        if k_seen == k: break
        key=(board[pos],q)
        if key not in table: break
        a,next_q,d = table[key]
        nex=adj[pos][d]
        after=k_seen+(nex==goals[k_seen])
        result.append([t,pos,nex,*key,a,next_q,d,k_seen,after])
        board[pos]=a
        pos,q=nex,next_q
        if after!=k_seen: hits.append(t+1)
        k_seen=after
    status="incomplete" if k_seen != k else "shortest" if hits==arrivals else "legal_nonshortest"
    return status,result,hits


def supports(events):
    out = defaultdict(dict)
    for t,p,np,c,q,a,s,d,k,nk in events:
        if c not in out[q]: out[q][c]=((a,s,d),[])
        art,ts=out[q][c]
        assert art==(a,s,d)
        ts.append(t)
    return out


def conflicts(obs,i,j):
    a,b=obs.get(i,{}),obs.get(j,{})
    ret=[]
    for c in sorted(a.keys() & b.keys()):
        ra,ta=a[c]; rb,tb=b[c]
        # Check equality in representatives without relabeling all larger numbers.
        x=(ra[0],i if ra[1]==j else ra[1],ra[2])
        y=(rb[0],i if rb[1]==j else rb[1],rb[2])
        if x!=y: ret.append((ta,tb))
    return ret


def inside(t, windows):
    return any(a<=t<b for a,b in windows)


def verify_cover(cs,X,w,gap,windows):
    ws=sorted(tuple(p) for p in windows)
    assert 1<=len(ws)<=2
    for a,b in ws: assert 0<=a<b<=X and b-a<=w
    if len(ws)>1: assert ws[0][1]+gap<=ws[1][0]
    assert all(any(all(inside(t,ws) for t in side) for side in pair) for pair in cs)
    return tuple(ws)


def brute_geom(cs,X,w,gap):
    intervals = [(a,b) for a in range(X) for b in range(a+1,min(a+w,X)+1)]
    # Independent bit-set oracle: all small interval pairs, no pivot/extension rules.
    sides = [(sum(1<<t for t in a),sum(1<<t for t in b)) for a,b in cs]
    bits = [(a,b,((1<<(b-a))-1)<<a) for a,b in intervals]
    def ok(mask):
        return all((x&mask)==x or (y&mask)==y for x,y in sides)
    one=any(ok(x) for a,b,x in bits)
    two=False
    for a,b,x in bits:
        if any(b+gap<=c and ok(x|y) for c,d,y in bits):
            two=True; break
    return (one,two)


class OracleCap(Exception):
    pass


def range_oracle(cs,X,w,gap,kmax,budget):
    """Distinct exact algorithm: grow the minimal spans of selected endpoints; capped."""
    memo={}
    def dfs(ws):
        if ws in memo:return memo[ws]
        if not budget[0]: raise OracleCap()
        budget[0]-=1
        bad=None
        for a,b in cs:
            x=next((t for t in a if not inside(t,ws)),None)
            y=next((t for t in b if not inside(t,ws)),None)
            if x is not None and y is not None:
                bad=x,y
                break
        if bad is None:
            ans = kmax==1 or len(ws)==2 or (
                not ws and X>=gap+2) or (
                len(ws)==1 and (ws[0][0]>gap or X-ws[0][1]>gap))
            memo[ws]=ans
            return ans
        for v in bad:
            options=[]
            for m,(a,b) in enumerate(ws):
                expanded=(min(v,a),max(v+1,b))
                if expanded[1]-expanded[0]<=w:
                    options.append(tuple(sorted(ws[:m]+ws[m+1:]+(expanded,))))
            if len(ws)<kmax:options.append(tuple(sorted((*ws,(v,v+1)))))
            for nxt in options:
                if len(nxt)==2 and nxt[0][1]+gap>nxt[1][0]:continue
                if dfs(nxt):
                    memo[ws]=True
                    return True
        memo[ws]=False
        return False
    return dfs(())


def coverage_screen(cs,w):
    lb=sum(min(len(x),len(y)) for x,y in cs)
    def too_many(a):
        start=0
        for _ in range(2):
            if start==len(a):return False
            start=bisect.bisect_left(a,a[start]+w,start+1)
        return start!=len(a)
    if not cs:return ("e0_pairs",lb)
    if lb>2*w:return ("rejected_L48",lb)
    if any(too_many(a) and too_many(b) for a,b in cs):return ("rejected_support",lb)
    return ("eligible_pairs",lb)


def dag_positions(adj,milestones,w,old_pos):
    """Forward/backward exact reachable time layers, no source/goal distance pruning."""
    a,b=w
    fixed={a:old_pos[a], b:old_pos[b]}
    fixed.update({t:old_pos[t] for t in milestones if a<t<b})
    forward={a:{old_pos[a]}}
    for t in range(a+1,b+1):
        acc={v for p in forward[t-1] for v in adj[p][:4] if v!=p}
        forward[t]=acc&{fixed[t]} if t in fixed else acc
    assert old_pos[b] in forward[b]
    good={b:{old_pos[b]}}
    for t in range(b-1,a-1,-1):
        good[t]={p for p in forward[t] if any(v!=p and v in good[t+1] for v in adj[p][:4])}
        assert old_pos[t] in good[t]
    return good


def audit(input_path,old_path,candidate,fake=False):
    try:
        f=parsed_input(input_path,fake)
    except (OSError,StopIteration,AssertionError,ValueError):
        assert candidate=={"replay_status":"input_invalid"}
        return {"status":"matched_input_invalid"}
    try:
        p=parsed_parent(old_path,f[0],f[2])
    except (OSError,StopIteration,AssertionError,ValueError):
        assert candidate=={"replay_status":"parent_invalid"}
        return {"status":"matched_parent_invalid"}
    replay,events,arrivals=trace(f,p)
    assert candidate["replay_status"]==replay
    assert candidate["trace"]==events and candidate["arrivals"]==arrivals
    assert [candidate[k] for k in ("N","K","T","X","C","Q")]==[f[0],f[1],f[2],f[-1][-1],p[0],p[1]]
    if replay!="shortest":
        assert "attempted_pairs" not in candidate
        return {"status":"matched_"+replay,"events":len(events)}
    X=f[-1][-1]; C,Q=p[:2]
    w=candidate["width"]; gap=candidate["gap"]
    assert 1<=w<=24 and (fake or w==24) and gap==1
    assert candidate["total_pairs"]==Q*(Q-1)//2
    visited=min(candidate["total_pairs"],1000000//C)
    assert candidate["visited_pairs"]==visited and candidate["work_pair_colour"]==visited*C
    assert bool(candidate["pair_screen_complete"])==(visited==candidate["total_pairs"])
    obs=supports(events)
    rank=[]
    nc=0
    counts={"e0_pairs":0,"eligible_pairs":0,"rejected_L48":0,"rejected_support":0}
    min_lb=-1
    COMPLETE_SCREEN=visited<=30000
    if COMPLETE_SCREEN:
        for i,j in itertools.islice(itertools.combinations(range(Q),2),visited):
            cs=conflicts(obs,i,j)
            typ,Lb=coverage_screen(cs,w)
            counts[typ]+=1; nc+=1
            if cs:min_lb=Lb if min_lb<0 else min(Lb,min_lb)
            if typ=="eligible_pairs":rank.append((Lb,len(cs),i,j))
        assert nc==visited and all(candidate[key]==value for key,value in counts.items())
        assert candidate["edit_lb_min"]==min_lb
        rank.sort()
    else:
        assert sum(candidate[key] for key in counts)==visited
    old_pos=[e[1] for e in events]+[events[-1][2]]
    by_cell=defaultdict(list)
    for e in events:by_cell[e[1]].append(e[0])
    cache={}
    def dag(w):
        if w not in cache:cache[w]=dag_positions(f[3],f[-1],w,old_pos)
        return cache[w]
    seen=set()
    summary=dict(full_1win_true=0,full_2win_true=0,exact_geometry_no=0,two_required=0,
                 tested_window_pairs=0,bridge_add=0,bridge_drop=0)
    sf=sg=sl=False
    positive=exact=ref_unknown=0
    # A negative whose separate oracle exhausts work remains "not independently resolved";
    # C++'s own completed geometric search is not confused with its budget-limited results.
    local_budget=[8000]
    aps=candidate["attempted_pairs"]
    assert len(aps)<=32 and len(aps)<=candidate["eligible_pairs"]
    if COMPLETE_SCREEN:
        got=[(x["lb"],x["conflicts"],x["i"],x["j"]) for x in aps]
        assert got==rank[:len(got)]
        if len(aps)<min(32,len(rank)):assert candidate["geometry_capped"]
    for row in aps:
        i,j=row["i"],row["j"]
        assert 0<=i<j<Q and (i,j) not in seen
        seen.add((i,j))
        cs=conflicts(obs,i,j)
        assert cs and len(cs)==row["conflicts"]
        assert coverage_screen(cs,w)==("eligible_pairs",row["lb"])
        computed=[]
        for kind,kmax in (("one",1),("two",2)):
            verdict=row[kind]; cert=row[kind+"_certificate"]
            assert verdict in ("yes","no","unknown")
            if verdict=="yes":
                assert cert is not None
                verify_cover(cs,X,w,gap,[cert] if kmax==1 else cert)
                positive+=1
            else:
                assert cert is None
                assert (verdict=="no")==bool(row["geometry_completed"])
                if verdict=="no":
                    try:
                        assert not range_oracle(cs,X,w,gap,kmax,local_budget), ("wrong exact negative",i,j,kmax)
                        exact+=1
                    except OracleCap:
                        ref_unknown+=1
            computed.append(verdict)
        one,two=computed
        summary["full_1win_true"]+=one=="yes"
        summary["full_2win_true"]+=two=="yes"
        summary["exact_geometry_no"]+=two=="no"
        summary["two_required"]+=(one=="no" and two=="yes")
        sg|=two=="yes"
        local=set()
        assert len(row["witnesses"])<=12
        for v in row["witnesses"]:
            windows=verify_cover(cs,X,w,gap,v["windows"])
            assert two=="yes" and windows not in local
            local.add(windows); positive+=1
            a,b=windows
            A,B=dag(a),dag(b)
            forks=sum(any(len(day)>1 for day in D.values()) for D in (A,B))
            expected=[]
            for t in range(*a):
                if len(A[t])<2:continue
                for pos in A[t]:
                    ts=by_cell[pos]
                    idx=bisect.bisect_right(ts,t)
                    if idx<len(ts) and inside(ts[idx],[b]):
                        expected.append([int(pos==old_pos[t]),t,ts[idx],pos])
            adds=sum(x[0]==0 for x in expected)
            drops=len(expected)-adds
            assert (forks,adds,drops,sorted(expected))==(v["fork"],v["add"],v["drop"],v["links"])
            sf|=forks>0; sl|=bool(expected)
            summary["bridge_add"]+=adds; summary["bridge_drop"]+=drops
            summary["tested_window_pairs"]+=1
    assert candidate["geometry_unknown"]==candidate["eligible_pairs"]-summary["full_2win_true"]-summary["exact_geometry_no"]
    assert candidate["geometry_capped"]==bool(aps and not aps[-1]["geometry_completed"])
    assert candidate["work_geo_start"]<=100000
    assert candidate["work_occurrence_touches"]+candidate["work_witness_reads"]<=1200000
    assert candidate["work_dag_edges"]<=2000000
    assert (candidate["G_case"],candidate["F_case"],candidate["L_case"])==(sg,sf,sl)
    assert not sl or sf
    assert all(candidate[x]==v for x,v in summary.items())
    return {"status":"all_positives_match","events":len(events),"certificates":positive,"negative_reverified":exact,
            "negative_reference_unknown":ref_unknown,"screen_reference":"match" if COMPLETE_SCREEN else "capped"}


def main():
    p=argparse.ArgumentParser()
    p.add_argument("input")
    p.add_argument("old")
    p.add_argument("geometry_json")
    p.add_argument("--fixture",action="store_true")
    a=p.parse_args()
    candidate=json.loads(Path(a.geometry_json).read_text())
    print(json.dumps(audit(a.input,a.old,candidate,a.fixture),sort_keys=True))


if __name__=="__main__":
    main()
