#!/usr/bin/env python3
"""AHC048: read-only fixed-pilot metadata and gated continuous 3/4-support audit.

No generator, official evaluator, solution binary, board, or current formal input.
The only optional subprocess is the pinned mathematical geometry engine.
"""
import argparse
from collections import Counter
import csv
from fractions import Fraction as F
import hashlib
import io
import json
import math
import os
from pathlib import Path
import re
import subprocess
import sys

ORDER = tuple(f"K{k}-T1-D{d}" for k in range(3) for d in range(3))
MAIN = tuple(f"K{k}-T{t}-D{d}" for k in range(3) for t in range(2) for d in range(3))
GUARDS = ("off-short", "off-above-guarantee", "off-mid-K", "off-K6-active")
H = 1000
N = 20
L_NATIVE = 10**8
L_CERT = 10**12
NATIVE_TIMEOUT = 15  # operational watchdog, not a timing or scoring metric
ROOT_APPROVAL = "--approved-known9-geometry"
K_BANDS = ((15, 16), (17, 18), (19, 20))
D_BANDS = ((10, 99), (100, 999), (1000, 10000))

PINS = {
    "frozen/manifest.json": "4feade25c1ebfc5d97cf143c486e106c4010a7a48e77cca04ab6fee31d312ee1",
    "incumbent/frozen-capture.json":
        "1d8eef5c31a9abbded45f9a0ba9de600a5b6ca80678abdc119e5d74aa5a916e4",
    "paired/cases.csv": "c53edb15212fa5e834d225fd7884733a4d24e8b0b392f688ef3b539e5bb9b930",
    "paired/summary.json": "5f1085525ff6d078f79c5eee1eaf4617cf5105a5b76ef42021185eb14477ce43",
}
ENGINE = "43e831febb1cd8ace3aba278a8b552a2806f62068279873eb764f0b1b2adb3cf"
ENGINE_SOURCE = "023bd71197e3f93d96e44cae55ef95aadd1fef9d519750a8c0b6cb94da09b487"
SYNTHETIC_PROOF = "d60e58b15b125c3f927868302dde57c44515c577905ef7224b5f51d4431c7c70"
PILOT_PREREGISTRATION = "7c8aad06403bfdd607b4bde69b2a3bd2902c6e8f3ccbae82f435e9e5a921b095"
PILOT_RUNNER = "92d1b545f35656c79831bf10e7c7b36cc98aba679996eef414af3c2bc96b028f"
OLD_SOURCE = "c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919"
OLD_BINARY = "61f3368e1ee59d170eea1693bfd847ca36890091c2483b4dc41cce6b43e20490"
Q16_SOURCE = "5bf337afd2fb8cfe90e78fa056e7cb9de61532f968e266f5ab243792db432f71"
Q16_BINARY = "bea6a677cfd6168573fe19533f1afbe08471e74acb7e87c47b8db73a121ef375"
# File digest of the archived source documenting the display/scoring formula,
# not a binary dependency; the runner never invokes or reads this scorer.
FORMAT_SOURCE = "06d45723d5927c0a7cee6cf0eebc7fcdef739e602c585b6137eec82bb6e5a762"
META_SHA = "9ca9c2a91b7a702a14a78583dfa78610ee0645291aea217c2f692bfafebef27b"
HEX = re.compile(r"[0-9a-f]{64}\Z")
DECIMAL = re.compile(rb"[01]\.[0-9]{5}\Z")
TOKEN = re.compile(rb"(?:0|[1-9][0-9]*)\Z")
ID = re.compile(r"K([0-2])-T1-D([0-2])\Z")

PAIRED_PINS = {
    "K0-T1-D0": "76e4072976e4d1e66000e37e9231abc23b1ebd20d00d1f73682cce12cd9f59df",
    "K0-T1-D1": "e3b635c31c01f34568ff59ba8ab7bcb515c5f86b5d62ab174ca8185c9ac79f5b",
    "K0-T1-D2": "1d7a5110ee0e638737be0e97c8768f631625ab81145288eb3e926b33bb91eaf3",
    "K1-T1-D0": "50bb71d1a50cc81b764ded7a8dc4dc440010a224632425110ae5b378e519999a",
    "K1-T1-D1": "eb848df295410e48dbb483d97a9aba107338aeb2f7e5a76c8b916a36909ae442",
    "K1-T1-D2": "4625f81d45fa944a9ae6fd8eb2e5e24502ad27f91f9484dc1bc689174bb65249",
    "K2-T1-D0": "4e1d8dfaafacfd0a76fddd2327b220106ddc8fe6ffc9e699806a527945bf46f6",
    "K2-T1-D1": "4bcfb1ec3659d47a364545c840345e4cc18c51ba8dc8024a217d582954cce842",
    "K2-T1-D2": "4d58ac6f44391843b0db3eb243bd287799aa4d8d297d0e467e7263d143a038a7",
}


class CheckError(RuntimeError):
    pass


def need(cond, message):
    if not cond:
        raise CheckError(message)


def sha(b):
    return hashlib.sha256(b).hexdigest()


def canonical(obj):
    return (json.dumps(obj, ensure_ascii=True, sort_keys=True, indent=2,
                       allow_nan=False)+"\n").encode("ascii")


def pinned(path, expected):
    data = path.read_bytes()
    need(sha(data) == expected, f"{path.name}: SHA-256 mismatch")
    return data


def uint(raw):
    need(TOKEN.fullmatch(raw) is not None, "expected canonical integer")
    return int(raw)


def unique_index(rows):
    tab = {r["id"]: r for r in rows}
    need(len(tab) == len(rows), "duplicate metadata id")
    return tab


def numbers(x, keys):
    ans = {k: x[k] for k in keys}
    need(all(type(v) is int and v >= 0 for v in ans.values()), "score fields not nonnegative ints")
    return ans


def extract_cost(x, ledger, prefix, D, T):
    v = numbers(x, ("cost", "pours", "ops", "material", "error", "extra_pours", "spare_ops"))
    for key in ("cost", "pours", "ops", "material", "error"):
        need(v[key] == int(ledger[f"{prefix}_{key}"]), f"{prefix} CSV mismatch: {key}")
    need(v["cost"] > 0 and H <= v["pours"] <= v["ops"] <= T and
         v["extra_pours"] == v["pours"]-H and v["spare_ops"] == T-v["ops"] and
         v["material"] == D*v["extra_pours"] and v["cost"] == 1+v["material"]+v["error"],
         f"{prefix}: stored score decomposition")
    expected = "official+bfs+bits" if prefix=="old" else "official+exact"
    need(x["status"] == ledger[f"{prefix}_status"] == expected, "wrong archived judge status")
    need(x["out_sha"] == ledger[f"{prefix}_out_sha"] and HEX.fullmatch(x["out_sha"]),
         "invalid stored output pin")
    return {**v, "color_only": 1+v["error"], "status": expected, "out_sha": x["out_sha"]}


def meta(fixed):
    """Pin and cross-check manifests/tables only. Never open any case input."""
    m = json.loads(pinned(fixed/"frozen/manifest.json", PINS["frozen/manifest.json"]))
    f = json.loads(pinned(fixed/"incumbent/frozen-capture.json",
                          PINS["incumbent/frozen-capture.json"]))
    paired = pinned(fixed/"paired/cases.csv", PINS["paired/cases.csv"])
    summary = json.loads(pinned(fixed/"paired/summary.json", PINS["paired/summary.json"]))
    rmeta, old, table = (unique_index(m["rows"]), unique_index(f["results"]),
                        unique_index(list(csv.DictReader(io.StringIO(paired.decode("ascii"))))))
    need(m["status"]=="frozen" and m["version"]==1 and m["seed_origin"]=="0x6a484816c8903f27" and
         f["manifest_sha"]==PINS["frozen/manifest.json"], "pilot identity")
    for tab in (rmeta, old, table):
        need(set(tab)==set(MAIN+GUARDS), "pilot rows are no longer the original main18+guards4")
    need(tuple(r["id"] for r in m["rows"] if r["scope"]=="main" and r["T"]>=24000)==ORDER,
         "not exactly the original nine long-T rows")
    need(summary["main"]["denominator"]==18 and summary["main"]["n_both"]==18,
         "incorrect prior summary")

    rows = []
    for cid in ORDER:
        src, csvrow = rmeta[cid], table[cid]
        k_index, d_index = map(int, ID.fullmatch(cid).groups())
        K,T,D,seed = (src[key] for key in ("K", "T", "D", "seed"))
        need(K_BANDS[k_index][0]<=K<=K_BANDS[k_index][1] and 24000<=T<=64000 and
             D_BANDS[d_index][0]<=D<=D_BANDS[d_index][1], f"{cid}: stratum identity")
        need(src["scope"]==csvrow["scope"]=="main" and
             (K,T,D,seed)==tuple(int(csvrow[key]) for key in ("K","T","D","seed")), f"{cid}: table ids")
        ipath=f"cases/{cid}.txt"
        need(src["input_file"]==ipath and src["input_sha"]==csvrow["input_sha"] and
             HEX.fullmatch(src["input_sha"]), f"{cid}: old input ledger pin")
        old_pin=old[cid]["row_sha"]
        need(HEX.fullmatch(old_pin), f"{cid}: malformed frozen capture sha")
        old_row=json.loads(pinned(fixed/"incumbent"/cid/"result.json",old_pin))
        b_row=json.loads(pinned(fixed/"paired"/cid/"result.json",PAIRED_PINS[cid]))
        for key in ("K","T","D","seed","id","scope","input_file","input_sha","stream_index"):
            need(b_row[key]==src[key], f"{cid}: paired case metadata {key}")
        need(b_row["incumbent"]==old_row, f"{cid}: archived incumbent not identical")
        a=extract_cost(old_row,csvrow,"old",D,T)
        b=extract_cost(b_row["q16"],csvrow,"q16",D,T)
        extra=numbers(b_row["q16"],("P","B_need","direct","ending_q_units"))
        for key in extra:
            need(extra[key]==int(csvrow[key]), f"{cid}: archived q16 tape summary {key}")
        need(extra["P"]<=extra["B_need"]<=23, f"{cid}: archived q16 geometry summary")
        need(a["cost"]-b["cost"]==int(csvrow["delta_cost_old_minus_q16"]), "delta identity")
        rows.append({"id":cid,"N":N,"H":H,"K":K,"T":T,"D":D,"seed":seed,
                     "stream_index":src["stream_index"],"scope":"pilot-main-T1",
                     "input_file":f"frozen/{ipath}","input_sha":src["input_sha"],
                     "old_row_sha":old_pin,"paired_row_sha":PAIRED_PINS[cid],
                     "A_106_capture":a,"q16_fixed_pilot":{**b,**extra}})
    need(len({r["seed"] for r in rows})==len({r["input_sha"] for r in rows})==len(ORDER),
         "duplicate pilot identity")
    a = [r["A_106_capture"]["cost"] for r in rows]
    b = [r["q16_fixed_pilot"]["cost"] for r in rows]
    qfree = [r["q16_fixed_pilot"]["color_only"] for r in rows]
    wins,not_free = sum(y<x for x,y in zip(a,b)),sum(x<=y for x,y in zip(a,qfree))
    need((sum(a),sum(b),wins,not_free)==(515043,706820,1,8) and
         all(x!=y for x,y in zip(a,b)), "archived historic result recap differs")
    return {
        "version": 1, "cohort": "all nine fixed-pilot T1; reused for mechanism, no adoption",
        "rows": rows, "pilot_pins": PINS, "pilot_prereg_sha256": PILOT_PREREGISTRATION,
        "pilot_runner_sha256": PILOT_RUNNER,
        "reference": {"label":"106-equivalent pilot capture, not a 105 re-run",
                      "source_sha256":OLD_SOURCE,"binary_sha256":OLD_BINARY,
                      "mode":["k6-portfolio","0"],"sum_cost":sum(a)},
        "q16_history": {"label":"fixed q16 <=3-support production tape, not the 105 long-T solver",
                        "source_sha256":Q16_SOURCE,"binary_sha256":Q16_BINARY,
                        "sum_cost":sum(b),"wins":wins,"ties":0,"losses":8,
                        "stored_q16_no_win_even_free_material_count":not_free},
        "engine": {"binary_sha256":ENGINE,"source_sha256":ENGINE_SOURCE,
                   "synthetic_proof_log_sha256":SYNTHETIC_PROOF,
                   "native_scale":L_NATIVE,"independent_final_scale":L_CERT},
        "input_format_official_source_sha256":FORMAT_SOURCE,
    }


def color_int(raw):
    need(DECIMAL.fullmatch(raw) is not None, "expected a five-decimal CMY token")
    v = int(raw[:1])*100000+int(raw[2:])
    need(0<=v<=100000, "CMY outside integer domain")
    return v


def point_rows(b, row):
    """Run-phase converter only. Reject scientific notation, rescaling, extra rows."""
    lines=b.splitlines()
    need(len(lines)==1+row["K"]+row["H"], "case line count")
    hdr=tuple(uint(t) for t in lines[0].split())
    need(hdr==tuple(row[k] for k in ("N","K","H","T","D")), "case header differs from fixed metadata")
    points=[]
    for line in lines[1:]:
        xs=line.split()
        need(len(xs)==3, "CMY row arity")
        points.append(tuple(color_int(x) for x in xs))
    return points


def wire_bytes(rows, colors):
    out=[f"SUPPORT34_SYNTHETIC_V1 {len(rows)}"]
    for r,p in zip(rows,colors,strict=True):
        need(len(p)==r["K"]+r["H"], "wire arity")
        out.append(f'{r["id"]} {r["K"]} {r["H"]} {L_NATIVE}')
        out.extend(" ".join(map(str,t)) for t in p)
    return ("\n".join(out)+"\n").encode("ascii")


def enclosed(distances,L):
    slo=shi=0
    for x in distances:
        xmin=x*L*L
        j=math.isqrt(xmin.numerator//xmin.denominator)
        need(j*j<=xmin<(j+1)*(j+1), "bad sqrt enclosure")
        slo+=j
        shi+=j+(j*j!=xmin)
    opn=(slo!=shi)
    lo=F(slo,10*L)+F(1,2)
    hi=F(shi,10*L)+F(1,2)
    rlo=lo.numerator//lo.denominator
    rhi=(-((-hi.numerator)//hi.denominator)-1) if opn else hi.numerator//hi.denominator
    need(rlo<=rhi, "empty rounded interval")
    return {"e_lo":rlo,"e_hi":rhi,"scaled_sum_lo":slo,"scaled_sum_hi":shi,"open_hi":int(opn)}


def band_tuple(b):
    return tuple(b[k] for k in ("e_lo","e_hi","scaled_sum_lo","scaled_sum_hi","open_hi"))


def rational(n,d):
    need(d>0 and n<=36*10**30 and d<=9*10**20 and math.gcd(n,d)==1,
         "noncanonical or out of domain output fraction")
    a=F(n,d)
    need(a<=3*10**10,"squared distance outside color cube")
    return a


def parse_geometry(raw,rows):
    """Independently reconstruct all summaries from the native rational rows."""
    lines=raw.splitlines()
    need(raw.endswith(b"\n") and len(lines)==sum(r["H"]+1 for r in rows), "native line count")
    out={}
    p=0
    for r in rows:
        label=r["id"].encode("ascii")
        found=[]
        for idx in range(r["H"]):
            xs=lines[p].split()
            p+=1
            need(len(xs)==8 and xs[:3]==[b"R",label,str(idx).encode("ascii")],
                 f'{r["id"]}: rational row identity')
            w=xs[3].decode("ascii")
            need(w in ("I","B","O"), "unknown hull label")
            a,b,c,d=map(uint,xs[4:])
            d3,d4=rational(a,b),rational(c,d)
            need((w=="O" and d3==d4 and d4>0) or
                 (w=="B" and d3==d4==0) or
                 (w=="I" and d3>=d4==0), "3/4 support and location inconsistent")
            found.append((w,d3,d4))
        xs=lines[p].split()
        p+=1
        need(len(xs)==18 and xs[:2]==[b"C",label], "summary row identity")
        dim,h,n_i,n_b,n_o,n_f,*native=map(uint,xs[2:])
        counts=Counter(w for w,_,_ in found)
        r_four=sum(w=="I" and a>0 for w,a,_ in found)
        r_on3=sum(w=="I" and a==0 for w,a,_ in found)
        need((h,n_i,n_b,n_o,n_f)==(r["H"],counts["I"],counts["B"],counts["O"],r_four) and
             (0<=dim<=3) and (dim==3 or r_four==0) and r_on3+r_four==n_i,
             "summary record does not reconstruct")
        d3s,d4s=([v[i] for v in found] for i in (1,2))
        p3,p4=(enclosed(v,L_NATIVE) for v in (d3s,d4s))
        b3,b4=(enclosed(v,L_CERT) for v in (d3s,d4s))
        need(tuple(native)==band_tuple(p3)+band_tuple(p4),
             "native rounding enclosure differs from Python integer readback")
        for x,y in ((p3,b3),(p4,b4)):
            need(x["e_lo"]<=y["e_lo"]<=y["e_hi"]<=x["e_hi"],"finer band not nested")
        gap=enclosed([a for w,a,b in found if w=="I" and a>0],L_CERT)
        out[r["id"]]={
            "affine_dim":dim,"relative_interior":n_i,"relative_boundary":n_b,"exterior":n_o,
            "interior_on_three_support":r_on3,"interior_only_four_continuous":r_four,
            "native_three":p3,"native_four":p4,"cert_three":b3,"cert_four":b4,
            "interior_d3_minus_d4_raw_at_L_cert": {k:gap[k] for k in
                ("scaled_sum_lo","scaled_sum_hi","open_hi")},
        }
    return out


def compare_reference(bounds,A,D):
    x,y=bounds["e_lo"],bounds["e_hi"]
    lo,hi=1+x,1+y
    verdict=("no_strict_win_free_material_math" if lo>=A else
             "strict_ideal_color_headroom_math" if hi<A else "unresolved_rounded_boundary")
    return {"B_lo":lo,"B_hi":hi,"ideal_color_reference_test":verdict,
            "headroom_lo":A-hi,"headroom_hi":A-lo,
            "ideal_extra_grams_cap_lo":(A-2-y)//D,"ideal_extra_grams_cap_hi":(A-2-x)//D}


def gains_enclosure(rows):
    if len(rows)!=len(ORDER):
        raise CheckError("no partial cohort aggregate")
    lo,hi=zip(*rows)
    return {"sum_lo":sum(lo),"sum_hi":sum(hi),
            "drop_one_biggest_signed_gain_lo":sum(lo)-max(lo),
            "drop_one_biggest_signed_gain_hi":sum(hi)-max(hi)}


def interpretation(metaobj,geom):
    rows=[]
    for r in metaobj["rows"]:
        cid=r["id"]
        w=geom[cid]
        a,b=r["A_106_capture"],r["q16_fixed_pilot"]
        A,Qfree,D=a["cost"],b["color_only"],r["D"]
        g3,g4=(compare_reference(w[k],A,D) for k in ("cert_three","cert_four"))
        l3,h3=(g3[k] for k in ("B_lo","B_hi"))
        l4,h4=(g4[k] for k in ("B_lo","B_hi"))
        need(h3>=l4,"monotone support-set bounds")
        conflict=[]
        if l3>Qfree: conflict.append("3-bound exceeds archived q16 three-support color number")
        if l4>1+a["error"]: conflict.append("4-bound exceeds archived 106 color number")
        if conflict:
            category="unresolved_archived_numeric_consistency"
        elif l3>=A and h4<A and w["interior_only_four_continuous"]>0:
            category="4_support_continuous_structure_only"
        elif h3<A:
            category="3_support_continuous_headroom_only"
        elif l4>=A:
            category="neither_ideal_strict_win"
        elif l3>=A:
            category="3_support_no_win_4_unresolved"
        else:
            category="unresolved_rounded_boundary"
        rows.append({
            "id":cid,"K":r["K"],"T":r["T"],"D":D, "input_sha":r["input_sha"],"geometry":w,
            "106_cost":A,"q16_fixed_cost":b["cost"],"q16_fixed_color_only":Qfree,
            "q16_fixed_outcome_vs_106":"win" if b["cost"]<A else "tie" if b["cost"]==A else "loss",
            "q16_fixed_free_material_strict_win":Qfree<A,
            "q16_minus3_ideal_color_lo":Qfree-h3,"q16_minus3_ideal_color_hi":Qfree-l3,
            "q16_material":b["material"],"106_material":a["material"],
            "q16_pours":b["pours"],"106_pours":a["pours"],
            "q16_ops":b["ops"],"106_ops":a["ops"],
            "q16_P_archived":b["P"],"q16_B_need_archived":b["B_need"],
            "math_3":g3,"math_4":g4,"mechanism":category,"audit_flags":conflict,
            "math_B3_minus_B4_lo":max(0,l3-h4), "math_B3_minus_B4_hi":h3-l4,
        })
    flags={r["id"]:r["audit_flags"] for r in rows if r["audit_flags"]}
    if flags:
        # Do not salvage partial aggregate or assert a formal contradiction from
        # a binary64 comparison around a rounding boundary. Mark for audit.
        aggregate=None
        decision="unresolved_archived_numeric_consistency"
    else:
        aggregate={
            "ideal_room_3_vs_A":gains_enclosure([(r["math_3"]["headroom_lo"],r["math_3"]["headroom_hi"]) for r in rows]),
            "ideal_room_4_vs_A":gains_enclosure([(r["math_4"]["headroom_lo"],r["math_4"]["headroom_hi"]) for r in rows]),
            "ideal_support4_effect":gains_enclosure([(r["math_B3_minus_B4_lo"],r["math_B3_minus_B4_hi"]) for r in rows]),
            "cases_by_mechanism":dict(Counter(r["mechanism"] for r in rows)),
            "math_3_vs_A_verdict":dict(Counter(r["math_3"]["ideal_color_reference_test"] for r in rows)),
            "math_4_vs_A_verdict":dict(Counter(r["math_4"]["ideal_color_reference_test"] for r in rows)),
        }
        decision="fixed_known9_geometry_diagnosis_only"
    return {
        "version":1,"result":decision,"eligible_count":len(ORDER),"rows":rows,
        "aggregate":aggregate,"audit_flags":flags,"physical_or_scoring_evidence":False,
        "domain":"ideal continuum, case-level mathematical rounding only, no material/T/peak guarantee",
    }


def write_json(path,obj):
    path.write_bytes(canonical(obj))


def unit():
    good=b"20 1 2 24000 10\n0.00000 1.00000 0.12345\n1.00000 0.00000 0.00001\n0.99999 0.30000 0.48337\n"
    r={"id":"toy","N":20,"K":1,"H":2,"T":24000,"D":10}
    assert point_rows(good,r)==[(0,100000,12345),(100000,0,1),(99999,30000,48337)]
    negatives=[
        good.replace(b"0.00000",b"-0.0000",1),good.replace(b"1.00000",b"1.00001",1),
        good.replace(b"0.12345",b"0.1234",1),good.replace(b"0.12345",b"12345e-5",1),
        good.replace(b"0.12345",b"NaN",1),good.replace(b"24000",b"24001",1),
        good.replace(b"0.48337",b"0.48337 0.00000",1),good+b"0.00000 0.00000 0.00000\n",
        good.replace(b"0.48337",b"",1),
    ]
    for b in negatives:
        try: point_rows(b,r)
        except CheckError: pass
        else: raise AssertionError("bad conversion accepted")
    rlines=[b"R toy 0 I 625 3 0 1",b"R toy 1 I 0 1 0 1"]
    a,b=(band_tuple(enclosed(v,L_NATIVE)) for v in ((F(625,3),F(0)),(F(0),F(0))))
    summary=(" ".join(map(str,("C","toy",3,2,2,0,0,1,*a,*b)))).encode("ascii")
    stream=b"\n".join(rlines+[summary])+b"\n"
    w=parse_geometry(stream,[r])["toy"]
    assert w["interior_on_three_support"]==w["interior_only_four_continuous"]==1
    for corrupt in (stream.replace(b"625 3",b"1250 6"),stream.replace(b"C toy 3",b"C toy 2"),
                    stream.replace(b"R toy 1",b"R toy 0"),stream[:-1],
                    stream.replace(b"625 3 0 1",b"0 1 625 3"),
                    stream.replace(summary,summary+b" 0")):
        try: parse_geometry(corrupt,[r])
        except CheckError: pass
        else: raise AssertionError("bad native summary accepted")
    esc=enclosed([F(99994**2+447**2)],1)
    assert esc["e_lo"]==esc["e_hi"]==9999 and esc["open_hi"]==1
    direct=[compare_reference({"e_lo":u,"e_hi":v},10,3) for u,v in ((9,10),(8,9),(7,8))]
    assert [x["ideal_color_reference_test"] for x in direct]==[
        "no_strict_win_free_material_math","unresolved_rounded_boundary","strict_ideal_color_headroom_math"]
    assert [x["ideal_extra_grams_cap_hi"] for x in direct]==[-1,0,0]
    signed=[(-5,-5),(-3,-2),(2,4),(-7,1),(1,2),(-1,0),(-4,-4),(0,1),(-8,-7)]
    test=gains_enclosure(signed)
    assert test=={"sum_lo":-25,"sum_hi":-10,"drop_one_biggest_signed_gain_lo":-27,
                 "drop_one_biggest_signed_gain_hi":-14},test
    print(json.dumps({"synthetic_converter_negatives":len(negatives),"synthetic_output_negatives":6,
                      "gated_native_runs":0,"real_inputs_read":0,"proof":"pass"},sort_keys=True))


def run(fixed,meta_path,engine,dest):
    need(os.environ.get("AHC048_SUPPORT34_LOCK")=="held",
         "run requires the external shared lock and parent approval")
    fixed_meta=pinned(meta_path,META_SHA)
    obj=meta(fixed)
    need(canonical(obj)==fixed_meta,"rerendered metadata differs from frozen metadata")
    engine=engine.resolve(strict=True)
    pinned(engine,ENGINE)
    dest.mkdir()  # No reusing/overwriting an old run directory.
    (dest/"metadata.json").write_bytes(fixed_meta)
    summary={"status":"incomplete","expected":list(ORDER),
             "metadata_sha256":META_SHA,"engine_sha256":ENGINE}
    write_json(dest/"execution.json",summary)
    colors=[]
    failures={}
    for r in obj["rows"]:
        cid=r["id"]
        try:
            leaf=fixed/r["input_file"]
            need(not leaf.is_symlink() and leaf.resolve(strict=True).is_relative_to(
                (fixed/"frozen"/"cases").resolve(strict=True)), "noncanonical pilot case file")
            colors.append(point_rows(pinned(leaf,r["input_sha"]),r))
        except (OSError,ValueError,CheckError) as x:
            failures[cid]={"reason":str(x)}
    if failures:
        summary.update(status="unresolved_no_run_input_contract",failed=failures)
        write_json(dest/"execution.json",summary)
        return 2
    data=wire_bytes(obj["rows"],colors)
    summary["converted_wire_sha256"]=sha(data)
    try:
        p=subprocess.run([str(engine)],input=data,capture_output=True,timeout=NATIVE_TIMEOUT)
    except (OSError,subprocess.TimeoutExpired) as x:
        (dest/"geometry.stdout").write_bytes(getattr(x,"stdout",None) or b"")
        (dest/"geometry.stderr").write_bytes(getattr(x,"stderr",None) or b"")
        summary.update(status="unresolved_native_no_replacement",reason=type(x).__name__)
        write_json(dest/"execution.json",summary)
        return 2
    (dest/"geometry.stdout").write_bytes(p.stdout)
    (dest/"geometry.stderr").write_bytes(p.stderr)
    summary.update(geometry_stdout_sha256=sha(p.stdout),geometry_stderr_sha256=sha(p.stderr),
                   engine_rc=p.returncode)
    try:
        need(p.returncode==0 and not p.stderr,"mathematical engine output invalid")
        report=interpretation(obj,parse_geometry(p.stdout,obj["rows"]))
    except (ValueError,CheckError) as x:
        summary.update(status="unresolved_geometry_no_replacement",reason=str(x))
        write_json(dest/"execution.json",summary)
        return 2
    write_json(dest/"report.json",report)
    summary.update(status=report["result"],report_sha256=sha(canonical(report)))
    write_json(dest/"execution.json",summary)
    print(json.dumps(summary,sort_keys=True))
    return 0 if report["result"]=="fixed_known9_geometry_diagnosis_only" else 2


def readback(dest):
    summary=json.loads((dest/"execution.json").read_bytes())
    need(summary["metadata_sha256"]==META_SHA and summary["engine_sha256"]==ENGINE,
         "readback provenance")
    need(tuple(summary["expected"])==ORDER and HEX.fullmatch(summary["converted_wire_sha256"]),
         "readback roster and wire pins")
    obj=json.loads(pinned(dest/"metadata.json",META_SHA))
    out=pinned(dest/"geometry.stdout",summary["geometry_stdout_sha256"])
    err=pinned(dest/"geometry.stderr",summary["geometry_stderr_sha256"])
    need(not err and summary["engine_rc"]==0,"readback engine exit")
    report=interpretation(obj,parse_geometry(out,obj["rows"]))
    want=pinned(dest/"report.json",summary["report_sha256"])
    need(canonical(report)==want and report["result"]==summary["status"],"readback differs")
    print(json.dumps({"readback":report["result"],"case_count":len(report["rows"]),
                      "report_sha256":sha(want),"native_processes_started":0},sort_keys=True))
    return 0 if report["result"]=="fixed_known9_geometry_diagnosis_only" else 2


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    q=parser.add_subparsers(dest="phase",required=True)
    q.add_parser("unit")
    m=q.add_parser("metadata")
    m.add_argument("--fixed-run",type=Path,required=True)
    t=q.add_parser("run")
    t.add_argument("--fixed-run",type=Path,required=True)
    t.add_argument("--frozen-meta",type=Path,required=True)
    t.add_argument("--engine",type=Path,required=True)
    t.add_argument("--dest",type=Path,required=True)
    t.add_argument(ROOT_APPROVAL,action="store_true",required=True)
    z=q.add_parser("readback")
    z.add_argument("--dest",type=Path,required=True)
    args=parser.parse_args()
    try:
        if args.phase=="unit":
            unit()
        elif args.phase=="metadata":
            sys.stdout.buffer.write(canonical(meta(args.fixed_run)))
        elif args.phase=="run":
            return run(args.fixed_run,args.frozen_meta,args.engine,args.dest)
        else:
            return readback(args.dest)
        return 0
    except (OSError,ValueError,CheckError,KeyError,TypeError) as x:
        print(f"known9 unresolved: {x}",file=sys.stderr)
        return 2


if __name__=="__main__":
    sys.exit(main())
