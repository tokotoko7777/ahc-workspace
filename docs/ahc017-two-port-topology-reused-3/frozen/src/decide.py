"""Integer version of the frozen 9/3/3 shape gate; no performance estimate."""
def expected(sealed):
    return [(r["file"],d) for r in sealed["selected"] for d in [*r["closed_days_1_based"],0]]

def decide(rows, sealed):
    keys=[(x["case"], x["day"]) for x in rows]
    needed=expected(sealed)
    good=[x for x in rows if x["status"]=="OK"]
    valid=len(good)==12 and keys==needed
    base=dict(closed_day_denominator=9,case_denominator=3,open_controls_denominator=3,
              rows_done=len(good), closed_rows_done=sum(x["day"]!=0 for x in good),
              open_rows_done=sum(x["day"]==0 for x in good), rank_update=False,
              performance_claim=False, manual_next_stage_only=True)
    if not valid:
        return base | dict(status="INCOMPLETE_FAILURE", pass_gate=False, conditions=None,
                           negative_rows=None, closed_totals=None, ten_pct_days=None,
                           risky_cases=None, case_quantities=None)
    all_rows=[x for x in rows]
    closed=[x for x in rows if x["day"]!=0]
    ri=sum(x["topology"]["R"] for x in closed)
    hi=sum(x["topology"]["H"] for x in closed)
    si=sum(x["topology"]["S"] for x in closed)
    xi=sum(x["topology"]["X"] for x in closed)
    negative=[{k:x[k] for k in ("case","day")} for x in all_rows if x["topology"]["S"]<0]
    positives=all(x["topology"]["R"]>0 for x in closed)
    ten=sum(x["topology"]["R"]>0 and 10*x["topology"]["S"]>=x["topology"]["R"] for x in closed)
    cases=[]
    for case in sealed["selected"]:
        f=case["file"]
        ds=[x for x in closed if x["case"]==f]
        assert [q["day"] for q in ds]==case["closed_days_1_based"]
        s=sum(x["topology"]["S"] for x in ds)
        z=sum(x["topology"]["X"] for x in ds)
        cases.append(dict(case=f, closed_days=[q["day"] for q in ds],
                          R=sum(q["topology"]["R"] for q in ds),
                          H=sum(q["topology"]["H"] for q in ds),
                          S=s,X=z,box_numerator=z,box_denominator=s if s>0 else None,
                          box_risk=s<=0 or 4*z>=3*s,nonpositive_savings=s<=0))
    risk=sum(x["box_risk"] for x in cases)
    conditions=dict(no_negative=not negative,closed_denominators_positive=positives,
                    combined_15pct=ri>0 and 20*si>=3*ri,daily_10pct_6_of_9=ten>=6,
                    box_75pct_risk_at_most_one=risk<=1)
    ok=all(conditions.values())
    if ok:
        status="PASS_SHAPE_ONLY"
    elif negative or not positives:
        status="FAIL_BAD_WORK_DENOMINATOR_OR_NEGATIVE"
    elif not conditions["combined_15pct"] or not conditions["daily_10pct_6_of_9"]:
        status="FAIL_CORE_SHRINK"
    else:
        status="HOLD_BOX_PRESSURE"
    return base | dict(status=status,pass_gate=ok,conditions=conditions,negative_rows=negative,
                       closed_totals=dict(R=ri,H=hi,S=si,X=xi),
                       ten_pct_days=ten,risky_cases=risk,case_quantities=cases)
