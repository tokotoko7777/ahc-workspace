#!/usr/bin/env python3
"""Check that the isolated one-shot survey differs only after a common prefix."""
import argparse
import csv
import json
from pathlib import Path
from benchmark import save

def lines(p):
    return [line.split() for line in p.read_bytes().splitlines()
            if line.strip() and not line.strip().startswith(b"#")]

def main():
    p=argparse.ArgumentParser()
    p.add_argument("work",type=Path)
    work=p.parse_args().work
    cases=list(csv.DictReader((work/"cases.csv").open()))
    cases={r["seed"]:r["file"] for r in cases}
    out=[]
    report={}
    for cohort in ("dev","holdout"):
        scores=list(csv.DictReader((work/(cohort+".csv")).open()))
        control={r["seed"]:r for r in scores if r["arm"]=="guess"}
        n0=n1=0
        vals=[]
        for r in scores:
            if r["arm"]!="survey":continue
            x=control[r["seed"]]
            a=lines(work/(cases[r["seed"]]+".guess.txt"))
            b=lines(work/(cases[r["seed"]]+".survey.txt"))
            q=[i for i,line in enumerate(b) if line[0]==b"q" and int(line[1])>=2]
            if not q:
                assert a==b and r["score"]==x["score"]
                n0+=1
                continue
            assert len(q)==1
            i,=q
            assert a[:i]==b[:i] and a[i][0]==b"a"
            assert all(z[0]==b"a" for z in a[i:]+b[i+1:])
            assert 1<=len(a[i:])<=2 and 1<=len(b[i+1:])<=2
            n1+=1
            wrong0=len(a[i:])-1;wrong1=len(b[i+1:])-1
            premium=float(r["fractional"])
            d=float(r["cost"])-float(x["cost"])
            assert abs(d-(premium+wrong1-wrong0))<1e-9
            n=int(r["n"]);k=int(b[i][1])
            z=dict(cohort=cohort,seed=r["seed"],n=n,m=int(r["m"]),eps=float(r["eps"]),common_ops=i,
                   query_size=k,survey_cost=premium,guess_end_wrong=wrong0,survey_end_wrong=wrong1,
                   realized_cost_delta=d,expected_saved=float(r['gain_micros'])/1e6,answer_same=int(a[i]==b[i+1]))
            vals.append(z);out.append(z)
        report[cohort]=dict(identical_without_survey=n0,isolated_binary_survey=n1,
                            prefix_matched=n0+n1,wins=sum(r["realized_cost_delta"]<0 for r in vals),
                            losses=sum(r["realized_cost_delta"]>0 for r in vals),
                            control_wrong=sum(r["guess_end_wrong"] for r in vals),
                            survey_wrong=sum(r["survey_end_wrong"] for r in vals),
                            survey_cost=sum(r["survey_cost"] for r in vals),
                            realized_saved=-sum(r["realized_cost_delta"] for r in vals),
                            expected_saved=sum(r["expected_saved"] for r in vals))
    save(work/"isolated-binary.csv",out)
    (work/"isolated-binary-summary.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2))

if __name__=="__main__":
    main()
