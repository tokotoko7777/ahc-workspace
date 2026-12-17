#!/usr/bin/env python3
"""Only preserves fixed synthetic topology QA. No solver/official/timing."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import subprocess

SAFETY = "fc1ba3687b124dcb27afbd305ded21d85d53e09371b77060f28bbb7efbf8264f"
RAW6 = "3dfdb7341fef16672c27f0aeaa168685a3a6391efb34edc8489698b618525bbc"


def sha(b):return sha256(b).hexdigest()


def keyvals(parts):
    p={}
    for entry in parts:
        k,v=entry.split("=",1)
        assert k not in p
        try:p[k]=int(v)
        except ValueError:p[k]=v
    return p


def check(raw):
    positive={};negative={};total=None
    for line in raw.decode("ascii").splitlines():
        label,*fields=line.split()
        if label in ("CASE","REJECT"):
            key,*opts=fields
            group=positive if label=="CASE" else negative
            assert key not in group
            group[key]=keyvals(opts)
        else:
            assert label=="TOPOLOGY_SELFTEST" and total is None
            total=keyvals(fields)
    assert total==dict(positives=3,step_frames=153,subsets=64,neutral_explicit=4,
                       old_kept=11,positive_control=1,adopted=0,official=0)
    assert tuple(positive)==("saved_mixed6","cycle_two_gates","two_lanes_gray64")
    for key,O,V,H,score in (("saved_mixed6",74,8,6,241),
                            ("cycle_two_gates",10,1,1,1),("two_lanes_gray64",66,1,1,1)):
        v=positive[key]
        assert (v["O"],v["V"],v["H"],v["frames"],v["checked_cells"])==(O,V,H,O+1,400*(O+1))
        assert all(v[name]==score for name in ("integer_lo","integer_hi","parsed_lo","parsed_hi","both_lo","both_hi"))
        assert v["join"]+v["split"]+v["neutral_open"]+v["neutral_close"]==O-V-H
        assert v["hub0"]==100 and v["official"]==0
    e=positive["cycle_two_gates"]
    assert (e["join"],e["split"],e["neutral_open"],e["neutral_close"],e["hub_max"])==(2,2,2,2,110)
    expected={
        "initial_same_count":"shape_initial_mismatch",
        "padding":"shape_padding_off",
        "permanent_bus":"shape_wall_off",
        "out_of_lane":"shape_wall_off",
        "nonadjacent":"nonadjacent_wall",
        "serve_off":"shape_serve_off",
        "pour_off":"shape_pour_off",
        "head_aliased_hub":"shape_head_to_bus",
        "empty_serve":"integer_serve_units",
        "not_dry":"integer_not_dry",
        "operation_cap":"operation_cap",
    }
    assert tuple(negative)==tuple(expected)
    for n,x in negative.items():
        assert x["reason"]==expected[n] and x["old_kept"]==1
        assert x["phase"]==("integer" if n in ("empty_serve","not_dry") else "topology")
    return dict(positive=positive,negative=negative,total=total)


def main():
    pa=argparse.ArgumentParser()
    pa.add_argument("binary",type=Path)
    pa.add_argument("previous_safety",type=Path)
    pa.add_argument("evidence",type=Path)
    a=pa.parse_args()
    exe=a.binary.resolve()
    src=a.previous_safety.read_bytes()
    assert sha(src)==SAFETY
    mixed=src.split(b"BOARD ok complete ",1)[1].split(b"\n",1)[1].removesuffix(b"END ok\n")
    assert sha(mixed)==RAW6
    a.evidence.mkdir()
    f=a.evidence/"saved_mixed6.out"
    f.write_bytes(mixed)
    p=subprocess.run([str(exe),"test",str(f)],stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    (a.evidence/"stdout").write_bytes(p.stdout)
    (a.evidence/"stderr").write_bytes(p.stderr)
    p.check_returncode()
    data=dict(binary_sha256=sha(exe.read_bytes()),input_sha256=RAW6,
              scope="topology artificial fixed work only, no official or deployment",
              **check(p.stdout))
    (a.evidence/"readback.json").write_text(json.dumps(data,indent=2,sort_keys=True)+"\n",encoding="utf-8")
    print(json.dumps(data["total"],sort_keys=True))


if __name__=="__main__":
    main()
