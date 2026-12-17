#!/usr/bin/env python3
"""Read existing artificial outputs and check new paper ghosts. No scorer binary."""
import argparse
from fractions import Fraction as F
from hashlib import sha256
from math import sqrt
import json
from pathlib import Path
from q20_integer_failure_replay import (Reject, parent_input, witness, exact_replay,
                                        frozen_v1_volume_only)
from q20_ieee_mass import concrete_reference, model, rn, rnsqrt, p2

RUST = "06d45723d5927c0a7cee6cf0eebc7fcdef739e602c585b6137eec82bb6e5a762"
SAFETY = "fc1ba3687b124dcb27afbd305ded21d85d53e09371b77060f28bbb7efbf8264f"
MATRIX = "3c3e5b3bf0a45ebd57e872253ce962468c5a55c425615d93c4d676c532784936"

CORNERS=((0,0,0),(100000,0,0),(0,100000,0),(0,0,100000))
GHOST_COLORS=(CORNERS[1],CORNERS[2],CORNERS[0],CORNERS[3])
GHOST_GOALS=(GHOST_COLORS[0],)+(GHOST_COLORS[1],)*999
MIXED6_Y=((50000,35000,0),(30000,50000,0),(65000,0,25000),
          (5000,45000,0),(0,0,100000),(50000,30000,0))


def layout(open_row=False):
    a=[]
    for r in range(20):
        a.append(" ".join(["0" if not r and open_row else "1"]*19))
    a.extend([" ".join(["1"]*20)]*19)
    return a


def ghost(merge_into_well):
    rows=layout(True)
    rows.append("1 0 0 0")
    for c in (9,4,14):
        rows.append(f"4 0 {c} 0 {c+1}")
    for g in range(0,20,5):
        for c in range(g,g+4):
            rows.append(f"4 0 {c} 0 {c+1}")
    for c in range(19):
        rows.append(f"4 0 {c} 0 {c+1}")
    rows.extend(("2 0 0","4 0 0 0 1"))
    if merge_into_well:
        rows.extend(("4 0 0 1 0","1 1 0 1","2 1 0"))
    else:
        rows.extend(("1 0 0 1","2 0 0"))
    rows.extend(("1 2 0 1","2 2 0")*998)
    return ("\n".join(rows)+"\n").encode("ascii")


def pure():
    return ("\n".join(layout()+["1 0 0 0","2 0 0"])+"\n").encode("ascii")


def val(x):return F.from_float(float.fromhex(x))


def replay_case(name,raw,p,y,T,D,source="both",watch=()):
    proof=model(raw,p,y,T,D,source,watch)
    check_modes=("parsed","generator") if source=="both" else (source,)
    oracle={}
    for mode in check_modes:
        ref=concrete_reference(raw,p,y,T,D,mode,watch)
        lo,hi=proof["score"]
        assert lo<=ref["score"]<=hi,(name,source,mode,proof,ref["score"])
        f,g=map(F,proof["machine_scaled_error_exact"])
        assert f<=ref["error"]<=g
        for op,step in ref["patches"].items():
            box=proof["focus"][op]
            assert box["vol"]==step["vol"],(name,op,box,step)
            for mb,concrete in zip(box["mass_boxes"],step["mass"]):
                for (l,u),mass in zip(mb,concrete):
                    assert val(l)<=mass<=val(u),(name,op,mass,l,u)
            if step["colour"] is not None:
                for (l,u),c in zip(box["colour_boxes"],step["colour"]):
                    assert val(l)<=F.from_float(c)<=val(u),(name,op,l,u,c)
        oracle[mode]=dict(score=ref["score"],error=str(ref["error"]),
                          selected={op:dict(vol=row["vol"],colour=row["colour"])
                                    for op,row in ref["patches"].items()})
    return dict(id=name,model=proof,scalar_reference=oracle)


def arithmetic_unit():
    cases=[F(0),F(1,100000),F(3,100000),F(99999,100000),p2(-1075),
           3*p2(-1075),5*p2(-1075),ONE(),-ONE(),3*p2(-1024)-p2(-1075),
           p2(32)+p2(-21)]
    for x in cases:
        assert rn(x)==F.from_float(float(x)),x
    # At a constructed sqrt midpoint the even significand wins exactly.
    for a in (ONE(),ONE()+p2(-52),p2(-400),p2(7)+p2(-45)):
        u=p2(a.numerator.bit_length()-a.denominator.bit_length()-52)
        mid=a+u/2
        b=a+u
        assert rnsqrt(mid*mid)==(a if int(a/u)%2==0 else b)
        assert rnsqrt(a*a)==a and rnsqrt(b*b)==b
    for a in [(i*i+1)*0.000027 for i in range(1,100)]:
        assert rnsqrt(F.from_float(a))==F.from_float(sqrt(a))


def ONE():return F(1)


def main():
    pa=argparse.ArgumentParser()
    pa.add_argument("--official-lib",required=True,type=Path)
    pa.add_argument("--previous-safety-out",required=True,type=Path)
    pa.add_argument("--matrix-evidence",required=True,type=Path)
    a=pa.parse_args()
    assert sha256(a.official_lib.read_bytes()).hexdigest()==RUST
    arithmetic_unit()
    cases=[]
    cases.append(replay_case("paper_dry",witness(),CORNERS,(CORNERS[0],)*1000,4000,10,watch=(4,5)))
    assert cases[-1]["model"]["score"]==[1,1] and cases[-1]["model"]["mathematical_and_machine_model_agree"]
    assert frozen_v1_volume_only(witness(),4,4000)["op"]==5
    for separate,last in ((True,44),(False,43)):
        label="paper_ghost_transfer" if separate else "paper_ghost_capped_add"
        cases.append(replay_case(label,ghost(separate),GHOST_COLORS,GHOST_GOALS,4000,120,
                                 watch=tuple(range(39,last+1))))
        z=cases[-1]
        assert z["model"]["score"]==[1,1] and z["model"]["mathematical_and_machine_model_agree"]
        for origin, ref in z["scalar_reference"].items():
            traces=ref["selected"]
            assert F.from_float(float.fromhex(traces[40]["vol"][1]))==p2(-51)
            assert F.from_float(traces[last]["colour"][0])==rn(p2(-51)/20)>0
            assert val(z["model"]["focus"][last]["colour_boxes"][0][1])>0
    assert sum(cases[1]["model"]["out"][x] for x in ("O","V"))==3040
    assert sum(cases[2]["model"]["out"][x] for x in ("O","V"))==3039
    with_half=((15,0,0),)
    for kind,expect in (("parsed",[2,2]),("generator",[3,3]),("both",[2,3])):
        cases.append(replay_case(f"half_boundary_{kind}",pure(),CORNERS,with_half,2,10,source=kind))
        assert cases[-1]["model"]["out"]["mathematical_lo"]==3
        assert cases[-1]["model"]["score"]==expect
    assert not cases[-1]["model"]["mathematical_and_machine_model_agree"]
    assert not cases[-3]["model"]["mathematical_and_machine_model_agree"]
    # Formed by a human 1:2 split, not an input from the contest's generator.
    try:
        model(witness(True),CORNERS,(CORNERS[0],)*1000,4000,10)
    except Reject as reason:
        assert str(reason)=="split not integral in 1/20 units"
        rejected=str(reason)
    else:
        raise AssertionError("out-of-domain split certified")

    saved=a.previous_safety_out.read_bytes()
    assert sha256(saved).hexdigest()==SAFETY
    pd=saved.split(b"BOARD ok complete ",1)[1].split(b"\n",1)[1].removesuffix(b"END ok\n")
    cases.append(replay_case("existing_mixed6",pd,CORNERS,MIXED6_Y,1000,120,watch=(61,)))
    assert cases[-1]["model"]["score"]==[241,241] and cases[-1]["model"]["mathematical_and_machine_model_agree"]
    msrc=(a.matrix_evidence/"summary.json").read_bytes()
    assert sha256(msrc).hexdigest()==MATRIX
    done=set()
    for i,z in enumerate(json.loads(msrc)["rows"]):
        name=z["id"]
        if not z["whole_complete"] or name in done:continue
        assert name in ("mono15","mono20")
        done.add(name)
        p,y,T,D=parent_input((a.matrix_evidence/"old"/name/"fixture/stdout").read_bytes())
        raw=(a.matrix_evidence/"probes"/f"{i:02d}-{name}-{z['context']}-{z['arm']}"/"candidate.out").read_bytes()
        assert sha256(raw).hexdigest()==z["candidate_sha"]
        cases.append(replay_case(f"existing_{name}",raw,p,y,T,D))
        assert cases[-1]["model"]["score"]==[1,1] and cases[-1]["model"]["mathematical_and_machine_model_agree"]
    assert done=={"mono15","mono20"}
    print(json.dumps(dict(scope="artificial exact arithmetic with binary64 primitive model",
                          official_executed=False,powi2_lowering_pinned=False,
                          official_source_sha=RUST,no_adoption=True,bad_scope=rejected,cases=cases),
                     sort_keys=True,indent=2))


if __name__=="__main__":
    main()
