#!/usr/bin/env python3
"""Static counts from the published AHC045 current 62eq metadata. Never runs a solver."""
import argparse
import csv
from collections import Counter
import hashlib
import io
import json
from pathlib import Path

RANGES={"all":(3,15),"l3_4":(3,4),"l5_6":(5,6),"l7_10":(7,10),"l11_15":(11,15),"l5_15":(5,15)}
ROWS=("1–49","50–149","150–299","300–400")

def summary_meta(joined,rank_eq=62):
    agg={label:Counter({k:0 for k in (
        "n","final_spent","slots_total","exact1","atleast1","atleast2","none",
        "pre_atleast1","pre_has_but_final_none","late_spent_any","late_spent_last",
        "post_room_size_possible","post_room_size_upper_fails","two_big_possible_upper_only",
        "shape_less2_by_known_groups","shape_less2_by_mass_lower_bound"
    )}) for label in RANGES}
    by_l={t:Counter({k:0 for k in (
        "n","exact1","atleast1","atleast2","pre_atleast1","post_room_size_possible","two_big_possible_upper_only"
    )}) for t in range(3,16)}
    by_m={t:Counter({k:0 for k in (
        "n","Lge5","post_slot_and_Lge5","post_slot_Lge5_shape_possible","post_exact1_and_Lge5"
    )}) for t in ROWS}
    his_all=Counter()
    his_L=Counter()
    spent=small=before=after=0
    for size,limit,Q,used,e_small,late,orig_late in joined:
        assert 1<=size<=400 and 3<=limit<=15 and Q==400 and 0<=late<=used<=Q
        assert 0<=e_small<=size
        slack=Q-used
        before_slack=slack+late
        other=size-e_small
        min_cities=3*e_small+other
        assert min_cities<=800
        # Necessary upper bound, not the number of actual large groups.
        at_most_big=min(other,(800-min_cities)//limit)
        pos=at_most_big>=2
        h=by_l[limit]
        h["n"]+=1
        h["exact1"]+=slack==1
        h["atleast1"]+=slack>=1
        h["atleast2"]+=slack>=2
        h["pre_atleast1"]+=before_slack>=1
        h["post_room_size_possible"]+=slack>=1 and pos
        h["two_big_possible_upper_only"]+=pos
        m_bucket=sum(size>z for z in (49,149,299))
        mv=by_m[ROWS[m_bucket]]
        mv["n"]+=1
        mv["Lge5"]+=limit>=5
        mv["post_slot_and_Lge5"]+=limit>=5 and slack>=1
        mv["post_slot_Lge5_shape_possible"]+=limit>=5 and slack>=1 and pos
        mv["post_exact1_and_Lge5"]+=limit>=5 and slack==1
        for name,(a,b) in RANGES.items():
            if not a<=limit<=b:
                continue
            s=agg[name]
            s["n"]+=1
            s["final_spent"]+=used
            s["slots_total"]+=slack
            s["exact1"]+=slack==1
            s["atleast1"]+=slack>=1
            s["atleast2"]+=slack>=2
            s["none"]+=slack==0
            s["pre_atleast1"]+=before_slack>=1
            s["pre_has_but_final_none"]+=before_slack>=1 and slack==0
            s["late_spent_any"]+=late>=1
            s["late_spent_last"]+=late>=1 and slack==0
            s["post_room_size_possible"]+=slack>=1 and pos
            s["post_room_size_upper_fails"]+=slack>=1 and not pos
            s["two_big_possible_upper_only"]+=pos
            s["shape_less2_by_known_groups"]+=other<2
            s["shape_less2_by_mass_lower_bound"]+=not pos and other>=2
        spent+=used
        small+=e_small
        before+=orig_late
        after+=late
        his_all[slack]+=1
        if limit>=5:
            his_L[slack]+=1
    return {"shards_verified_sha256":40,"cases_verified":len(joined),"used_final_sum":spent,
            "eligible_small_sum":small,"original_late_q_sum":before,
            "candidate_terminal_q_sum":after,"comparable_base_rank":rank_eq,
            "agg":agg,"by_l":by_l,"by_m":by_m,
            "slot_counts_hist":{"all":his_all,"Lge5":his_L}}

def get_rows(base):
    pins={}
    for nu in ("AUTHENTIC","AUTHENTIC_POST"):
        text=(base/"checkpoints"/(nu+".sha256")).read_text(encoding="ascii")
        for line in text.splitlines():
            dig,name=line.split()
            assert len(dig)==64 and name not in pins and name.startswith("authentic/audit/")
            pins[name]=dig

    def get(name):
        path="authentic/audit/"+name
        assert path in pins
        raw=(base/path).read_bytes()
        assert hashlib.sha256(raw).hexdigest()==pins[path],path
        return raw.decode("utf-8")

    def collect(stem,parts,block_rows):
        out={}
        for n in range(parts):
            data=get(f"{stem}-{n:02}.csv")
            rr=list(csv.DictReader(io.StringIO(data)))
            assert len(rr)==block_rows
            for row in rr:
                k=row["file"]
                assert len(k)==4 and k.isascii() and k.isdigit() and k not in out
                assert None not in row and all(v is not None for v in row.values())
                out[k]=row
        return out

    Qr=collect("questions",10,300)
    Cr=collect("cases",30,100)
    names={f"{i:04}" for i in range(3000)}
    assert set(Qr)==set(Cr)==names
    joined=[]
    for k in sorted(names):
        a=Qr[k]; b=Cr[k]
        for t in ("m","l"):
            assert a[t]==b[t]
        used=int(b["queries"]); q=int(b["q"])
        fields=("early","boundary_q","exact_small_q","adaptive_q","original_late_q","candidate_late_q")
        cnts=[int(a[f]) for f in fields]
        assert q==400 and cnts==list(map(abs,cnts)) and sum(cnts)==int(a["q"])==used<=q
        sm=int(b["eligible_small"])
        assert sm==int(b["exact_small"])+int(b["subset_small"])
        joined.append((int(a["m"]),int(a["l"]),q,used,sm,cnts[-1],cnts[-2]))
    freqs=summary_meta(joined)
    official=json.loads(get("summary.json"))
    stages=json.loads(get("question-summary.json"))
    assert freqs["cases_verified"]==stages["all"]["n"]==official["n"]==3000
    assert freqs["comparable_base_rank"]==official["candidate"]["rank_eq"]==62
    assert freqs["eligible_small_sum"]==official["eligible_small"]==148720
    assert freqs["used_final_sum"]==stages["all"]["queries"]["q"]==1183191
    assert freqs["original_late_q_sum"]==stages["all"]["queries"]["original_late_q"]
    assert freqs["candidate_terminal_q_sum"]==stages["all"]["queries"]["candidate_late_q"]==11703
    return freqs

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("query_flow_root",type=Path,help="docs/ahc045-query-flow at the documented commit")
    p.add_argument("--expect",type=Path,help="verifies the computed JSON object before writing stdout")
    a=p.parse_args()
    res=get_rows(a.query_flow_root)
    actual=json.loads(json.dumps(res,ensure_ascii=False))
    if a.expect is not None:
        assert actual==json.loads(a.expect.read_text(encoding="utf-8")),"aggregate mismatch"
    print(json.dumps(actual,ensure_ascii=False,indent=2,sort_keys=True))

if __name__=="__main__":
    main()
