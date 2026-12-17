#!/usr/bin/env python3
"""Only a repeated artificial tetrahedron; no archived inputs or official tool."""
import argparse
import json
from pathlib import Path
import subprocess

import q20_four_wide_known9 as wide


def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("--workspace",type=Path,required=True)
    ap.add_argument("--binary",type=Path,required=True)
    ap.add_argument("--full1000",action="store_true")
    a=ap.parse_args()
    w=a.workspace.resolve(strict=True)
    old_wrap=wide.load_old(w)
    legacy=old_wrap.attach(w/(old_wrap.PREV+"/q20_u_fixed_known9.py"),
                           old_wrap.PIN[old_wrap.PREV+"/q20_u_fixed_known9.py"],"pre_four")
    ext=old_wrap.attach(w/(old_wrap.PREV+"/q20_u_fixed_known9.py"),
                        old_wrap.PIN[old_wrap.PREV+"/q20_u_fixed_known9.py"],"art_four_decode",True)
    dry=old_wrap.attach(w/(old_wrap.FOUR+"/verify_q20_four.py"),
                        old_wrap.PIN[old_wrap.FOUR+"/verify_q20_four.py"],"art_dry")
    new=a.binary.resolve(strict=True)
    old=w/wide.ANCHOR/"q20_four_fixed"
    before=w/old_wrap.PREV/"q20_u_fixed"
    wide.pin(old,wide.PIN[wide.ANCHOR+"/q20_four_fixed"])
    pal=((0,0,0),(20000,0,0),(0,20000,0),(0,0,20000))
    H=1000 if a.full1000 else 519
    tar=tuple((5000,5000,5000) for _ in range(H))
    raw=(f"20 4 {H} 64000 10\n0.00000 0.00000 0.00000\n0.20000 0.00000 0.00000\n"+
         "0.00000 0.20000 0.00000\n0.00000 0.00000 0.20000\n"+
         "0.05000 0.05000 0.05000\n"*H).encode()
    call=lambda exe,flag,value:subprocess.run([str(exe),flag,str(value)],input=raw,capture_output=True,
                                               timeout=8,check=True)
    base=call(before,"--grid",20)
    r={"K":4,"H":H,"T":64000,"D":10,"eligible_order":list(range(H))}
    hh,ww,_c,_st,_l,t=legacy.decode_proof(base.stderr,base.stdout,r,20)
    t=[x["recipe"] for x in t]
    d=[legacy.squared(pal,y,z) for y,z in zip(tar,t,strict=True)]
    cost=old_wrap.used_cost(legacy,d,hh["V"],H,10)
    wide.req(len(set(d))==1 and d[0]>0 and cost[0]==cost[1],"synthetic order and exact cost")
    meta={"V":hh["V"],"O":hh["O"],"absolute_cost":cost[0],"work":ww}
    arms={};props={}
    for g,exe,k in ((0,new,"new0"),(256,old,"old256"),(256,new,"new256"),(512,new,"new512"),(1000,new,"new1000")):
        z=call(exe,"--max-cups",g)
        h,_tr,_ls,s,p,b,_ds,_f=old_wrap.parse_case(z.stdout,z.stderr,ext,r,g,meta,d,base.stdout,t,pal,tar,dry)
        props[k]=p
        arms[k]={"status":"complete","score":s["final_lo"],"board_sha":wide.sha(z.stdout),"attempts":b,
                 "proof_sha":{"proposals":wide.sha(wide.enc(p))},"searched":s["searched"],
                 "chosen":s["prefix"],"O":h["O"]}
    wide.req(arms["new0"]["board_sha"]==wide.sha(base.stdout) and arms["old256"]==arms["new256"],
              "CLI extension changed old completed arms")
    for prev,end in (("old256","new512"),("old256","new1000"),("new512","new1000")):
        wide.req(wide.compare_set(arms[prev],arms[end],props[prev],props[end])=="valid" and
                 arms[end]["score"]<arms[prev]["score"],"synthetic positive extension not exercised")
    wide.req(tuple(arms["new"+str(g)]["searched"] for g in (256,512,1000))==(256,512,H),
             "full cap ceilings not exercised")
    print(json.dumps({"artificial_only":True,"H":H,"arms":arms},sort_keys=True))


if __name__=="__main__":
    main()
