"""Summarize immutable tiny-study JSON and compare candidates; no solve/replay."""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import json

ROOT=Path(__file__).resolve().parent.parent
V1=ROOT/"raw/v1"; V2=ROOT/"raw/v2"
def require(ok,why):
    if not ok:
        raise ValueError(why)

def nk(item):
    return tuple(tuple(t) for t in item)
a,b=[json.loads((p/"results.json").read_text()) for p in (V1,V2)]
require(a["status"]=="INCOMPLETE_EFFECT_UNVERIFIED" and a["completed"]==6
        and a["cases"][2]["cause"]=="real-stock bound mismatch","v1 must remain incomplete")
require(b["status"]=="SYNTHETIC_MECHANISM_CONFIRMED" and b["completed"]==b["total"]==7 and
        not b["rank_claim"] and not b["time_claim"] and b["official_scores"]==b["natural_cases"]==0,
        "v2 scope or completion")
shape_config=json.loads((ROOT/"source-v2/protocol/initial/protocol/fixtures.json").read_text())
require(a["fixture_sha256"]==b["fixture_sha256"]==sha256(
    (ROOT/"source-v2/protocol/initial/protocol/fixtures.json").read_bytes()).hexdigest(),"fixture unchanged")
totals=Counter();met=Counter();rows=[];before_match=0;witnesses=0
for i,c in enumerate(b["cases"]):
    path=f"row-{i:02d}.json"
    require(json.loads((V2/path).read_text())==c and c["status"]=="MATCH","saved per-case result")
    before=(V1/path).read_bytes()==(V2/path).read_bytes()
    require(before==(i!=2),"only failed result row may change")
    before_match+=before
    exact={nk(r["gate"]):r for r in c["literal_table"]}
    own={nk(r["gate"]):r for r in c["phase_table"]}
    require(own.keys()==exact.keys() and len(own)==c["legal_gate_count"],"gate universe readback")
    for k in exact:
        d,e=exact[k],own[k]
        require(all(d[z]==e[z] for z in ("gate_value","isolated_gain","order_upper","full_value")),"per-gate readback")
        require(sum(d["isolated_gain"])+d["gate_value"]==d["order_upper"]>=d["full_value"],"upper only ordering")
    best_gate=max(v["gate_value"] for v in exact.values())
    gates={k for k,v in exact.items() if v["gate_value"]==best_gate}
    strong={(),*gates}
    for j,maximum in enumerate(c["isolated_single_values"]):
        vals={k:e["gate_value"]+e["isolated_gain"][j] for k,e in exact.items()}
        require(max(vals.values())==maximum,"single branch true maximum")
        ties={k for k,v in vals.items() if v==maximum}
        require(ties=={nk(x) for x in c["all_tied_singles"][j]},"single branch full tie set")
        strong.update(ties)
    m=len(strong)
    d={"joint":set(exact),"open_only":{()},"gate_only_then_refill":gates,"best_single_then_refill":strong}
    for arm,k0 in [("C0","gate_value"),("C1","order_upper")]:
        eligible=[k for k in exact if k]
        eligible.sort() # take ties in same fixed ascending key order
        eligible.sort(key=lambda k:exact[k][k0],reverse=True)
        d[arm]={(),*eligible[:m-1]}
        require(len(d[arm])==m==c["equal_count"],"matched candidate count")
    cells=shape_config["shapes"][c["shape"]]["cultivated_gates"]
    stock=shape_config["cases"][i]["stock"]
    def reward(plan):
        require(len({pid for pid,_,_ in plan})==len(plan),"duplicate real ID in saved best")
        for pid,_,p0 in plan:
            require(0<=pid<len(stock) and 1<=p0<=stock[pid][0],"illegal planting")
        return sum(stock[pid][1]-stock[pid][0]+1 for pid,_,_ in plan)
    for label,ks in d.items():
        require(ks=={nk(q) for q in c["keys"][label]},"recovered eligible set")
        first=min(ks,key=lambda k:(-exact[k]["full_value"],k))
        for rec in c["arm"][label].values():
            require(len(ks)==rec["candidates"] and exact[first]["full_value"]==rec["value"]==reward(rec["plan"])
                    and nk(rec["gate"])==first,"selected tuple/value after readback")
    witness_dir={w["name"]:w for w in shape_config["cases"][i]["witnesses"]}
    for w in c["proof_witnesses"]:
        intent=witness_dir[w["name"]]
        require(w["legal"]==intent["legal"] and w["plan"]==intent["plan"],"witness identities")
        if not w["legal"]:
            require(w["literal_order"] is None,"unproved rejected witness carries an order")
        else:
            exact_ops=[]
            occupied=set()
            for pid,site,p0 in w["plan"]:
                exact_ops.append((p0,"plant",pid,site))
                exact_ops.append((stock[pid][1],"harvest",pid,site))
            seen=[]
            event_order=[]
            for day,verb,_,site in w["literal_order"]:
                event_order.append((day,verb=="harvest"))
                if verb=="plant":
                    require(site not in occupied,"literal closed interval")
                    occupied.add(site)
                else:
                    require(site in occupied,"literal harvest identity")
                    occupied.remove(site)
            require(not occupied and event_order==sorted(event_order) and
                    sorted(map(tuple,w["literal_order"]))==sorted(exact_ops),"literal task order or identity")
        witnesses+=1
    if i==2:
        g=next(k for k in d["C1"] if k)
        require(exact[g]["order_upper"]==18 and exact[g]["full_value"]==12 and
                exact[()]["full_value"]==12 and exact[()]["order_upper"]==12,
                "duplicate-ID shortlist upper versus truth")
    totals.update(c["exhaustive_counts"]);met.update(c["primary_counts"])
    rows.append(dict(case=c["case"],keys=len(exact),m=m,gates_s=(c["gate_sizes"]["S"]),
                     values={x:v["first"]["value"] for x,v in c["arm"].items()}))
report=dict(check="7/7 result readback", prior_matched_rows_byte_exact=before_match, witnesses=witnesses,
            raw_initial_sha256=sha256((V1/"results.json").read_bytes()).hexdigest(),
            raw_corrected_sha256=sha256((V2/"results.json").read_bytes()).hexdigest(),
            exact_node_totals=dict(totals), primal_meters=dict(met), comparisons=rows)
print(json.dumps(report,ensure_ascii=True,sort_keys=True,indent=2))
