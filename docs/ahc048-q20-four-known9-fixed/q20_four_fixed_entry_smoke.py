#!/usr/bin/env python3
"""Entry-point smoke on artificial decimal input, no official or archived input."""
import argparse
import json
from pathlib import Path
import subprocess

import q20_four_fixed_known9 as r


def decimal(x):
    return str(x//100000)+"."+str(x%100000).zfill(5)


def inp(p,y,t,d):
    h=f"20 {len(p)} {len(y)} {t} {d}\n"
    a="\n".join(" ".join(map(decimal,z)) for z in p+y)
    return (h+a+"\n").encode()


def native(p,raw,c,a):
    z=subprocess.run([str(p),c,str(a)],input=raw,capture_output=True,timeout=8,check=True)
    return z.stdout,z.stderr


def inspect(args):
    w=args.workspace.resolve(strict=True)
    old=r.attach(w/(r.PREV+"/q20_u_fixed_known9.py"),r.PIN[r.PREV+"/q20_u_fixed_known9.py"],"art_prior")
    dec=r.attach(w/(r.PREV+"/q20_u_fixed_known9.py"),r.PIN[r.PREV+"/q20_u_fixed_known9.py"],"art_extended",True)
    oracle=r.attach(w/(r.FOUR+"/verify_q20_four.py"),r.PIN[r.FOUR+"/verify_q20_four.py"],"art_oracle")
    exact=r.attach(w/(r.FOUR+"/q20_u_wrap4_ref.py"),r.PIN[r.FOUR+"/q20_u_wrap4_ref.py"],"art_graph").Exact
    prev=args.previous.resolve(strict=True);new=args.binary.resolve(strict=True)
    p=((0,0,0),(20000,0,0),(0,20000,0),(0,0,20000))
    result={}
    rows=[
        ("tetra_best",((5000,5000,5000),),24000,10,True),
        ("tetra_same_cost",((5000,5000,5000),),24000,300,False),
        ("tetra_material_over",((5000,5000,5000),),24000,500,False),
        ("tetra_coarse_cut",((5000,5000,5000),),32,10,False),
        ("short_ladder",((5000,5000,5000),(5000,4000,6000),(0,4000,4000),
            (3000,3000,11000),(5000,5000,5000),(6000,4000,5000),(0,0,0)),24000,10,True),
    ]
    if args.include_270:
        rows.append(("nested_64_v_256",((5000,5000,5000),)*270,24000,10,True))
    for name,y,T,D,want in rows:
        raw=inp(p,y,T,D)
        case={"K":len(p),"H":len(y),"T":T,"D":D}
        old_out,old_log=native(prev,raw,"--grid",20)
        h,wk,_,_,_,t=old.decode_proof(old_log,old_out,case,20)
        tape=[x["recipe"] for x in t]
        d=[old.squared(p,z,v) for z,v in zip(y,tape,strict=True)]
        band=r.used_cost(old,d,h["V"],case["H"],D)
        r.req(band[0]==band[1],"artificial old cost could not be certified")
        row={**case,"eligible_order":sorted((i for i,x in enumerate(d) if x),key=lambda i:(-d[i],i))[:256]}
        meta={"absolute_cost":band[0],"V":h["V"],"O":h["O"],"work":wk}
        av={}
        for cap in (0,64,256):
            out,log=native(new,raw,"--max-cups",cap)
            hed,tr,ls,st,probes,tries,nds,_=r.parse_case(out,log,dec,row,cap,meta,d,old_out,tape,p,y,oracle)
            ex=exact(out,tr,ls,len(p)).run()
            r.req(ex.pours==hed["V"] and
                  r.used_cost(old,nds,ex.pours,case["H"],D)==[st["final_lo"],st["final_hi"]],
                  "artificial graph and certified score")
            if cap==0 or not want:
                r.req(out==old_out,"retained bytes changed")
            else:
                r.req(st["prefix"]>0 and st["final_lo"]<band[0],"artificial strict selection required")
            if name=="tetra_coarse_cut" and cap:
                r.req(tries[0]["reason"]=="coarse_over_T","expected no render from safe lower bound")
            av[cap]={"score":st["final_lo"],"probes":probes,"tries":tries,"sha":r.sha(out)}
        r.req(av[64]["score"]>=av[256]["score"] and av[64]["probes"]==av[256]["probes"][:64] and
              av[64]["tries"]==av[256]["tries"][:len(av[64]["tries"])],"artificial nested diagnostic")
        if name=="nested_64_v_256":
            r.req(len(av[64]["probes"])==64 and len(av[256]["probes"])==256 and
                  av[64]["score"]>av[256]["score"],"higher exact prefix not exercised")
        result[name]={"cost":{k:v["score"] for k,v in av.items()},"common_sha":r.sha(r.enc(av[64]["probes"])),
                      "sha":{k:v["sha"] for k,v in av.items()}}
    return result


def main():
    p=argparse.ArgumentParser()
    for k in ("workspace","previous","binary"):p.add_argument("--"+k,type=Path,required=True)
    p.add_argument("--include-270",action="store_true")
    a=p.parse_args()
    print(json.dumps({"artificial_only":True,"cases":inspect(a)},sort_keys=True))


if __name__=="__main__":
    main()
