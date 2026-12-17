"""Read the SHA-pinned artificial JSON only; no natural or contest entry."""
from argparse import ArgumentParser
from collections import Counter
from pathlib import Path
import hashlib
import json
import sys

import literal
import messages

SPEC_HASH="e562c5d35a80a04d2eae2d542221056102c39e75d9fd5e42b2eb1ddcc972e7a1"
ROOT=Path(__file__).resolve().parent.parent

def require(condition, because):
    if not condition:
        raise ValueError(because)

def checked_shape(shape):
    xy=shape["points"]
    n=len(xy); vertices=set(range(n))
    require(len({tuple(p) for p in xy})==n and all(len(p)==2 for p in xy),"grid-cell identities")
    front=set(shape["core"]); farm=set(shape["cultivated_gates"])
    require(shape["entry"] in front and shape["entry"] not in farm and farm<=front<=vertices,"core scope")
    edges=set()
    adjacency=[[] for _ in xy]
    for a,b in shape["edges"]:
        require(a in vertices and b in vertices and sum(abs(x-y) for x,y in zip(xy[a],xy[b]))==1,"non-grid edge")
        k=min(a,b),max(a,b)
        require(k not in edges,"duplicate edge")
        edges.add(k);adjacency[a].append(b);adjacency[b].append(a)
    def connected(root,allowed):
        seen={root}; todo=[root]
        for p in todo:
            for q in adjacency[p]:
                if q in allowed and q not in seen:
                    seen.add(q);todo.append(q)
        return seen==allowed
    require(connected(shape["entry"],front),"core disconnected")
    covered=set(front)
    for branch in shape["branches"]:
        needed=set(branch["cells"])
        require(not needed&covered and needed<=vertices and branch["root"] in needed
                and branch["port"] in front,"branch scope")
        outside={(a,b) for a in needed for b in adjacency[a] if b not in needed}
        require(outside=={(branch["root"],branch["port"])}, "scope has second attachment")
        inner_edges=sum(len(set(adjacency[v])&needed) for v in needed)
        require(inner_edges==2*(len(needed)-1) and connected(branch["root"],needed),"branch not a tree")
        covered|=needed
    require(covered==vertices,"unclassified cells")

def test_pairs(config):
    shapes=config["shapes"]
    for x,y in [("y","y_bypass"),("diamond_one_exit","diamond")]:
        a=shapes[x];b=shapes[y]
        require({k:v for k,v in a.items() if k!="edges"}==
                {k:v for k,v in b.items() if k!="edges"},"paired topology changes more than one edge")
        left,right={tuple(e) for e in a["edges"]},{tuple(e) for e in b["edges"]}
        require(left<right and len(right-left)==1 and all(set(e)<=set(a["core"]) for e in right-left),"not core-edge mask")
    require(config["cases"][0]["stock"]==config["cases"][1]["stock"] and
            config["cases"][4]["stock"]==config["cases"][5]["stock"],"paired stock")

def qa_certificate(case,shape,w,o, rows):
    v=[]
    for known in case["witnesses"]:
        p=known["plan"]
        more=[]
        phases=w.independent_phase_check(p)
        seq=o.calendar(p,return_order=True)
        require(phases==(seq is not None)==known["legal"], "hand-named plan: "+known["name"])
        for test in known.get("port_checks",[]):
            core=set(shape["core"])
            accessible=o.reachable_at(p,test["at"],core)
            require(set(test["available"])<=accessible and not set(test["unavailable"])&accessible and
                    test["required"] in accessible, "witness port reach split")
            for g in test["available"]:
                require(test["required"] not in o.reachable_at(p,test["at"],core-{g}), "not obligatory alternate port")
            more.append(dict(**test, reachable=sorted(accessible),necessary_port=True))
        v.append(dict(name=known["name"],plan=p,legal=phases,literal_order=seq,port_checks=more))
    return v

def validate(case,shape, config):
    w=messages.Solver(case,shape,config["max_frontier_merge_attempts_per_fixture"])
    first=w.solve()
    o=literal.Literal(case,shape,config["max_literal_states_per_fixture"])
    second=o.all_counts(config["max_full_assignment_options"])
    keys=sorted(first["table"])
    require(keys==sorted(second["table"]),"legal gate keys set")
    values=("gate","gate_value","isolated_gain","order_upper","full_value")
    frows=[]; lrows=[]
    for gate in keys:
        i,j=first["table"][gate],second["table"][gate]
        require(all(i[k]==j[k] for k in values),"a core-key value differs from true replay")
        frows.append(i);lrows.append(j)
    require(first["keys"]==second["keys"] and first["all_tied_singles"]==second["all_tied_singles"]
            and first["isolated_single_scores"]==second["isolated_single_scores"],"arm candidate sets")
    require(first["m"]==second["m"],"same gate key cardinality")
    arm_record={}
    for arm,f in first["arms"].items():
        rr=second["arms"][arm]
        require(f["value"]==rr["value"] and f["gate"]==rr["gate"] and f["candidates"]==rr["candidates"],
                "arm value "+arm)
        for rec in (f,rr):
            p=rec["plan"]
            require(w.independent_phase_check(p) and o.calendar(p) is not None and o.score(p)==rec["value"]
                    and o.gate_key(p)==rec["gate"],"optimum output replay, score and true ID agreement")
        arm_record[arm]=dict(first=f,independent=rr)
    for arm,score in case["expect"].items():
        require(first["arms"][arm]["value"]==score,"hand exact "+arm)
    if case["name"]=="two_branches_buy_common_early_gate":
        require(first["m"]==3 and first["arms"]["C0"]["value"]==11 and first["arms"]["C1"]["value"]==14,
                "predeclared equal-count witness")
    if case["name"]=="duplicate_real_stock_changes_gate_cost":
        require(first["m"]==2 and first["arms"]["C0"]["value"]==first["arms"]["C1"]["value"]==12,
                "predeclared real-stock mismatch")
        crow=second["table"][next(k for k in second["keys"]["C1"] if k)]
        require(crow["order_upper"]==18 and crow["full_value"]==12,"real-stock bound mismatch")
    certs=qa_certificate(case,shape,w,o, frows)
    prefix=[]; best=0
    # Gate-key prefixes can be interrupted before committing a new winner.
    # At those points return the last complete, independently valid witness.
    for j,key in enumerate(keys):
        proposal=first["table"][key]
        if proposal["full_value"]>best:
            require(w.independent_phase_check(proposal["plan"]) and o.calendar(proposal["plan"]) is not None,
                    "cannot save prefix incumbent")
            best=proposal["full_value"]
            prefix.append(dict(after_complete_gate=j+1,score=best,plan=proposal["plan"]))
    require(best==first["arms"]["joint"]["value"],"prefix incumbent final value")
    stat = dict(posts_validation_literal_states=o.states,
                posts_validation_literal_bfs_calls=o.calls,
                posts_validation_literal_adjacencies=o.scan)
    return dict(case=case["name"],shape=case["shape"],months=case["months"],status="MATCH",
                stock_counts={f"{s}/{d}":c for (s,d),c in sorted(Counter(map(tuple,case["stock"])).items())},
                arm=arm_record,legal_gate_count=len(keys),equal_count=first["m"],
                all_tied_singles=first["all_tied_singles"],isolated_single_values=first["isolated_single_scores"],
                keys=first["keys"], phase_table=frows,literal_table=lrows,proof_witnesses=certs,
                prefix_primary_incumbents_from_empty=prefix,primary_counts=first["counters"],
                exhaustive_counts=second["counters"],total_cross_validation=stat,
                gate_sizes={"J":len(keys),"S":first["m"],"C0":first["arms"]["C0"]["candidates"],
                            "C1":first["arms"]["C1"]["candidates"]})

def main():
    p=ArgumentParser()
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args()
    cfg=ROOT/"protocol/initial/protocol/fixtures.json"
    raw=cfg.read_bytes()
    require(hashlib.sha256(raw).hexdigest()==SPEC_HASH,"wrong synthetic fixtures")
    config=json.loads(raw)
    test_pairs(config)
    require(len(config["cases"])==7 and len({c["name"] for c in config["cases"]})==7,"protocol case denominator")
    require(a.out.is_dir() and not (a.out/"results.json").exists(),"exclusive result directory")
    result=[]
    for i,case in enumerate(config["cases"]):
        shape=config["shapes"][case["shape"]]
        try:
            checked_shape(shape)
            require(all(1<=s<d<=case["months"] for s,d in case["stock"]),"illegal season stock")
            row=validate(case,shape,config)
        except (RuntimeError, AssertionError,ValueError) as err:
            row=dict(case=case["name"],shape=case["shape"],status="UNRESOLVED_OR_MISMATCH",cause=str(err))
        result.append(row)
        with (a.out/f"row-{i:02d}.json").open("x") as f:
            json.dump(row,f,sort_keys=True,indent=2)
            f.write("\n")
    all_good=all(x["status"]=="MATCH" for x in result)
    basic=dict(status="SYNTHETIC_MECHANISM_CONFIRMED" if all_good else "INCOMPLETE_EFFECT_UNVERIFIED",
               completed=sum(x["status"]=="MATCH" for x in result), total=7, fixture_sha256=SPEC_HASH,
               rank_claim=False,time_claim=False, natural_cases=0,official_scores=0,cases=result)
    with (a.out/"results.json").open("x") as f:
        json.dump(basic,f,sort_keys=True,indent=2)
        f.write("\n")
    print(basic["status"],f'{basic["completed"]}/7')
    return int(not all_good)
if __name__=="__main__":
    sys.exit(main())
