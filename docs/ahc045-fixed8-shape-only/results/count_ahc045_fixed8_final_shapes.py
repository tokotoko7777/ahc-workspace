#!/usr/bin/env python3
"""Shape-only readback of the eight frozen AHC045 final forests.

Only exactly allowlisted inner .out.gz bodies are opened. Everything before
the final marker is opaque checksum material and is never retained or parsed.
No test input, log, rectangles, coordinates, responses, or solver is used.
"""
import argparse
from collections import Counter
import gzip
import hashlib
import io
import itertools
import json
import math
import os
from pathlib import Path
import re
import tarfile

ARCHIVE_HASH="b481ab2fd340ff60b11e0c9e4795f6e69335109daa927e9497fa1b2d43521688"
ROSTER_HASH="ac46f38b9125c7450820bfdcfd629cbdbe705469f663c73571d9de7943342639"
SOURCE_HASH="6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db"
BINARY_HASH="3a7c148c19a90430941dc8fa7c35b04c01d818382531742faa2136a8ac74967d"
COMPRESSED_CAP=8*1024*1024
STDOUT_CAP=2*1024*1024
N=800
SHA=re.compile(r"^[a-f0-9]{64}$")
CITY=re.compile(rb"^[0-9]{1,3}$")
CASE=re.compile(r"^[0-9]{4}$")

class Reject(Exception):
    pass

def demand(test, why):
    if not test:
        raise Reject(why)

def hash_bytes(buf):
    return hashlib.sha256(buf).hexdigest()

def ints(line):
    ts=line.split()
    demand(bool(ts) and all(CITY.fullmatch(s) for s in ts),"bad_final_integer_line")
    vals=tuple(map(int,ts))
    demand(all(x<N for x in vals),"out_of_range_final_city")
    return vals

def components(adj, root):
    found={root}
    frontier=[root]
    for x in frontier:
        for y in adj[x]:
            if y not in found:
                found.add(y)
                frontier.append(y)
    return found

def parse_final(lines,M):
    all_seen=set()
    forest=[]
    at=0
    for _ in range(M):
        demand(at<len(lines),"missing_final_group")
        seq=ints(lines[at])
        at+=1
        cities=set(seq)
        demand(len(cities)==len(seq),"duplicate_city_inside_final_group")
        demand(all_seen.isdisjoint(cities),"same_city_across_final_groups")
        demand(at+len(seq)-1<=len(lines),"missing_final_road")
        all_seen|=cities
        adjacency={k:[] for k in cities}
        edges=set()
        for z in range(len(seq)-1):
            item=ints(lines[at])
            at+=1
            demand(len(item)==2,"final_edge_arity")
            x,y=item
            demand(x!=y and x in cities and y in cities,"invalid_final_road")
            edge=(min(x,y),max(x,y))
            demand(edge not in edges,"duplicate_final_road")
            edges.add(edge)
            adjacency[x].append(y)
            adjacency[y].append(x)
        demand(len(edges)==len(cities)-1 and components(adjacency,min(cities))==cities,"not_an_independent_final_tree")
        forest.append(adjacency)
    demand(at==len(lines),"unexpected_data_after_final_groups")
    demand(all_seen==set(range(N)),"incomplete_final_vertex_partition")
    return forest

def root_state(adj,root):
    parent={root:None}
    order=[root]
    for x in order:
        for y in adj[x]:
            if y not in parent:
                parent[y]=x
                order.append(y)
    assert set(parent)==set(adj)
    size={x:1 for x in order}
    for x in reversed(order[1:]):
        size[parent[x]]+=size[x]
    return size,parent,order

def max_side(adj,x):
    # Separate destructive-centroid test: count split components with the candidate vertex excluded.
    done={x}
    top=0
    for n in adj[x]:
        if n in done:
            continue
        work=[n]
        done.add(n)
        for v in work:
            for u in adj[v]:
                if u not in done:
                    done.add(u)
                    work.append(u)
        top=max(top,len(work))
    assert len(done)==len(adj)
    return top

def shape_group(adj):
    n=len(adj)
    size,par,order=root_state(adj,min(adj))
    c=min(adj,key=lambda x:(max(n-size[x],max((size[y] for y in adj[x] if par[y]==x),default=0)),x))
    brute=min(adj,key=lambda x:(max_side(adj,x),x))
    assert c==brute and 2*max_side(adj,c)<=n
    size,parent,ordered=root_state(adj,c)
    kids={x:[] for x in adj}
    for v in ordered[1:]:
        kids[parent[v]].append(v)
    w=sum(size[x]==2 for x in ordered[1:])
    s=sum(size[x]==1 for x in ordered[1:])
    leaves={x:sum(size[y]==1 for y in kids[x]) for x in adj}
    v=sum(math.comb(leaves[x],2) for x in adj)
    # Distinct local checks use degrees and the rooted parent instead of subsize.
    is_leaf=lambda x: x!=c and len(adj[x])==1
    assert s==sum(is_leaf(x) for x in adj)
    assert w==sum(x!=c and len(kids[x])==1 and is_leaf(kids[x][0]) for x in adj)
    assert v==sum(math.comb(sum(is_leaf(y) and parent[y]==x for y in adj[x]),2) for x in adj)
    return {"inferred_size":n,"rooted_two_city_branches":w,"rooted_singleton_leaves":s,
            "same_parent_leaf_pairs":v}

def classify(W,H):
    return "both" if W and H else "weighted_only" if W else "leaf_only" if H else "neither"

def compute(forest,L):
    a=[shape_group(g) for g in forest if len(g)>L]
    W=[g["rooted_two_city_branches"] for g in a]
    S=[g["rooted_singleton_leaves"] for g in a]
    V=[g["same_parent_leaf_pairs"] for g in a]
    weighted=sum(W)*sum(V)-sum(w*v for w,v in zip(W,V,strict=True))
    leaf4=(sum(S)**2-sum(s*s for s in S))//2
    leaf5=sum(S)*sum(V)-sum(s*v for s,v in zip(S,V,strict=True))
    # Independent inter-group pair checks; not an edge-cost or query simulator.
    cross=tuple(itertools.combinations(range(len(a)),2))
    assert weighted==sum(W[i]*V[j]+W[j]*V[i] for i,j in cross)
    assert leaf4==sum(S[i]*S[j] for i,j in cross)
    assert leaf5==sum(S[i]*V[j]+S[j]*V[i] for i,j in cross)
    return {"large_group_count":len(a),"max_inferred_group_size":max(map(len,forest)),
            "two_city_branch_count":sum(W),"single_leaf_count":sum(S),"same_parent_leaf_pair_count":sum(V),
            "weighted5_unique_sets":weighted,"strong_leaf4_unique_sets":leaf4,"strong_leaf5_unique_sets":leaf5,
            "strong_leaf5_swap_representations":2*leaf5,
            "weighted_vs_strong_any":classify(weighted,leaf4 or leaf5),
            "weighted_vs_strong_exact5":classify(weighted,leaf5),
            "per_large_group_counts":a}

def suffix_only(compressed,expected):
    # The old prefix is only streamed through a digest. Do not split it into
    # commands or inspect any prior query or answer. Never pass it to compute().
    h=hashlib.sha256()
    num=0
    after=False
    lines=[]
    with gzip.GzipFile(mode="rb",fileobj=io.BytesIO(compressed)) as gz:
        while True:
            line=gz.readline(STDOUT_CAP-num+1)
            if not line:
                break
            num+=len(line)
            demand(num<=STDOUT_CAP,"uncompressed_limit")
            h.update(line)
            if after:
                lines.append(line)
            elif line in (b"!\n",b"!\r\n"):
                after=True
    demand(h.hexdigest()==expected,"uncompressed_stdout_sha_mismatch")
    return after,lines

def roster_data(raw):
    demand(hash_bytes(raw)==ROSTER_HASH,"frozen_roster_sha_mismatch")
    R=json.loads(raw)
    demand(R["schema"]=="ahc045-frozen-8-shape-only-1" and R["frozen_count"]==8,"invalid_roster_schema")
    demand(R["archive_sha256"]==ARCHIVE_HASH and
           R["base_source_sha256"]==SOURCE_HASH and R["base_bin_sha256"]==BINARY_HASH,"unexpected_provenance")
    rows=R["selected_out_members"]
    demand(len(rows)==8,"unexpected_denominator")
    for r in rows:
        t,i=r["trial"],r["file"]
        demand(t in ("q3-v3_nat","q3-v3_pack") and CASE.fullmatch(i) and r["arm"]=="triple","unexpected_case_access")
        demand(r["old_output_member"]==f"evidence/raw/{t}/{i}-triple.out.gz","unexpected_member_access")
        demand(SHA.fullmatch(r["old_output_gzip_sha256_recorded"]) and
               SHA.fullmatch(r["old_tester_stdout_bytes_sha256_recorded"]) and
               SHA.fullmatch(r["development_input_sha256_recorded"]),"invalid_sha_format")
        demand(1<=r["M"]<=400 and 5<=r["L"]<=15 and r["Q"]==400,"unexpected_public_gate")
        demand(0<=r["late_before_current_old_terminal"]<=r["final_after_current_old_terminal"]<r["Q"]
               and r["terminal_unused_requests"]==r["Q"]-r["final_after_current_old_terminal"],"unexpected_q_gate")
    return R,rows

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("development_tar",type=Path)
    p.add_argument("roster",nargs="?",type=Path)
    a=p.parse_args()
    raw=a.roster.read_bytes() if a.roster else os.environ["AHC045_PINNED_SHAPE_ROSTER"].encode("utf-8")
    R,rows=roster_data(raw)
    expected={f["old_output_member"]:f for f in rows}
    member_refs=Counter(f["old_output_member"] for f in rows)
    input_refs=Counter(f["development_input_sha256_recorded"] for f in rows)
    output_refs=Counter(f["old_tester_stdout_bytes_sha256_recorded"] for f in rows)
    groups_refs=Counter(f["old_group_sha256_recorded"] for f in rows)
    reasons={}
    check={}
    final={}
    seen=Counter()
    sha_archive=None
    opened=0
    archive_status="archive_read_unknown"
    try:
        with a.development_tar.open("rb") as z:
            sha_archive=hashlib.file_digest(z,"sha256").hexdigest()
        if sha_archive==ARCHIVE_HASH:
            archive_status="matches"
            with tarfile.open(a.development_tar,"r|gz") as ar:
                for mem in ar:
                    key=mem.name.removeprefix("./")
                    if key not in expected:
                        continue
                    seen[key]+=1
                    if seen[key]>1:
                        reasons[key]="duplicate_tar_member"
                        final.pop(key,None)
                        continue
                    f=expected[key]
                    H=check[key]={"compressed_sha_matches":False,"uncompressed_sha_matches":False}
                    try:
                        demand(mem.isfile(),"not_a_regular_out_member")
                        demand(0<=mem.size<=COMPRESSED_CAP,"compressed_limit")
                        with ar.extractfile(mem) as body:
                            opened+=1
                            zz=body.read(mem.size+1)
                        demand(len(zz)==mem.size,"compressed_length_mismatch")
                        H["compressed_sha_matches"]=hash_bytes(zz)==f["old_output_gzip_sha256_recorded"]
                        demand(H["compressed_sha_matches"],"compressed_member_sha_mismatch")
                        after,final_lines=suffix_only(zz,f["old_tester_stdout_bytes_sha256_recorded"])
                        H["uncompressed_sha_matches"]=True
                        demand(after,"missing_final_output_marker")
                        forest=parse_final(final_lines,f["M"])
                        final[key]=compute(forest,f["L"])
                    except Reject as e:
                        reasons[key]=str(e)
                    except (OSError,EOFError,tarfile.TarError):
                        reasons[key]="bad_compressed_out_member"
        else:
            archive_status="archive_sha_mismatch"
    except (OSError,EOFError,tarfile.TarError):
        archive_status="archive_read_unknown"
        final.clear()

    result_rows=[]
    for f in rows:
        key=f["old_output_member"]
        r={"trial":f["trial"],"file":f["file"],"M":f["M"],"L":f["L"],"Q":f["Q"],
           "old_final_q_metadata_only":f["final_after_current_old_terminal"],
           "unused_q_metadata_only":f["terminal_unused_requests"],"archive_occurrences":seen[key],
           "roster_same_member_multiplicity":member_refs[key],
           "roster_same_input_sha_multiplicity":input_refs[f["development_input_sha256_recorded"]],
           "roster_same_stdout_sha_multiplicity":output_refs[f["old_tester_stdout_bytes_sha256_recorded"]],
           "roster_same_group_sha_multiplicity":groups_refs[f["old_group_sha256_recorded"]],
           "compressed_sha_matches":False,"uncompressed_sha_matches":False,
           "prior_query_duplicates":None,"potential_no_new_query_reuse":None}
        r.update(check.get(key,{}))
        if key in final and archive_status=="matches":
            r["status"]="known"
            r.update(final[key])
        else:
            r["status"]="unknown"
            r["reason"]=reasons.get(key,"missing_out_member" if archive_status=="matches" else archive_status)
        result_rows.append(r)
    known=[r for r in result_rows if r["status"]=="known"]
    def bucket(what):
        c=Counter(r.get(what,"unknown") for r in result_rows)
        return {k:c[k] for k in ("both","weighted_only","leaf_only","neither","unknown")}
    def counts(what):
        return {"positive":sum(r[what]>0 for r in known),"observed_zero":sum(r[what]==0 for r in known),
                "unknown":len(rows)-len(known),"total_among_known":sum(r[what] for r in known)}
    result={"scope":"shape_only_existing_dev_statically_frozen_8",
            "archive_sha256_observed":sha_archive,"archive_status":archive_status,"frozen_roster_sha256":hash_bytes(raw),
            "base_binary_sha256":BINARY_HASH,"master_denominator":8,"known":len(known),"unknown":8-len(known),
            "allowed_out_member_bodies_opened":opened,"legacy_dialogue_prefix_parsed":0,"log_bodies_opened":0,
            "input_bodies_opened":0,"rectangles_or_hidden_positions_read":0,"queries_simulated_or_issued":0,
            "score_or_time_runs":0,"score_and_time_and_previously_asked_overlap":"unknown",
            "group_capacity_rule":"inferred sizes of archived old forest; original G unrecovered",
            "weighted5":counts("weighted5_unique_sets"),"strong_leaf4":counts("strong_leaf4_unique_sets"),
            "strong_leaf5":counts("strong_leaf5_unique_sets"),
            "weighted_vs_strong_any":bucket("weighted_vs_strong_any"),
            "weighted_vs_strong_exact5":bucket("weighted_vs_strong_exact5"),
            "unweighted_legal_tree_for_all_inferred_groups":len(known),
            "roster_rows_with_duplicate_member":sum(r["roster_same_member_multiplicity"]>1 for r in result_rows),
            "roster_rows_with_duplicate_input_sha":sum(r["roster_same_input_sha_multiplicity"]>1 for r in result_rows),
            "roster_rows_with_duplicate_stdout_sha":sum(r["roster_same_stdout_sha_multiplicity"]>1 for r in result_rows),
            "roster_rows_with_duplicate_group_sha":sum(r["roster_same_group_sha_multiplicity"]>1 for r in result_rows),
            "rows":result_rows}
    print(json.dumps(result,separators=(",",":"),sort_keys=True))

if __name__=="__main__":
    main()
