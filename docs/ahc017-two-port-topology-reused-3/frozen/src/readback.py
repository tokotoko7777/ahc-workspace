"""Re-read persisted tables, evaluate gate independently from component terms."""
from collections import defaultdict
from hashlib import sha256
import json

def insist(ok,msg):
    if not ok:
        raise ValueError(msg)

def verify(directory, sealed):
    artifacts=("PAYLOAD_RECEIPT.json","PRIMARY.json","INDEPENDENT.json","DECISION.json",
               "ROW_JOURNAL.jsonl","SYNTHETIC_QA.json")
    raw={name:(directory/name).read_bytes() for name in artifacts}
    check, stream, independent, choice, qa=(json.loads(raw[f]) for f in
        ("PAYLOAD_RECEIPT.json","PRIMARY.json","INDEPENDENT.json","DECISION.json","SYNTHETIC_QA.json"))
    tape=[json.loads(line) for line in raw["ROW_JOURNAL.jsonl"].splitlines()]
    insist(tape==[{"walk":a,"dsu":b} for a,b in zip(stream,independent,strict=True)],"readback journal differs")
    order=[(r["file"],d) for r in sealed["selected"] for d in (*r["closed_days_1_based"],0)]
    insist(len(order)==12 and len(set(order))==12,"readback slot shape")
    insist(order==[(x["case"],x["day"]) for x in stream]==[(x["case"],x["day"]) for x in independent],"sealed slots")
    ok_rows=0; case_terms=defaultdict(list); ns=[]; closed_10=0; closed_pos=True
    case_by_file={r["file"]:r for r in sealed["selected"]}
    for w,d in zip(stream,independent,strict=True):
        insist(w["status"]==d["status"],"method completion differs")
        if w["status"]!="OK":
            insist(w.get("topology") is None and d.get("topology") is None,"partial as result")
            continue
        p,q = w["topology"],d["topology"]
        insist(p==q and p["day"]==w["day"],"canonical tables differ")
        i=w["case"]; day=w["day"]
        insist(q["n"]==case_by_file[i]["N"] and q["m"]+q["closed_edges"]==case_by_file[i]["M"],
               "day header identity")
        if day==0:
            insist(q["closed_edges"]==0,"all-open control mislabel")
        # Recompute from independently recovered component port counts / bucket counts.
        src= sum(2*s["m"]*s["n"] for s in q["per_component"])
        dst= sum(2*s["core_edges"]*s["p"] for s in q["per_component"])
        box= sum(s["p"]*s["buckets"]+s["buckets"]*(s["buckets"]-1)//2 for s in q["per_component"])
        diff=src-dst
        insist([src,dst,diff,box]==[q[k] for k in ("R","H","S","X")],"integer work readback")
        if diff<0:
            ns.append({"case":i,"day":day})
        if day!=0:
            case_terms[i].append((day,src,dst,diff,box))
            closed_10+=int(src>0 and diff*100>=10*src)
            closed_pos=closed_pos and src>0
        ok_rows+=1
    insist((choice["closed_day_denominator"],choice["case_denominator"],choice["open_controls_denominator"])
           ==(9,3,3), "readback fixed denominators")
    insist(choice["rows_done"]==ok_rows,"readback coverage")
    insist(choice["closed_rows_done"]==sum(len(v) for v in case_terms.values()),"readback closed coverage")
    insist(choice["open_rows_done"]==ok_rows-choice["closed_rows_done"],"readback open coverage")
    if ok_rows!=12:
        insist(choice["pass_gate"] is False and choice["status"]=="INCOMPLETE_FAILURE","failed row omitted")
    else:
        insist(qa["ok"] and check["all_payloads_match"], "declared pass without preconditions")
        total=[0]*4;risky=0
        for spec,gate in zip(sealed["selected"],choice["case_quantities"],strict=True):
            i=spec["file"]
            vals=case_terms[i]
            ds=[v[0] for v in vals]
            insist(ds==spec["closed_days_1_based"]==gate["closed_days"] and i==gate["case"],"wrong case denominator")
            agg=[sum(v[j] for v in vals) for j in range(1,5)]
            insist(agg==[gate[x] for x in ("R","H","S","X")],"case quantities readback")
            bad=agg[2]<=0 or agg[3]*100>=agg[2]*75
            insist(bad==gate["box_risk"] and (agg[2] if agg[2]>0 else None)==gate["box_denominator"] and
                   agg[3]==gate["box_numerator"],"risk threshold readback")
            risky+=int(bad)
            total=[x+y for x,y in zip(total,agg)]
        flags=dict(no_negative=not ns,closed_denominators_positive=closed_pos,
                   combined_15pct=total[0]>0 and total[2]*100>=total[0]*15,
                   daily_10pct_6_of_9=closed_10>=6,box_75pct_risk_at_most_one=risky<2)
        insist(flags==choice["conditions"] and all(flags.values())==choice["pass_gate"],"gate flags readback")
        insist(ns==choice["negative_rows"] and closed_10==choice["ten_pct_days"] and
               risky==choice["risky_cases"],"gate classification readback")
        insist(total==[choice["closed_totals"][x] for x in ("R","H","S","X")],"closed totals readback")
    return dict(status="READBACK_OK",paired_successes=ok_rows,ordered_slots=order,
                digest={k:sha256(v).hexdigest() for k,v in raw.items()},
                fixed_denominators=[9,3,3], original_comparison=choice["status"],
                rank_update=False, performance_claim=False)
