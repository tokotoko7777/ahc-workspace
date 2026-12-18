from pathlib import Path
from collections import defaultdict
from itertools import combinations
from functools import lru_cache
import hashlib,json,gzip,re,sys
sha=lambda x:hashlib.sha256(x).hexdigest()
def one(source,row):
    old=row["modes"]["base"]
    assert row["verified_expanded_dialogue"] and old["mode"]==0
    l=row["L"]
    raw=source.read_bytes();log=gzip.decompress(raw)
    # Previous independent canonical-order verification persisted with this digest.
    assert sha(log)==old["log"],(source,sha(log),old["log"])
    lines=re.findall(rb"^QREPLAY (.*)$",log,re.M)
    flow=re.findall(rb"^QFLOW (.*)$",log,re.M)
    assert len(flow)==1
    f=list(map(int,flow[0].split()))
    assert f==old["raw_qflow"]
    _,boundary,small,adapt,late,finish=f[:6]
    mandatory,passive,far,far_groups,near,solved_near,changed_near,direct=f[7:15]
    assert 0<=boundary<=small<=adapt<=late<=finish==len(lines)<=400
    assert near==solved_near==changed_near==0 and mandatory==passive+far_groups+direct
    pack=[]
    for ln in re.findall(rb"^QFPACK (.*)$",log,re.M):
        serial,*sizes=map(int,ln.split());assert boundary<serial<=small-direct and all(s>=3 for s in sizes)
        pack.append((serial,sizes))
    assert len(pack)==far and sum(len(sz) for _,sz in pack)==far_groups
    assert small-boundary==far+direct
    cert_start=small-direct
    receipt=[]
    for i,ln in enumerate(lines,1):
        a=list(map(int,ln.split()))
        serial,virtual,refill,train,safe,kind,session,actual,k=a[:9]
        assert serial==virtual==actual==i and not refill and not kind and session==-1
        assert 2<=k<=l and train in (0,1) and safe in (0,1) and len(a)==9+k+2*(k-1)
        q=tuple(sorted(a[9:9+k]));r=tuple(zip(a[9+k::2],a[10+k::2],strict=True))
        assert len(q)==len(set(q)) and r==tuple(sorted(set(r)))
        assert all(u<v and u in q and v in q for u,v in r)
        adj={v:[] for v in q}
        for u,v in r:adj[u].append(v);adj[v].append(u)
        todo=[q[0]];seen={q[0]}
        while todo:
            x=todo.pop()
            for y in adj[x]:
                if y not in seen:todo.append(y);seen.add(y)
        assert set(q)==seen
        receipt.append((q,adj,train))
    req=[x[0] for x in receipt[cert_start:small]]
    assert all(not train for _,_,train in receipt[boundary:small])
    assert min(map(len,req),default=3)>=3 and len(req)==direct<=18
    phase=[x[0] for x in receipt[boundary:small]]
    assert sum(map(len,phase))==len({x for q in phase for x in q})
    for qi,sizes in pack:assert len(receipt[qi-1][0])==sum(sizes)
    edge=lambda a,b:(min(a,b),max(a,b))
    order=defaultdict(set)
    for q,adj,_ in receipt[:cert_start]:
        for s in q:
            todo=[(s,None,())]
            while todo:
                u,parent,path=todo.pop()
                if len(path)>1 and s<u:
                    e=edge(s,u)
                    for earlier in path:order[earlier].add(e)
                todo.extend((v,u,path+(edge(u,v),)) for v in adj[u] if v!=parent)
    # Canonical strictly ordered endpoint tie key, only prefix edges.
    def desc(e):
        if e not in order:return set()
        stack=[e];seen={e}
        while stack:
            v=stack.pop()
            for x in order.get(v,()):
                if x not in seen:stack.append(x);seen.add(x)
        seen.remove(e);return seen
    seen_order={e:desc(e) for S in req for e in combinations(S,2)}
    def prove(i,scope):
        s=req[i]
        other={x for j in scope if j!=i for x in req[j]}
        cross={edge(a,b) for a in s for b in other}
        t={a:[] for a in s}
        for a,b in combinations(s,2):
            if cross.issubset(seen_order[a,b]):t[a].append(b);t[b].append(a)
        visit=[s[0]];seen={s[0]}
        while visit:
            a=visit.pop()
            for b in t[a]:
                if b not in seen:visit.append(b);seen.add(b)
        return len(seen)==len(s)
    act=[(1<<i,1<<i) for i in range(direct)]
    count=defaultdict(int);proto=[]
    for nr in range(2,min(l//3,direct)+1):
        for ids in combinations(range(direct),nr):
            if sum(len(req[i]) for i in ids)>l:continue
            count["legal_unions"]+=1
            before=sum(1<<i for i in ids if prove(i,ids))
            scope=sum(1<<i for i in ids)
            if before:
                count["certifying_union_actions"]+=1
                count["certifies_multiple"]+=before.bit_count()>=2
                count["contains_uncertified_group"]+=before!=scope
                proto.append([scope,before]);act.append((scope,before))
    allmask=(1<<direct)-1
    @lru_cache(maxsize=None)
    def need(state):
        if not state:return 0
        bit=state&-state
        return 1+min(need(state&~g) for _,g in act if g&bit)
    initial=need(allmask)
    todo=[allmask];visited=set(todo)
    examples=[]
    while todo:
        state=todo.pop()
        if not state:continue
        tight=[(scope,g) for scope,g in act if g&state and 1+need(state&~g)==need(state)]
        count["states_with_multiple_min_choices"]+=len(tight)>1
        eligible=[(s,g) for s,g in tight if (s&state).bit_count()>1]
        useful=[(s,g) for s,g in eligible if s&state&~g]
        count["states_with_tight_large_scope"]+=bool(eligible)
        count["states_with_tight_incidental_opportunity"]+=bool(useful)
        if state==allmask:
            count["first_tight_actions"]=len(tight)
            count["first_tight_large_scope"]=len(eligible)
            count["first_tight_incidental"]=len(useful)
        if useful and len(examples)<5:examples.append([state,need(state),useful])
        for _,g in tight:
            nxt=state&~g
            if nxt not in visited:visited.add(nxt);todo.append(nxt)
    return dict(name=row["case"],M=row["M"],L=l,log_sha=sha(log),raw_gzip_sha=sha(raw),total_q=len(lines),
                prefreeze_certification_at=cert_start,phase_q=small-boundary,old_mandatory=mandatory,
                old_passive=passive,old_robust_batches=far,old_robust_groups=far_groups,
                fixed_direct=direct,direct_sizes=sorted(map(len,req)),fixed_valid=bool(req),
                guaranteed_min_menu_q=initial,certifiable_prototype_masks=proto,
                example_opportunities=examples,**{k:count[k] for k in [
                    "legal_unions","certifying_union_actions","certifies_multiple","contains_uncertified_group",
                    "states_with_multiple_min_choices","states_with_tight_large_scope",
                    "states_with_tight_incidental_opportunity","first_tight_actions","first_tight_large_scope",
                    "first_tight_incidental"]})
def main():
    source=Path(sys.argv[1]).resolve()/"receipt_refill"
    roster=(source/"KNOWN12.json").read_bytes()
    ref=(source/"LOGICAL12.json").read_bytes();j=json.loads(ref)["cases"]
    assert [r["name"] for r in json.loads(roster)]==[r["case"] for r in j]
    assert len(j)==12 and len({r["input_sha"] for r in j})==12
    rows=[]
    for q in j:
        f=source/"logical_runs"/(q["case"]+"-base.log.gz")
        rows.append(one(f,q))
    totals={f"cases_{x}":sum(bool(r[x]) for r in rows) for x in [
        "old_mandatory","old_robust_batches","fixed_valid","legal_unions","certifying_union_actions",
        "first_tight_large_scope","first_tight_incidental","states_with_tight_incidental_opportunity"]}
    totals["cases_ge2_fixed"]=sum(r["fixed_direct"]>=2 for r in rows)
    totals["cases_ge2_tight_first"]=sum(r["first_tight_actions"]>=2 for r in rows)
    totals["sub_totals"]={k:sum(r[k] for r in rows) for k in [
        "total_q","fixed_direct","old_robust_batches","old_robust_groups","legal_unions",
        "certifying_union_actions","first_tight_incidental"]}
    out=dict(known_manifest_sha=sha(roster),previous_logical_summary_sha=sha(ref),totals=totals,cases=rows)
    print(json.dumps(out,indent=2,sort_keys=True))
if __name__=="__main__":main()
