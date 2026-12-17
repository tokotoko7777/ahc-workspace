#!/usr/bin/env python3
"""Only the artificial timelines and handmade small grids. Never calls natural modes."""
import argparse
import copy
import itertools
import json
from pathlib import Path
import random
import subprocess
import tempfile
import types

import reference as ref
import runner


def invoke_check(binfile,files,dir,suffix,mode="--fixture-case",width=None):
    input_path,old_path=(Path("fixtures")/x for x in files)
    args=[binfile,mode,str(input_path),str(old_path)]
    if width is not None:args.append(str(width))
    proc=subprocess.run(args,capture_output=True,text=True,check=True)
    parsed=json.loads(proc.stdout)
    detail=ref.audit(input_path,old_path,parsed,mode!="--natural-case")
    (dir/(suffix+".cpp.json")).write_text(json.dumps(parsed,sort_keys=True,indent=2)+"\n")
    (dir/(suffix+".reference.json")).write_text(json.dumps(detail,sort_keys=True,indent=2)+"\n")
    return input_path,old_path,parsed,detail


def malformed_is_rejected(f):
    try:f()
    except (ValueError,KeyError,AssertionError,FileExistsError):return
    raise AssertionError("artificial invalid evidence accepted")


def make_geom():
    rng=random.Random(56024)  # artificial timelines only, not official input seeds
    cases=[
        ("one_and_two",7,2,1,[([0],[3])],100000,1200000),
        ("two_not_one",6,1,1,[([0],[1]),([4],[5])],100000,1200000),
        ("gap_failure",4,1,1,[([0,1],[2,3])],100000,1200000),
        ("both_ends",50,24,1,[(list(range(24))+[49],list(range(24,49)))],100000,1200000),
        ("span_25",52,24,1,[([0,24],[26,51])],100000,1200000),
        ("no_conflicts",5,1,1,[],100000,1200000),
        ("no_possible_gap",2,2,1,[([0],[1])],100000,1200000),
        ("capped_starts",7,2,1,[([0],[3])],0,1200000),
        ("capped_touches",4,1,1,[([0,1],[2,3])],100000,0),
    ]
    for idx in range(1000):
        X=rng.randrange(3,21); w=rng.randrange(1,min(8,X)+1); gap=rng.randrange(1,min(4,X)+1)
        time=list(range(X));rng.shuffle(time)
        cs=[]
        groups=rng.randrange(0,min(4,X//2)+1)
        if groups:
            assign=[(g,s) for g in range(groups) for s in range(2)]
            assign += [rng.choice(assign+[(None,None)]) for _ in range(X-len(assign))]
            rng.shuffle(assign)
            cs=[[[],[]] for _ in range(groups)]
            for t,(g,s) in zip(time,assign):
                if g is not None:cs[g][s].append(t)
            cs=[(sorted(a),sorted(b)) for a,b in cs]
        cases.append((f"random_{idx}",X,w,gap,cs,
                      100000 if idx%5 else rng.randrange(0,25),
                      1200000 if idx%7 else rng.randrange(0,70)))
    return cases


def batch(binary,out):
    cases=make_geom()
    tape=[str(len(cases))]
    for _,X,w,gap,cs,b1,b2 in cases:
        tape.append(f"{X} {w} {gap} {len(cs)} {b1} {b2}")
        for group in cs:
            for side in group:tape.append(" ".join(map(str,[len(side),*side])))
    raw=subprocess.run([binary,"--synthetic-batch"],input="\n".join(tape)+"\n",
                       check=True,capture_output=True,text=True).stdout.splitlines()
    assert len(raw)==len(cases)
    verdicts=[];capped=0;positive=0;exact_no=0;reference_brute_no=0
    for (name,X,w,gap,cs,b1,b2),row in zip(cases,map(json.loads,raw)):
        brute=ref.brute_geom(cs,X,w,gap)
        for kmax in (1,2):
            exact=ref.range_oracle(cs,X,w,gap,kmax,[400000])
            assert exact==brute[kmax-1], (name,"independent solvers differ",kmax)
        assert row["starts"]<=b1 and row["updates"]+row["witness_reads"]<=b2
        for kind,kmax in (("one",1),("two",2)):
            verdict=row[kind]
            certificate=row[kind+"_certificate"]
            brute_value=brute[kmax-1]
            reference_brute_no+=not brute_value
            if verdict=="yes":
                assert brute_value and certificate is not None
                ref.verify_cover(cs,X,w,gap,[certificate] if kmax==1 else certificate)
                positive+=1
            elif verdict=="no":
                assert not brute_value and row["geometry_completed"] and certificate is None
                exact_no+=1
            else:
                assert verdict=="unknown" and not row["geometry_completed"] and certificate is None
                capped+=1
        verdicts.append({"name":name,"length":X,"width":w,"gap":gap,"brute":list(brute),"cpp":row})
    assert verdicts[1]["brute"]==[False,True] and verdicts[2]["brute"]==[False,False]
    assert all(r["cpp"]["one"]=="unknown" for r in verdicts[7:9])
    (out/"geometry-readback.jsonl").write_text("".join(json.dumps(x,sort_keys=True)+"\n" for x in verdicts))
    return {"timeline_fixtures":len(cases),"oracle_agreement_states":2*len(cases),"verified_positive":positive,
            "verified_exact_no":exact_no,"reported_unknown":capped,"oracle_negative_states":reference_brute_no}


def retire_count(f,old,windows,fixed_route=False):
    """Full old-to-Q1 rule table enumeration, solely 4x4 proof; never applied to the natural gate."""
    _,old_events,arr=ref.trace(f,old)
    C,_,initial,_=old
    outside={}
    for e in old_events:
        if ref.inside(e[0],windows):continue
        key=(e[3],0)
        rule=(e[5],0,e[7])
        if key in outside and outside[key]!=rule:return 0,0
        outside[key]=rule
    loose=[(i,0) for i in range(C) if (i,0) not in outside]
    test=valid=0
    for opts in itertools.product([None,*itertools.product(range(C),[0],range(5))],repeat=len(loose)):
        table={**outside,**{k:v for k,v in zip(loose,opts) if v is not None}}
        status,now,arrivals=ref.trace(f,(C,1,initial,table))
        test+=1
        if status!="shortest" or arrivals!=arr or len(now)!=len(old_events):continue
        if fixed_route and any(a[1:3]!=b[1:3] for a,b in zip(old_events,now)):continue
        edited=False; match=True
        for prev,act in zip(old_events,now):
            t=prev[0]
            if ref.inside(t,windows):
                edited=True
            else:
                z=prev.copy();z[4]=z[6]=0
                if z!=act:match=False
            if t in {v for w in windows for v in w} and prev[1]!=act[1]:match=False
        if edited and match:valid+=1
    return test,valid


def integration(binary,result):
    fi,fp,paper_w1,w1=invoke_check(binary,("paper.in","paper.old"),result,"paper-w1",width=1)
    _,_,paper_w2,w2=invoke_check(binary,("paper.in","paper.old"),result,"paper-w2",width=2)
    _,_,paper_w24,_=invoke_check(binary,("paper.in","paper.old"),result,"paper-w24")
    _,_,unfired,u=invoke_check(binary,("paper.in","paper.unfired"),result,"paper-unfired")
    _,_,wall,w=invoke_check(binary,("wall.in","wall.shortest"),result,"wall-shortest")
    _,_,wait,ww=invoke_check(binary,("wall.in","wall.wait"),result,"wall-wait")
    _,_,misrange,m=invoke_check(binary,("paper.in","paper.old"),result,"strict-rejects-small",mode="--natural-case")
    assert paper_w1["G_case"] and not paper_w1["F_case"] and not paper_w1["L_case"]
    assert paper_w2["G_case"] and paper_w2["F_case"] and paper_w2["L_case"]
    assert paper_w24["G_case"] and paper_w24["F_case"]
    assert unfired["e0_pairs"]==1 and not unfired["G_case"] and u["status"]=="all_positives_match"
    assert wall["X"]==3 and wall["replay_status"]=="shortest" and w["events"]==3
    assert wait["replay_status"]=="legal_nonshortest" and ww["events"]==4 and wait["trace"][0][1:3]==[0,0]
    assert wait["trace"][1][3:5]==[1,1]
    assert misrange=={"replay_status":"input_invalid"} and m["status"]=="matched_input_invalid"
    with tempfile.TemporaryDirectory() as dd:
        dp=Path(dd)
        txt=fp.read_text().splitlines()
        txt[0]="4 2 6";txt.append(txt[5])
        dup=dp/"dup.old";dup.write_text("\n".join(txt)+"\n")
        incomplete=dp/"incomplete.old";incomplete.write_text("4 2 0\n"+"\n".join(txt[1:5])+"\n")
        for path,expected in [(dup,"parent_invalid"),(incomplete,"incomplete")]:
            proc=subprocess.run([binary,"--fixture-case",str(fi),str(path)],capture_output=True,text=True,check=True)
            j=json.loads(proc.stdout)
            assert j["replay_status"]==expected and ref.audit(fi,path,j,True)["status"]=="matched_"+expected
    # False positive and false completed negative both trigger verification failure.
    bad=copy.deepcopy(paper_w2)
    row=bad["attempted_pairs"][0]
    row["two_certificate"]=[[0,3],[6,7]]
    malformed_is_rejected(lambda:ref.audit(fi,fp,bad,True))
    bad=copy.deepcopy(paper_w2)
    row=bad["attempted_pairs"][0]
    row["two"]="no";row["two_certificate"]=None;row["witnesses"]=[]
    malformed_is_rejected(lambda:ref.audit(fi,fp,bad,True))
    bad=copy.deepcopy(paper_w2)
    bad["trace"][5][4]^=1
    malformed_is_rejected(lambda:ref.audit(fi,fp,bad,True))
    bad=copy.deepcopy(paper_w2)
    link=next(r for r in bad["attempted_pairs"][0]["witnesses"] if r["links"])
    link["links"][0][2]=0
    malformed_is_rejected(lambda:ref.audit(fi,fp,bad,True))
    f=ref.parsed_input(fi,True)
    old=ref.parsed_parent(fp,f[0],f[2])
    short1=retire_count(f,old,((3,4),(6,7)))
    joint=retire_count(f,old,((3,5),(6,7)))
    fixed=retire_count(f,old,((3,5),(6,7)),True)
    assert (short1,joint,fixed)==((21,0),(21,1),(21,0))
    nxt=ref.parsed_parent("fixtures/paper.new",f[0],f[2])
    w_n,t_n,a_n=ref.trace(f,nxt)
    assert w_n=="shortest" and len(t_n)==7 and a_n==[0,2,3,5,7]
    assert (old[0]+old[1],nxt[0]+nxt[1])==(6,5)
    return {"fixture_modes":9,"manually_corrupted_rejections":4,"retirement_tables":{
        "one_step_windows":short1,"two_windows_joint":joint,"two_windows_fixed_route":fixed}}


def runner_checks():
    # IDs are simple artificial counters; SHA seed issuance is intentionally not called.
    rows=runner.raw_rows([{"index":i,"seed":i+1000} for i in range(24)])
    assert runner.summary(rows)["denominator"]==24 and not runner.summary(rows)["advance_to_next_fixed_only"]
    malformed_is_rejected(lambda:runner.summary(rows[:-1]))
    for i,row in enumerate(rows):
        row.update(case_status="ok",replay_status="shortest",verifier_status="all_positives_match",
                   G_case=i<8,F_case=i<6,L_case=i<3,pair_screen_complete=i<20)
    assert runner.summary(rows)["advance_to_next_fixed_only"]
    rows[23]["case_status"]="independent_failed"
    assert not runner.summary(rows)["advance_to_next_fixed_only"] and runner.summary(rows)["denominator"]==24
    rows[23]["case_status"]="ok"
    rows[2]["L_case"]=False
    assert not runner.summary(rows)["advance_to_next_fixed_only"]
    with tempfile.TemporaryDirectory() as d:
        mark=Path(d)/"ATTEMPT"
        runner.declare_once(mark)
        malformed_is_rejected(lambda:runner.declare_once(mark))
    malformed_is_rejected(lambda:runner.freeze(types.SimpleNamespace(explicit_parent_go=False)))
    malformed_is_rejected(lambda:runner.run_natural(types.SimpleNamespace(explicit_parent_go=False)))
    return {"full_denominator":24,"missing_is_not_a_pass":True,"duplicate_launch_rejected":True,
            "no_unapproved_id_or_gen_path":True}


def main():
    ap=argparse.ArgumentParser();ap.add_argument("binary");ap.add_argument("results",type=Path)
    args=ap.parse_args()
    args.results.mkdir(parents=True,exist_ok=True)
    report={"artificial_only":True,"geometric":batch(args.binary,args.results),
            "integration":integration(args.binary,args.results),"dispatch":runner_checks()}
    (args.results/"SYNTHETIC_SUMMARY.json").write_text(json.dumps(report,indent=2,sort_keys=True)+"\n")
    print(json.dumps(report,sort_keys=True))


if __name__=="__main__":
    main()
