"""Primary method: incidence lists -> graph DFS -> active edge-ID corridor walk."""
from collections import Counter
import hashlib
import json
import re

def require(ok, label):
    if not ok:
        raise ValueError(label)

def parse_shape(raw, schedule, sealed):
    def line_ints(line, arity):
        items = line.split()
        require(len(items) == arity and all(re.fullmatch(rb"[+-]?[0-9]+", x) for x in items),
                "bad input line arity/integer")
        return tuple(int(b) for b in items)
    rec = raw.splitlines()
    require(bool(rec), "empty input")
    n,m,d,cap = line_ints(rec[0],4)
    require([n,m,d,cap] == [sealed[x] for x in ("N","M","D","K")], "header identity")
    require(n > 0 and m >= 0 and d >= 3 and cap > 0 and len(rec) == 1+m+n, "input shape")
    edges = []
    for line in rec[1:m+1]:
        u,v,w = line_ints(line,3)
        require(1 <= u <= n and 1 <= v <= n and u != v and 0 < w <= 2**31-1, "edge domain")
        edges.append((u-1,v-1))
    for line in rec[m+1:]:
        x,y = line_ints(line,2)
        require(-(2**31) <= x < 2**31 and -(2**31) <= y < 2**31, "coordinate domain")
    assignment = line_ints(schedule,m)
    require(all(1 <= day <= d and val <= cap for day,val in Counter(assignment).items()), "schedule legality")
    return n, edges, assignment

def partition(n, edges, assignment, day):
    require(n>0 and len(edges)==len(assignment), "graph shape")
    active = {e for e in range(len(edges)) if day == 0 or assignment[e] != day}
    incident = [[] for _ in range(n)]
    for eid,(a,b) in enumerate(edges):
        if eid in active:
            incident[a].append((eid,b))
            incident[b].append((eid,a))
    counts = [len(a) for a in incident]
    require(sum(counts)==2*len(active), "incidence count")
    comp, pieces = [-1]*n, []
    for root in range(n):
        if comp[root] >= 0:
            continue
        comp[root] = len(pieces)
        seen, stack = [], [root]
        while stack:
            u=stack.pop()
            seen.append(u)
            for _,v in incident[u]:
                if comp[v] == -1:
                    comp[v]=comp[root]
                    stack.append(v)
        pieces.append(sorted(seen))
    result, e_done, in_done = [], set(), set()
    next_scans, start_scans = 0, 0
    for ci,vs in enumerate(pieces):
        ports = {v for v in vs if counts[v]!=2}
        anchor = None
        if not ports:
            anchor = vs[0]
            ports = {anchor}
        chains = []
        for a in sorted(ports):
            for eid,b in incident[a]:
                start_scans+=1
                if eid in e_done:
                    continue
                end, last, body, ids = b, eid, [], [eid]
                e_done.add(eid)
                while end not in ports:
                    require(comp[end]==ci and counts[end]==2 and end not in in_done, "interior ownership")
                    in_done.add(end)
                    body.append(end)
                    links=incident[end]
                    next_scans+=len(links)
                    options=[(i,to) for i,to in links if i!=last]
                    require(len(options)==1, "not a degree-2 continuation")
                    last,end=options[0]
                    require(last not in e_done, "edge ownership")
                    e_done.add(last)
                    ids.append(last)
                require(comp[end]==ci and (anchor is None or a==end==anchor), "port termination")
                marker="cycle" if anchor is not None else ("ear" if a==end else "ordinary")
                chains.append((min(a,end),max(a,end),marker,tuple(sorted(body)),tuple(sorted(ids))))
        local_edges = sum(counts[v] for v in vs)
        require(local_edges%2==0 and sum(len(t[4]) for t in chains)==local_edges//2, "component edge count")
        require(len(vs)==len(ports)+sum(len(t[3]) for t in chains), "component vertex count")
        require(anchor is None or len(chains)==1, "pure cycle must be one chain")
        work = summarize(vs, ports, anchor, sorted(chains))
        require(work["m"]==local_edges//2, "summarized edges")
        result.append(work)
    require(e_done==active and n==sum(v["p"] for v in result)+len(in_done), "global partition")
    require(next_scans+start_scans==2*len(active), "one corridor scan per incidence")
    return build_row(n, len(edges), day, counts, result), {
        "activated_edge_id_checks":len(edges), "incidences_built":2*len(active),
        "dfs_vertex_visits":n, "dfs_incidences_checked":2*len(active),
        "start_incidences_checked":start_scans, "interior_incidences_checked":next_scans}

def hash_shapes(chains):
    return hashlib.sha256(json.dumps(chains,separators=(",",":"),ensure_ascii=True).encode()).hexdigest()

def summarize(vs, ports, anchor, chains):
    n, p = len(vs), len(ports)
    ks=list(map(lambda c:len(c[3]),chains))
    m=sum(len(c[4]) for c in chains)
    require(all(len(c[4])==len(c[3])+1 for c in chains), "chain edge length")
    k=sum(ks); C=sum(t>0 for t in ks)
    demand=Counter()
    core=set()
    for a,b,tag,interior,ids in chains:
        if a!=b:
            core.add((a,b))
        if interior:
            demand[(a,b)]+=len(interior)
    B, H=len(demand),len(core)
    buckets=sorted(demand.values(),reverse=True)
    require(H<=m-k and B<=C<=k and sum(buckets)==k and n==p+k, "chain frontier identities")
    typ=Counter(t[2] for t in chains)
    fan=Counter(v for pair in demand for v in set(pair))
    return {
        "component_min":vs[0], "n":n, "m":m, "p":p, "interior":k,
        "nonempty_chains":C,"buckets":B,"core_edges":H,"pure_cycle":int(anchor is not None),
        "ears":typ["ear"],"ordinary":typ["ordinary"],"chains":len(chains),
        "chain_interiors_0_1_2_3plus":[ks.count(0),ks.count(1),ks.count(2),sum(x>=3 for x in ks)],
        "k_max":max(ks,default=0), "bucket_sizes_desc":buckets,
        "max_port_bucket_incidence":max(fan.values(),default=0),
        "ports_sha256":hash_shapes(sorted(ports)),"chain_partition_sha256":hash_shapes(chains),
        "p_squared":p*p,
        "R":2*m*n,"H":2*H*p,"X":p*B+B*(B-1)//2,
        "port_bucket_visits":p*B,"bucket_pairs":B*(B-1)//2,
        "buckets_cross_sweep_upper":max(0,B-1)*k,
        "chains_cross_sweep_upper":max(0,C-1)*k,
        "bucket_mergesort_compare_upper":sum(s*(s-1).bit_length() for s in buckets),
        "port_bucket_bisect_steps_upper":p*sum(s.bit_length() for s in buckets),
        "port_chain_bisect_steps_upper":p*sum(s.bit_length() for s in ks)}

FIELDS=("n","m","p","interior","nonempty_chains","buckets","core_edges","pure_cycle","ears",
        "ordinary","chains","p_squared","R","H","X","port_bucket_visits","bucket_pairs",
        "buckets_cross_sweep_upper","chains_cross_sweep_upper","bucket_mergesort_compare_upper",
        "port_bucket_bisect_steps_upper","port_chain_bisect_steps_upper")
def build_row(n,m,day,counts,pieces):
    s={k:sum(v[k] for v in pieces) for k in FIELDS}
    require(s["n"]==n and s["m"]<=m and s["m"]*2==sum(counts), "day totals")
    ks=[sum(q["chain_interiors_0_1_2_3plus"][i] for q in pieces) for i in range(4)]
    buckets=sorted((t for q in pieces for t in q["bucket_sizes_desc"]),reverse=True)
    return s | {
        "day":day, "S":s["R"]-s["H"], "closed_edges":m-s["m"],
        "components":len(pieces),"isolated":counts.count(0),
        "disconnected_pairs":(n*(n-1)-sum(v["n"]*(v["n"]-1) for v in pieces))//2,
        "degree_0_1_2_3_4plus":[counts.count(k) for k in range(4)]+[sum(d>=4 for d in counts)],
        "chain_interiors_0_1_2_3plus":ks, "two_edges_chain_num":ks[1],
        "two_edges_chain_den":s["chains"],"longest_chain_edges":max((q["k_max"] for q in pieces),default=0)+int(s["chains"]>0),
        "largest_buckets_top5":buckets[:5], "bucket_top5_interior_num":sum(buckets[:5]),
        "bucket_top5_interior_den":s["interior"],"per_component":pieces}
