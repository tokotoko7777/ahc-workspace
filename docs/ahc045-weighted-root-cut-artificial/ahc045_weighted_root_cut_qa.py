#!/usr/bin/env python3
"""Artificial AHC045 terminal-cut QA. This is not an interactive solver."""
import base64
import csv
import gzip
import hashlib
import io
import itertools as it
import json
import math
import os
import sys
from collections import Counter
from pathlib import Path

def stable(obj):
    return json.dumps(obj,sort_keys=True,separators=(",",":"))
def sha(s):
    if isinstance(s,str):
        s=s.encode("utf-8")
    return hashlib.sha256(s).hexdigest()
def E(a,b):
    if a==b:
        raise ValueError("self-loop")
    return (min(a,b),max(a,b))
def lengths(points):
    d={}
    for u,v in it.combinations(sorted(points),2):
        a,b=points[u]; c,e=points[v]
        m=(a-c)**2+(b-e)**2
        k=math.isqrt(m)
        assert k*k<=m<(k+1)**2
        d[u,v]=k
    return d
def cost(edges,d):
    return sum(d[e] for e in edges)

# Artificial stand-in for the documented oracle. The subject never sees its d.
def ask(ids,d):
    ids=tuple(sorted(set(ids)))
    rep={i:i for i in ids}
    def fi(a):
        while a!=rep[a]:
            a=rep[a]
        return a
    ts=[]
    for e in sorted(it.combinations(ids,2),key=lambda e:(d[e],e)):
        r,s=map(fi,e)
        if r==s:
            continue
        rep[r]=s
        ts.append(e)
        if len(ts)==len(ids)-1:
            break
    return tuple(sorted(ts))

def flood(root,edges):
    # Subject's path/cut side uses adjacency rather than the audit bit recurrence.
    nbr={}
    for a,b in edges:
        nbr.setdefault(a,[]).append(b)
        nbr.setdefault(b,[]).append(a)
    seen={root}
    q=[root]
    for u in q:
        for v in nbr.get(u,()):
            if v not in seen:
                seen.add(v)
                q.append(v)
    return frozenset(seen)

def tree_path(s,t,edges):
    nbr={}
    for a,b in edges:
        nbr.setdefault(a,[]).append(b)
        nbr.setdefault(b,[]).append(a)
    parent={s:s}
    q=[s]
    for u in q:
        if u==t:
            break
        for v in nbr.get(u,()):
            if v not in parent:
                parent[v]=u
                q.append(v)
    assert t in parent
    f=[]
    while t!=s:
        f.append(E(t,parent[t]))
        t=parent[t]
    return tuple(reversed(f))

def make_boxes(points,mode):
    if mode=="wide":
        return {i:(0,10000,0,10000) for i in points}
    if mode not in ("point","unit"):
        raise ValueError("public rectangle mode")
    r=1 if mode=="unit" else 0
    return {i:(max(0,x-r),min(10000,x+r),max(0,y-r),min(10000,y+r))
            for i,(x,y) in points.items()}

def bound(e,rects):
    a,b,c,d=rects[e[0]]
    p,q,r,s=rects[e[1]]
    mi_x=max(0,p-b,a-q); mi_y=max(0,r-d,c-s)
    ma_x=max(abs(a-q),abs(p-b)); ma_y=max(abs(c-s),abs(r-d))
    return math.isqrt(mi_x**2+mi_y**2),math.isqrt(ma_x**2+ma_y**2)

def validate_tree(P,T):
    return (len(P)==5 and len(set(P))==5 and len(T)==4 and len(set(T))==4
            and all(a<b and a in P and b in P for a,b in T)
            and flood(P[0],T)==frozenset(P))

def visible(P,T,anchor,old_a,old_forest,targets,rects):
    """Visible-only subject. T must be the authentic canonical oracle reply or certified induced subtree."""
    if not validate_tree(P,T):
        return {"status":"reject-malformed","attempts":[]}
    tries=[]
    for e in T:
        U=tuple(f for f in T if f!=e)
        side=flood(anchor,U)
        if side not in targets:
            continue
        crosses=(e[0] in old_a)!=(e[1] in old_a)
        witnesses=[]
        if crosses:
            for u in sorted(set(old_forest)-set(T)):
                path=tree_path(*u,T)
                lb,ub=bound(u,rects)
                reason=[]
                for f in path:
                    l,h=bound(f,rects)
                    reason.append(("id" if f>u else "")+("box" if h<lb else ""))
                if path and all(reason):
                    witnesses.append((u,path,reason))
        tries.append({"cut":e,"new":U,"side":tuple(sorted(side)),"cross":crosses,"witnesses":witnesses})
    accepted=[q for q in tries if q["cross"] and q["witnesses"]]
    return {"status":("accept" if accepted else "keep-unproved" if any(q["cross"] for q in tries)
                      else "reject-noncross" if tries else "reject-no-cut"),"attempts":tries}

# Independent complete enumeration via Prüfer codes, not Kruskal or an MST exchange algorithm.
def trees(P):
    P=tuple(sorted(P))
    if len(P)==1:
        yield ()
        return
    for code in it.product(P,repeat=len(P)-2):
        deg={i:1+code.count(i) for i in P}
        output=[]
        for v in code:
            leaf=next(i for i in P if deg[i]==1)
            output.append(E(leaf,v))
            deg[leaf]=0
            deg[v]-=1
        output.append(E(*(i for i in P if deg[i]==1)))
        yield tuple(sorted(output))

tree_cache={}
def cached_trees(P):
    P=tuple(sorted(P))
    if P not in tree_cache:
        tt=tuple(trees(P))
        assert len(tt)==len(set(tt))==(len(P)**(len(P)-2) if len(P)>=2 else 1)
        tree_cache[P]=tt
    return tree_cache[P]

def minima(P,d):
    costs=[(cost(t,d),t) for t in cached_trees(P)]
    minimum=min(c for c,t in costs)
    ms=[t for c,t in costs if c==minimum]
    return ms,min(ms,key=lambda t:sorted((d[e],e) for e in t)),minimum

def maskcut(P,T,e,anchor):
    bit={i:1<<j for j,i in enumerate(sorted(P))}
    was=0
    now=bit[anchor]
    while was!=now:
        was=now
        for f in T:
            if f!=e and now&(bit[f[0]]|bit[f[1]]):
                now |= bit[f[0]]|bit[f[1]]
    return frozenset(i for i in bit if now&bit[i])

def independently_weighted_targets(a,b,x,y,z):
    # Audit all weighted assignments, then isolate the one not already present.
    move={x:2,y:1,z:1}
    balanced=set()
    for mask in range(8):
        side=frozenset((a,)+tuple(i for j,i in enumerate((x,y,z)) if mask>>j&1))
        if sum(move.get(i,0) for i in side)==2:
            balanced.add(side)
    assert balanced=={frozenset((a,x)),frozenset((a,y,z))}
    return balanced-{frozenset((a,x))}

def independent_observation(P,T,old_a,F,targets,anchor,d):
    old=cost(F,d)
    got=[]
    for removed in T:
        side=maskcut(P,T,removed,anchor)
        if side not in targets:
            continue
        U=tuple(e for e in T if e!=removed)
        cross=len(set(removed)&old_a)==1
        cut_cost=cost(U,d)
        other=set(P)-side
        exact=min(cost(t1,d)+cost(t2,d) for t1 in cached_trees(side)
                  for t2 in cached_trees(other))
        assert cut_cost==exact
        if cross:
            comparator=tuple(sorted((*F,removed)))
            assert comparator in cached_trees(P)
            assert cost(T,d)<=cost(comparator,d)
            assert cut_cost<=old
        got.append((removed,U,side,cross,old-cut_cost))
    return got

def audit_return(P,T,old_a,F,targets,anchor,rects,d,source="canonical-kruskal"):
    if source!="canonical-kruskal":
        raise ValueError("authentic query only")
    ms,canon,best=minima(P,d)
    assert T==canon and cost(T,d)==best
    out=visible(P,T,anchor,old_a,F,targets,rects)
    can=independent_observation(P,T,old_a,F,targets,anchor,d)
    assert len(out["attempts"])==len(can)
    cstats=Counter()
    for t in ms:
        cstats["min_tree_cut_slots"]+=len(t)
        for e,u,s,c,gain in independent_observation(P,t,old_a,F,targets,anchor,d):
            cstats["valid_target_cut"]+=1
            cstats["old_cross_cut" if c else "noncross_cut"]+=1
            cstats["cross_strict" if c and gain>0 else "cross_equal" if c
                   else "noncross_strict" if gain>0 else "noncross_equal" if gain==0 else "noncross_worse"]+=1
    shortlist=[]
    for item,(e,u,s,c,g) in zip(out["attempts"],can):
        assert (item["cut"],item["new"],frozenset(item["side"]),item["cross"])==(e,u,s,c)
        for removed,path,reasons in item["witnesses"]:
            assert removed not in T and removed in F
            assert all(d[f]<d[removed] for f in path)
            # A certified old missing edge must be absent from every integer-weight MST, not only the canonical one.
            assert all(removed not in other for other in ms)
        if item["witnesses"]:
            assert g>0 and c
            shortlist.append((item,g))
    assert (out["status"]=="accept")==bool(shortlist)
    return out,can,shortlist,len(ms),cstats

def expand(spec,roles,points,Tsmall):
    a,b,x,y,z,u,w=roles
    q=5
    A={a,x,q,u,40,41,42,43}
    B={b,y,z,w,44,45,46,47}
    S={60,61,62}
    base=tuple(sorted(E(r,s) for r,s in ((a,x),(x,q),(a,u),(a,40),(40,41),(a,42),(42,43),
                                          (b,y),(b,z),(b,w),(b,44),(44,45),(b,46),(46,47))))
    comp=[(A,tuple(e for e in base if e[0] in A)),(B,tuple(e for e in base if e[0] in B)),(S,Tsmall)]
    assert set(points)==A|B|S
    return comp

def complete_bytes(groups):
    return stable([{"cities":sorted(V),"edges":sorted(F)} for V,F in groups])
def check_complete(groups,all_cities,caps):
    seen=set()
    for (V,F),n in zip(groups,caps,strict=True):
        assert not (seen&V) and len(V)==n and n-1==len(F)==len(set(F))
        assert all(a<b and a in V and b in V for a,b in F)
        assert flood(min(V),F)==V
        seen|=V
    assert seen==all_cities

def old_parents(children,root):
    pp={root:root}
    for v in range(len(children)+1):
        changed=False
        for e in children:
            if (e[0] in pp)!=(e[1] in pp):
                a,b=e if e[0] in pp else e[::-1]
                pp[b]=a
                changed=True
        if not changed:
            break
    return pp

def check_rooted_pattern(old,roles):
    a,b,x,y,z,u,w=roles
    for (V,F),root in zip(old[:2],(a,b),strict=True):
        p=old_parents(F,root)
        assert set(p)==V
        sizes={i:1 for i in V}
        depth={i:len(tree_path(root,i,F)) for i in V}
        for i in sorted(V-{root},key=lambda i:(-depth[i],i)):
            sizes[p[i]]+=sizes[i]
        assert max(sizes[i] for i in V-{root} if p[i]==root)*2<len(V) # unique centroid
        if root==a:
            assert p[x]==a and p[u]==a and p[5]==x and sizes[x]==2 and sizes[u]==1
        else:
            assert all(p[i]==b and sizes[i]==1 for i in (y,z,w))

def full_cost(groups,d):
    return sum(cost(F,d) for V,F in groups)

def apply_expand(old,old_forest,item,atoms,a,b,d,gain):
    A,B,S=old
    old_edges=set(A[1])|set(B[1])
    F=set(old_forest)
    assert F<=old_edges and not (set(item["new"])&(old_edges-F))
    N=(old_edges-F)|set(item["new"])
    touched=set().union(*atoms.values())
    assert len(touched)==sum(map(len,atoms.values())) and a not in touched and b not in touched
    dest_a=set().union(*(C for i,C in atoms.items() if i in item["side"]))
    A2=(A[0]-touched)|dest_a
    B2=(B[0]-touched)|(touched-dest_a)
    assert a in A2 and b in B2
    E1=tuple(sorted(e for e in N if set(e)<=A2))
    E2=tuple(sorted(e for e in N if set(e)<=B2))
    assert len(N)==len(E1)+len(E2) and set(E1).isdisjoint(E2)
    result=[(A2,E1),(B2,E2),S]
    check_complete(result,{i for edge in d for i in edge},(len(A[0]),len(B[0]),len(S[0])))
    assert full_cost(old,d)-full_cost(result,d)==gain
    assert (N^old_edges)==(F^set(item["new"]))
    assert S is result[2]
    return result

def eligible(P,L,issued,old_sizes,reused=False):
    return (
        len(P)==len(set(P))==5 and len(P)<=L and all(g>L for g in old_sizes)
        and (bool(reused) or 0<=issued<400)
    )

def reuse_reply(P,oldS,oldT):
    if len(set(P))!=5 or not set(P)<=set(oldS):
        return None
    induced=tuple(e for e in oldT if set(e)<=set(P))
    return induced if validate_tree(P,induced) else None

def pack_tries(out,can):
    return [{"cut":q["cut"],"side":q["side"],"old_crossing":q["cross"],"true_gain":g,
             "path_certificates":q["witnesses"]} for q,(_,_,_,_,g) in zip(out["attempts"],can)]

def case(spec,foil=True):
    roles=spec["ids"]
    a,b,x,y,z,u,w=roles
    assert sorted(roles)==[0,1,2,3,4,6,7]
    points=dict(zip(roles,map(tuple,spec["p"]),strict=True))
    points.update({5:(34,34),40:(40,40),41:(41,40),42:(42,40),43:(43,40),
                   44:(44,40),45:(45,40),46:(46,40),47:(47,40),60:(60,64),61:(61,63),62:(62,64)})
    public=make_boxes(points,spec["boxes"])
    d=lengths(points)
    small=(60,61,62)
    Tsmall=ask(small,d)
    assert Tsmall==minima(small,d)[1]
    old=expand(spec,roles,points,Tsmall)
    check_complete(old,set(points),(8,8,3))
    check_rooted_pattern(old,roles)
    shape_refused=0
    if spec["name"]=="strict-edge-id":
        for k,s,t in ((1,E(b,z),E(44,z)),(0,E(a,u),E(x,u))):
            illegal_for_neighborhood=old[:]
            V,G=old[k]
            illegal_for_neighborhood[k]=(V,tuple(sorted((set(G)-{s})|{t})))
            check_complete(illegal_for_neighborhood,set(points),(8,8,3))
            try:
                check_rooted_pattern(illegal_for_neighborhood,roles)
            except AssertionError:
                shape_refused+=1
        assert shape_refused==2
    old_json=complete_bytes(old)
    # Q0 (small group) and Q1 (retained-core inspection) are an immutable actual artificial tape.
    Q1=(40,41,42,43)
    prefix=((small,Tsmall),(Q1,ask(Q1,d)))
    psha=sha(stable(prefix))

    P=tuple(sorted((a,b,x,y,z)))
    F=tuple(sorted((E(a,x),E(b,y),E(b,z))))
    A=frozenset((a,x))
    Tgoal={frozenset((a,y,z))}
    assert Tgoal==independently_weighted_targets(a,b,x,y,z)
    assert eligible(P,5,len(prefix),(8,8))
    T=ask(P,d)
    mixed_tape=prefix+((P,T),)
    assert mixed_tape[:-1]==prefix
    assert sha(stable(mixed_tape[:-1]))==psha
    # The shadow uses this exact question/answer tuple. The actual singleton roots in A and B
    # are from the validated old rooted tree; x represents two vertices and is not a singleton.
    src_a={i for i in (u,) if i in P}
    src_b={i for i in (y,z,w) if i in P}
    assert not src_a and src_b=={y,z}
    old_cost=cost(F,d)
    out,can,strict,mst_count,cstats=audit_return(P,T,A,F,Tgoal,a,public,d)
    assert len(can)<=1
    if strict:
        item,g=strict[0]
        post=apply_expand(old,F,item,{x:{x,5},y:{y},z:{z}},a,b,d,g)
    else:
        post=old
    if not strict:
        assert complete_bytes(post)==old_json
    actual_gain=full_cost(old,d)-full_cost(post,d)
    status=("target-reject" if not can else "noncross-"+("gain" if can[0][-1]>0
            else "tie" if can[0][-1]==0 else "worse") if not can[0][-2]
            else "strict-certified" if strict else "true-tie-kept" if can[0][-1]==0
            else "strict-unproved-kept")
    row={
        "name":spec["name"],"status":status,"decision":out["status"],
        "weighted_target_costs":[old_cost,old_cost-can[0][-1] if can else None],
        "weighted_true_gain_applied":actual_gain,"weighted_query":P,"weighted_reply":T,
        "weighted_tries":pack_tries(out,can),"weighted_min_mst_count":mst_count,
        "weighted_all_mst":cstats,
        "shadow_query":P,"shadow_reply":T,"leaf_same_p_eligible_A_roots":sorted(src_a),
        "strong_control_paid":0,"old_sha":sha(old_json),"shadow_sha":sha(old_json),
        "leaf_same_p_sha":sha(old_json),"weighted_sha":sha(complete_bytes(post)),
        "protected_prefix_sha":psha,"weighted_shadow_augmented_tape_sha":sha(stable(mixed_tape)),
        "synthetic_group_sizes":tuple(len(V) for V,F in old),"shape_negatives_refused":shape_refused,
        "synthetic_base_gain_shadow":0,"synthetic_base_gain_leaf_same_p":0,
        "old_paid_extra":0,"shadow_paid_extra":1,"weighted_paid_extra":1,"leaf_same_p_paid_extra":1,
    }
    if "expect" in spec:
        assert spec["expect"]==[out["status"],*row["weighted_target_costs"]],(spec["name"],row)
    if not foil:
        return row
    # Strong leaf arm searches its own catalogue using only the public midpoint geometry.
    pd=lengths({i:((s[0]+s[1])//2,(s[2]+s[3])//2) for i,s in public.items()})
    probes=[]
    for r,s in it.combinations((y,z,w),2):
        P2=tuple(sorted((a,b,u,r,s)))
        f2=tuple(sorted((E(a,u),E(b,r),E(b,s))))
        targets={frozenset((a,r)),frozenset((a,s))}
        old2=frozenset((a,u))
        predicted=ask(P2,pd)  # public estimator, never an artificial or real oracle query
        plausible=independent_observation(P2,predicted,old2,f2,targets,a,pd)
        gain_est=max((max(0,gg) for _,_,_,cross,gg in plausible if cross),default=0)
        probes.append((-gain_est,P2,r,s,f2,old2,targets))
    n,P2,r,s,f2,old2,targets=min(probes,key=lambda j:j[:2])
    assert eligible(P2,5,len(prefix),(8,8))
    T2=ask(P2,d)
    leaf_tape=prefix+((P2,T2),)
    assert leaf_tape[:-1]==prefix
    leaf,c2,h2,m2,s2=audit_return(P2,T2,old2,f2,targets,a,public,d)
    assert len(c2)<=1
    if h2:
        el,g=h2[0]
        end2=apply_expand(old,f2,el,{u:{u},r:{r},s:{s}},a,b,d,g)
    else:
        end2=old
    g2=full_cost(old,d)-full_cost(end2,d)
    assert g2>=0 and (bool(h2)==bool(g2))
    row.update({
        "strong_control_paid":1,"strong_control_catalogue_size":len(probes),
        "strong_control_chosen_public_gain":-n,"strong_control_query":P2,
        "strong_control_reply":T2,"strong_control_cert":leaf["status"],
        "strong_control_gain_applied":g2,"strong_control_tries":pack_tries(leaf,c2),
        "strong_control_target_costs":[cost(f2,d),cost(f2,d)-c2[0][-1] if c2 else None],
        "strong_control_sha":sha(complete_bytes(end2)),
        "strong_control_augmented_tape_sha":sha(stable(leaf_tape)),
        "strong_control_min_mst_count":m2,"strong_control_all_mst":s2,
    })
    if "expect_strong" in spec:
        assert row["strong_control_target_costs"]==spec["expect_strong"] and g2==33,(spec["name"],row)
    return row

def sentinels(fixtures):
    tri=fixtures["weak_rule_triangle"]
    d=lengths(dict(enumerate(tri["p"])))
    P=(0,1,2)
    T=ask(P,d)
    F=tuple(map(tuple,tri["old"]))
    assert cost(F,d)==cost(T,d)==tri["expected_both"]
    u=next(iter(set(F)-set(T)))
    path=tree_path(*u,T)
    assert any(d[e]<d[u] for e in path) and any(d[e]==d[u] for e in path)
    triangle_path_lengths=[d[e] for e in path]
    # A fabricated/partial answer is refused. Provenance remains a separate caller contract.
    ids=(0,1,2,3,4)
    assert not validate_tree(ids,((0,1),(1,2),(1,2),(3,4)))
    assert not validate_tree(ids,((0,1),(1,2),(0,2),(3,4)))
    assert not validate_tree(ids,((0,1),(1,2),(2,5),(3,4)))
    assert not validate_tree(ids,((0,1),(1,2),(3,4)))
    assert eligible(ids,5,399,(8,8))
    assert not eligible(ids,5,400,(8,8))
    assert not eligible(ids,4,399,(8,8))
    assert not eligible(ids,5,399,(5,8))
    assert not eligible((0,1,2,3,3),5,399,(8,8))
    assert eligible(ids,5,400,(8,8),reused=True)

    example=fixtures["named"][0]
    base=dict(zip(ids,example["p"][:5],strict=True))
    r1,r2=fixtures["reuse"]["outside_points"]
    q=fixtures["reuse"]["id"]
    P=ids
    S=tuple(sorted((*P,q)))
    d=lengths({**base,q:r1})
    sub=ask(P,d)
    assert reuse_reply(P,P,sub)==sub
    assert reuse_reply(P,S,ask(S,d))==sub
    d=lengths({**base,q:r2})
    assert reuse_reply(P,S,ask(S,d)) is None
    assert not eligible(S,5,399,(8,8)) # new arm never buys a six-point substitute
    # Verify the geometric rectangle min/max on every point pair of small interval sets.
    boxes_count=0
    boxes=[(x,X,y,Y) for x in range(2) for X in range(x,3) for y in range(2) for Y in range(y,3)]
    for k,j in it.product(boxes,repeat=2):
        xx=[(i,l) for i in range(k[0],k[1]+1) for l in range(k[2],k[3]+1)]
        yy=[(i,l) for i in range(j[0],j[1]+1) for l in range(j[2],j[3]+1)]
        ds=[math.isqrt((i-x)**2+(l-y)**2) for (i,l),(x,y) in it.product(xx,yy)]
        assert bound((0,1),{0:k,1:j})==(min(ds),max(ds))
        boxes_count+=1
    return {"triangle_cost":tri["expected_both"],"triangle_old_excluded":u,"triangle_path_lengths":triangle_path_lengths,"malformed_rejected":4,
            "budget_boundary_checks":7,"reuse_exact":1,"reuse_connected_induced":1,
            "reuse_disconnected_rejected":1,"rectangle_pairs_exact":boxes_count}

def main():
    if len(sys.argv)==2:
        raw=Path(sys.argv[1]).read_bytes()
    elif len(sys.argv)==1 and "WRC_FIX" in os.environ:
        raw=os.environ["WRC_FIX"].encode()
    else:
        raise SystemExit("usage: ahc045_weighted_root_cut_qa.py FIXTURES.json")
    f=json.loads(raw)
    assert f["schema"]=="ahc045-weighted-root-cut-artificial-v1"
    named=[case(s) for s in f["named"]]
    synth=sentinels(f)
    prm=f["grid"]
    summary=Counter()
    moment=Counter()
    s_agg=Counter()
    delta=Counter()
    h=io.StringIO(newline="")
    cw=csv.writer(h,lineterminator="\n")
    cw.writerow(("grid_index","roles_point_indices","status","terminal_old","terminal_new",
                "gain_weighted","gain_strong_leaf","old_best_count","strong_best_count",
                "all_mst_valid_cuts","strong_decision"))
    for i,order in enumerate(it.permutations(range(len(prm["points"])),5)):
        p=[prm["points"][j] for j in order]+prm["control_extra"]
        r=case({"name":str(i),"p":p,"ids":prm["ids"],"boxes":prm["boxes"]})
        summary[r["status"]]+=1
        moment.update(r["weighted_all_mst"])
        s_agg.update(r["strong_control_all_mst"])
        g=r["weighted_true_gain_applied"]
        t=r["strong_control_gain_applied"]
        diff=r["weighted_target_costs"]
        delta["mixed_accepted"]+=bool(g)
        delta["mixed_sum_gain"]+=g
        delta["mixed_alt_minima"]+=r["weighted_min_mst_count"]>1
        delta["leaf_accepted"]+=bool(t)
        delta["leaf_sum_gain"]+=t
        delta["leaf_alt_minima"]+=r["strong_control_min_mst_count"]>1
        delta["mixed_wins_leaf"]+=g>t
        delta["mixed_ties_leaf"]+=g==t
        delta["mixed_losses_leaf"]+=g<t
        cw.writerow((i,"".join(map(str,order)),r["status"],*diff,g,t,r["weighted_min_mst_count"],
                     r["strong_control_min_mst_count"],r["weighted_all_mst"]["valid_target_cut"],
                     r["strong_control_cert"]))
    assert i+1==720 and sum(summary.values())==720
    raw_grid=h.getvalue().encode()
    result={"scope":"artificial_fixed_qa_no_score_no_time_no_git",
            "fixture_sha256":sha(raw),"counts":{"named":len(named),"grid":i+1,
            "all_pruefer_trees_per_five":len(cached_trees(range(5))),
            "weighted_false_strict_certificates":0,"strong_false_strict_certificates":0,
            "official_runs":0,"natural_runs":0,"timed_trials":0},
            "sentinels":synth,"named":named,"grid_status":summary,"grid_weighted_all_mst":moment,
            "grid_strong_all_mst":s_agg,"grid_outcome_counts":delta,
            "grid_csv_plain_sha256":sha(raw_grid),"grid_csv_plain_bytes":len(raw_grid),
            "grid_csv_gzip_base64":base64.b64encode(gzip.compress(raw_grid,mtime=0)).decode()}
    print(stable(result))

if __name__=="__main__":
    main()
