#!/usr/bin/env python3
"""Fixed artificial C++/independent Python comparison. No official or timed gate."""
import argparse
from fractions import Fraction as F
from hashlib import sha256
import json
from pathlib import Path
import struct
import subprocess

from prepare_q20_official_artificial import stages
from q20_ieee_mass import model,p2,rn

F2=F


def att(raw):return sha256(raw).hexdigest()
def dump(obj):return (json.dumps(obj,sort_keys=True,indent=2)+"\n").encode("utf-8")


def interpreted(bits):
    return F.from_float(struct.unpack(">d",int(bits).to_bytes(8,"big"))[0])


def parse(raw,sentinel):
    line=raw.decode("ascii").strip()
    marker,*content=line.split()
    assert marker==sentinel,(sentinel,line)
    row={}
    for part in content:
        k,v=part.split("=",1)
        assert k not in row
        try:row[k]=int(v)
        except ValueError:row[k]=v
    return row


def run(exe,args,path):
    p=subprocess.run([str(exe),*map(str,args)],stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    path.with_suffix(".log").write_bytes(p.stdout)
    path.with_suffix(".err").write_bytes(p.stderr)
    p.check_returncode()
    return p.stdout


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("binary",type=Path)
    parser.add_argument("prior_safety_out",type=Path)
    parser.add_argument("pinned_artificial_plan",type=Path)
    parser.add_argument("out",type=Path)
    args=parser.parse_args()
    exe=args.binary.resolve()
    out=args.out
    out.mkdir()
    pinned=json.loads(args.pinned_artificial_plan.read_bytes())
    check_order=[q["id"] for q in pinned]
    selftest=parse(run(exe,["selftest"],out/"selftest"),"SELFTEST")
    assert selftest==dict(old_kept=12,strict_model_control=1,phase_cuts=5,
                          allocation=1,isqrt_u128="ok",fp_rne="ok",half_refused=1,no_deployment=1)
    cases=stages(args.prior_safety_out)
    assert [q[0] for q in cases]==check_order
    evidence=[]
    for row,(key,raw,C,Y,T,D,local,O,V) in zip(pinned,cases):
        from prepare_q20_official_artificial import input_file
        inp=input_file(C,Y,T,D)
        assert [att(inp),att(raw)]==row["hashes"] and (row["O"],row["V"],row["H"])==(O,V,len(Y))
        fixtures=out/key
        fixtures.mkdir()
        (fixtures/"input.txt").write_bytes(inp)
        (fixtures/"board.txt").write_bytes(raw)
        stdout=run(exe,["audit",fixtures/"input.txt",fixtures/"board.txt"],fixtures/"cpp")
        z=parse(stdout,"Q20_CPP")
        assert z["official_pin"]==z["adopted"]==0
        if key=="nonintegral_domain":
            assert (z["complete"],z["phase"],z["reason"])==(0,"integer","split_quantum")
            expected="Q20 integer scope rejected, no assertion of official WA"
        else:
            wp=(40,44) if key=="ghost_transfer" else (40,43) if key=="ghost_capped" else ()
            parsed=model(raw,C,Y,T,D,source="parsed",watch=wp)
            both=model(raw,C,Y,T,D,source="both")
            assert (z["complete"],z["phase"],z["reason"])==(1,"publish","ready")
            ideal=parsed["out"]
            assert (z["O"],z["V"],z["H"],z["ideal_lo"],z["ideal_hi"])==(
                ideal["O"],ideal["V"],ideal["H"],ideal["mathematical_lo"],ideal["mathematical_hi"])
            for mode,p in (("parsed",parsed),("both",both)):
                # C++ endpoint rounding may be a bit wider than exact Python.
                # In this fixture set it may not get a different integer result.
                assert (z[mode+"_lo"],z[mode+"_hi"])==tuple(p["score"]),(key,mode,z,p["score"])
                l,r=map(F2,p["machine_scaled_error_exact"])
                low,high=interpreted(z[mode+"_scaled_lbits"]),interpreted(z[mode+"_scaled_hbits"])
                assert low<=l<=r<=high,(key,mode,str(low),str(l),str(r),str(high))
            assert z["parsed_lo"]==z["parsed_hi"]==local
            assert z["agree_model"]==parsed["mathematical_and_machine_model_agree"]==both["mathematical_and_machine_model_agree"]
            if key=="half_padded":
                assert (z["ideal_lo"],z["parsed_lo"],z["both_lo"],z["both_hi"],z["agree_model"])==(3,2,2,3,0)
            if wp:
                assert z["t40_seen"]==z["second"]==1 and interpreted(z["t40_vbits"])==p2(-51)
                reference=rn(p2(-51)/20)
                assert interpreted(z["second_lbits0"])<=reference<=interpreted(z["second_hbits0"])
                assert interpreted(z["second_hbits0"])>0
            expected=dict(parsed=parsed["score"],both=both["score"],exact=ideal["mathematical_lo"],
                          python_parsed_scaled=parsed["machine_scaled_error_exact"],
                          python_both_scaled=both["machine_scaled_error_exact"])
        evidence.append(dict(id=key,cpp_stdout_sha256=att(stdout),imported_ordinal=len(evidence),
                             cpp=z,python=expected,fixture=row["hashes"]))
    assert len(evidence)==6
    data=dict(mode="artificial source-model only, no official execution or timing test",
              binary_sha256=att(exe.read_bytes()),fixture_plan_sha256=att(args.pinned_artificial_plan.read_bytes()),
              selftest=selftest,cases=evidence)
    (out/"readback.json").write_bytes(dump(data))
    print(json.dumps(dict(fixtures=6,accepted_model=sum(z["cpp"]["agree_model"] for z in evidence),
                         official=0,old_buffer_tests=selftest["old_kept"],deployed=0),sort_keys=True))


if __name__=="__main__":
    main()
