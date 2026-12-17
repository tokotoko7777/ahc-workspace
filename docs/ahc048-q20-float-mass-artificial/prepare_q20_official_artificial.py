#!/usr/bin/env python3
"""Prepare a fixed artificial official cross-check, or read already obtained logs."""
import argparse
from fractions import Fraction as F
from hashlib import sha256
import json
from pathlib import Path
import struct

from q20_ieee_mass import model, p2, rn
from q20_integer_failure_replay import Reject, witness
from prove_q20_machine_artificial import CORNERS, GHOST_COLORS, GHOST_GOALS, MIXED6_Y, SAFETY, ghost, layout

CHECK = ("dry", "ghost_transfer", "ghost_capped", "mixed6_padded", "half_padded", "nonintegral_domain")
PART = F(1,1 << 51)


def sha(b):return sha256(b).hexdigest()


def dump(x):return (json.dumps(x,indent=2,sort_keys=True)+"\n").encode("utf-8")


def input_file(C,Y,T,D):
    def tok(x): return f"{x//100000}.{x%100000:05}"
    head=f"20 {len(C)} {len(Y)} {T} {D}\n"
    return (head+"".join(" ".join(map(tok,p))+"\n" for p in (*C,*Y))).encode("ascii")


def stages(safety):
    p=safety.read_bytes()
    assert sha(p)==SAFETY
    small=p.split(b"BOARD ok complete ",1)[1].split(b"\n",1)[1].removesuffix(b"END ok\n")
    extra=b"1 19 0 0\n2 19 0\n"*(1000-len(MIXED6_Y))
    pads=b"1 0 0 0\n2 0 0\n"*1000
    half=("\n".join(layout())+"\n").encode("ascii")+pads
    out=[
        (CHECK[0],witness(),CORNERS,(CORNERS[0],)*1000,4000,10,1,2003,1000),
        (CHECK[1],ghost(True),GHOST_COLORS,GHOST_GOALS,4000,120,1,2040,1000),
        (CHECK[2],ghost(False),GHOST_COLORS,GHOST_GOALS,4000,120,1,2039,1000),
        (CHECK[3],small+extra,CORNERS,MIXED6_Y+(CORNERS[0],)*994,4000,120,241,2062,1002),
        (CHECK[4],half,CORNERS,((15,0,0),)+(CORNERS[0],)*999,4000,10,2,2000,1000),
        (CHECK[5],witness(True),CORNERS,(CORNERS[0],)*1000,4000,10,1,2003,1000),
    ]
    assert tuple(x[0] for x in out)==CHECK
    return out


def prepare(safety,root):
    items={}
    cases=stages(safety)
    root.mkdir()
    for key,raw,C,Y,T,D,ref,O,V in cases:
        wire=input_file(C,Y,T,D)
        if key==CHECK[-1]:
            try:
                model(raw,C,Y,T,D)
            except Reject as e:
                assert str(e)=="split not integral in 1/20 units"
                domain="out-of-domain for new certificate, expected legal official output"
            else:
                raise RuntimeError("negative certificate fixture passed")
            oracle=None;model_measure=None
        else:
            parsed=model(raw,C,Y,T,D,source="parsed")
            both=model(raw,C,Y,T,D,source="both")
            assert parsed["score"]==[ref,ref]
            assert (parsed["out"]["O"],parsed["out"]["V"],parsed["out"]["H"])==(O,V,1000)
            want=not key.startswith("half")
            assert both["mathematical_and_machine_model_agree"]==want
            if not want:
                assert (both["out"]["mathematical_lo"],both["score"])==(3,[2,3])
            domain="Q20 integer certificate domain"
            oracle=parsed["machine_scaled_error_exact"]
            model_measure=both["score"]
        (root/(key+".in")).write_bytes(wire)
        (root/(key+".out")).write_bytes(raw)
        items[key]=dict(input_sha256=sha(wire),output_sha256=sha(raw),H=1000,T=T,D=D,O=O,V=V,
                        expected_official_local_parsed=ref,integer_domain=domain,
                        parsed_scaled_error_range=oracle,input_union_score_range=model_measure)
    (root/"roster.json").write_bytes(dump(items))
    print(sha((root/"roster.json").read_bytes()),"artificial-fixtures-prepared",len(items))


def unhex(token):
    return F.from_float(struct.unpack(">d",int(token,16).to_bytes(8,"big"))[0])


def verify(root,logs):
    raw=(root/"roster.json").read_bytes()
    cases=json.loads(raw)
    assert set(cases)==set(CHECK)
    evidence={}
    for key in CHECK:
        z=cases[key]
        assert sha((root/(key+".in")).read_bytes())==z["input_sha256"]
        assert sha((root/(key+".out")).read_bytes())==z["output_sha256"]
        att=(logs/(key+".log")).read_bytes()
        lines=att.decode("ascii").splitlines()
        result=[s.split() for s in lines if s.startswith("RESULT ")]
        assert len(result)==1
        _,score,V,H,O,code=result[0]
        assert tuple(map(int,(score,V,H,O)))==(z["expected_official_local_parsed"],z["V"],z["H"],z["O"])
        scale_model=z["parsed_scaled_error_range"]
        if scale_model is not None:
            lo,hi=map(F,scale_model)
            assert lo<=unhex(code)<=hi,(key,code,scale_model)
        if key.startswith("ghost"):
            a=[s.split() for s in lines if s.startswith("T40_VOL ")]
            b=[s.split() for s in lines if s.startswith("SECOND_CMY ")]
            assert len(a)==len(b)==1
            assert unhex(a[0][1])==PART and tuple(map(unhex,b[0][1:]))==(rn(PART/20),F(1),F(0))
        evidence[key]=dict(score=int(score),V=int(V),H=int(H),O=int(O),scaled_bits=code,
                           raw_log_sha256=sha(att),novel_gate=False)
    print(dump(dict(fixture_roster_sha256=sha(raw),official_artificial=evidence,
                    scope="artificial local diagnostic, not a rank or deployment decision")).decode("utf-8"),end="")


def main():
    p=argparse.ArgumentParser()
    sub=p.add_subparsers(dest="cmd",required=True)
    a=sub.add_parser("prepare")
    a.add_argument("safety",type=Path)
    a.add_argument("root",type=Path)
    a=sub.add_parser("verify")
    a.add_argument("root",type=Path)
    a.add_argument("logs",type=Path)
    c=p.parse_args()
    if c.cmd=="prepare":prepare(c.safety,c.root)
    else:verify(c.root,c.logs)


if __name__=="__main__":
    main()
