#!/usr/bin/env python3
"""Authorize only the six prior development captures after a frozen artificial QA pass."""
import argparse
from collections import Counter
from dataclasses import dataclass
import json
from pathlib import Path
import subprocess
from diagnose_development import (ARCHIVE, LEDGER, MAX_ROUNDS, Product, need,
                                  read_assets, read_buttons, sha, world)
from qa_prefilter import Ahead, inspect, ref, reference_board

ARM=("old_fixed","old_moved","new_fixed","new_moved")
B_CAP=96
STATE_CAP=200000
SLOT_CAP=1200000
QA_MARKERS=("same-prefix E: 8->6 at E6",
            "common union keeps new-only empty-registration route; first-S reorder rejected; both caps fail closed",
            "four-arm dense/raw-BFS/physical comparisons 432")

@dataclass(frozen=True)
class Swap:
    key:int
    pose:tuple
    before:int
    after:int
    right_after_E:int

@dataclass(frozen=True)
class Play:
    key:int
    start:tuple
    end:tuple
    generation:int
    inside_recording:bool

@dataclass(frozen=True)
class Registration:
    open_key:int
    close_key:int
    start:tuple
    end:tuple
    printed_body:str
    played_body:str

@dataclass
class View:
    swaps:list
    plays:list
    registers:list
    E:int
    end:tuple
    hand:int
    grid:dict

def independent_replay(s,tape):
    need(len(tape)<=s.cap,"A exceeds T")
    need(not(set(tape)-set("FLRSMP")),"invalid raw program command")
    g=reference_board(s.board)
    current=(0,0,0)
    record=None
    stored=""
    hand=-1
    grid={p:i for i,p in enumerate(s.balls)}
    E=0
    swaps,plays,registers=[],[],[]
    for key,c in enumerate(tape):
        if c=="M":
            if record is None:
                record=(key,current,[])
            else:
                begin,start,body=record
                stored="".join(body)
                registers.append(Registration(begin,key,start,current,tape[begin+1:key],stored))
                record=None
            continue
        start=current
        for op in (stored if c=="P" else c):
            need(E<s.cap,"E truncation, no certificate")
            E+=1
            if op=="S":
                r,x,d=current
                site=r*s.n+x
                taken=grid.pop(site,-1); before=hand
                if before>=0:grid[site]=before
                hand=taken
                swaps.append(Swap(key,current,before,hand,E))
            else:
                current=ref(g,current,op)
            if record is not None:record[2].append(op)
        if c=="P":plays.append(Play(key,start,current,len(registers)-1,record is not None))
    need(record is None,"unclosed registration")
    need(hand==-1 and all(grid.get(cell)==idx for idx,cell in enumerate(s.bins)),"not fully delivered")
    return View(swaps,plays,registers,E,current,hand,grid)

def fast_word(s,rows,old):
    table=Ahead(s.board)
    starts,ends=[p.start for p in rows],[p.end for p in rows]
    bound=inspect(table,starts,ends,len(old))
    meta={"bound":bound.bound,"prefilter":bound.status,"rows":len(rows),"pops":0,"seen":0,"rounds":[]}
    need(bound.status!="inconsistent","invalid kept scope")
    if bound.status=="exact_f":
        if len(bound.literal)>=len(old):return "closed",None,meta
        return "found",bound.literal,meta
    if bound.status=="cannot_shorten":return "closed",None,meta
    engine=Product(s.board)
    obs=[{"start":z.start,"end":z.end} for z in rows]
    baseline=[0] if len(obs)==1 else [0,1]
    for _ in range(MAX_ROUNDS):
        why,w=engine.shortest([obs[i] for i in baseline],len(old)-1)
        meta["pops"]=engine.pop;meta["seen"]=engine.seen
        step={"status":why,"tracked":len(baseline)};meta["rounds"].append(step)
        if why!="found":return why,None,meta
        mismatch=next((i for i,p in enumerate(rows) if engine.go(p.start,w)!=p.end),None)
        if mismatch is None:return "found",w,meta
        need(mismatch not in baseline,"candidate misses tracked row")
        step["first_kept_counterexample"]={"key":rows[mismatch].key,"start":rows[mismatch].start}
        baseline.append(mismatch)
    return "bounded",None,meta

def run_four(bin_path,s,B,phase,reg,pick,drop,w,v):
    n=s.n
    # Encode only the synthetic-format compact problem, not a stock input for an old solver.
    def pose(a):return (a[0]*n+a[1])*4+a[2]
    walls=sorted(s.board.walls)
    header=(n,n,len(walls),B,0,pose(pick),pose(drop),phase,pose(reg.start),w or "-",v or "-")
    raw=" ".join(map(str,header))+"\n"+"".join(f"{a} {b}\n" for a,b in walls)
    pre=subprocess.run([str(bin_path)],input=raw,text=True,capture_output=True,check=True,timeout=14)
    need(not pre.stderr,"compact diagnostic stderr")
    out=json.loads(pre.stdout)
    need(set(out["arms"])==set(ARM),"missing arm")
    if not out["stop"]:
        need(0<out["states"]<=STATE_CAP,"reported state bound")
        need(all(c["slots"]==6*out["states"]<=SLOT_CAP and c["scanned"]==out["states"]
                 for c in out["arms"].values()),"four arms differ in common work")
    else:
        need(all(c["status"]=="bounded" and not c["private_prefix"] for c in out["arms"].values()),"cap leaked partial result")
    return out

def swapeffects(q):
    return [(x.pose,x.before,x.after) for x in q.swaps]

def post_plays(q,cut):
    return [(p.start,p.end,p.generation,p.inside_recording) for p in q.plays if p.key>=cut]

def row_label(r,data,old):
    return {"case":r["case"],"role":"previously_used_development","raw_input_sha":sha(data),
            "raw_old_capture_sha":sha(old),"arms":{name:{"status":"not_started"} for name in ARM}}

def omitted(row,reason,df):
    row["status"]=reason
    if df: row.update(df)
    for a in row["arms"].values():a["status"]=reason
    return row

def case(bin_path,info,data,raw):
    row=row_label(info,data,raw)
    s=world(data)
    tape=read_buttons(raw)
    r=independent_replay(s,tape)
    row.update(A=len(tape),E=r.E,T=s.cap,N=s.n,M=len(s.balls))
    if len(r.registers)!=1 or len(r.swaps)<2:return omitted(row,"not_one_registration_or_two_swaps",{})
    orig=r.registers[0];w=orig.printed_body
    if not w or w!=orig.played_body or len(w)>32 or set(w)-set("FLR"):
        return omitted(row,"not_bounded_literal_FRL",{})
    x,y=r.swaps[:2]
    cut=y.key+1; B=y.right_after_E
    if x.before!=-1 or x.after<0 or y.before!=x.after or y.after!=-1 or orig.close_key>=cut:
        return omitted(row,"not_first_direct_delivery_or_registration_outside",{})
    phase=int(orig.open_key>x.key)
    row.update(B=B,registration_phase=phase,old_registered_from=orig.start,old_registered_to=orig.end,
               first_pick=x.pose,first_drop=y.pose,old_prefix_A=cut,old_word_len=len(w))
    if B>B_CAP:return omitted(row,"bounded_exact_E",{})
    kept={}
    suffix_plays=post_plays(r,cut)
    for event in r.plays:
        if event.key<cut:continue
        if event.generation!=0 or event.inside_recording:return omitted(row,"suffix_provenance_not_simple",{})
        if event.start in kept:need(kept[event.start].end==event.end,"inconsistent same-start suffix")
        kept.setdefault(event.start,event)
    row.update(kept_unique_P=len(kept),kept_P_occurrences=len(suffix_plays))
    if not kept:return omitted(row,"no_kept_suffix_anchors",{})
    why,v,notes=fast_word(s,list(kept.values()),w)
    row["word_probe"]=notes
    if why!="found":return omitted(row,"word_"+why,{})
    need(v is not None and len(v)<len(w),"not a strictly shorter candidate")
    g=reference_board(s.board)
    need(all(ref(g,p.start,v)==p.end for p in kept.values()),"independent suffix certificate")
    row["new_word_len"]=len(v)
    out=run_four(bin_path,s,B,phase,orig,x.pose,y.pose,w,v)
    row.update(common_stop=out["stop"],common_states=out["states"],common_sites=out["sites"],map_slots=out["map_slots_per_arm"])
    row["status"]="four_arm_running" if not out["stop"] else out["stop"]
    for name in ARM:
        d=out["arms"][name]
        prefix=d.pop("private_prefix") # Never publish the bytes.
        row["arms"][name]=d
        if d["status"]!="optimal":
            need(not prefix,"non-optimal arm emitted prefix")
            continue
        try:
            new=prefix+tape[cut:]
            rc=independent_replay(s,new)
            z=rc.registers[0]
            chosen=v if name.startswith("new") else w
            expect_E=r.E+(len(chosen)-len(w))*len(suffix_plays)
            need(len(rc.registers)==1 and z.printed_body==chosen and z.played_body==chosen,"wrong candidate body")
            need(z.close_key<len(prefix) and int(z.open_key>rc.swaps[0].key)==phase,"registration phase changed")
            if name.endswith("fixed"):need(z.start==orig.start,"fixed arm moved")
            need(swapeffects(r)==swapeffects(rc) and r.grid==rc.grid and rc.end==r.end and rc.hand==r.hand,
                 "whole replay or S contract mismatch")
            need(rc.swaps[1].key+1==len(prefix) and rc.swaps[1].right_after_E==B,"exact prefix E or endpoint mismatch")
            need(post_plays(rc,len(prefix))==suffix_plays and rc.E==expect_E,"suffix P boundary or E mismatch")
            d.update(status="validated",A=len(new),E=rc.E,exact_local_E=B,prefix_A=len(prefix),
                     registered_from=z.start,registered_to=z.end,
                     local_prefix_sha=sha(prefix.encode("ascii")))
        except (ValueError,IndexError) as err:
            d["status"]="candidate_replay_rejected";d["why"]=str(err)
    arms=row["arms"]
    if not out["stop"] and arms["old_fixed"]["status"]=="validated":
        need(arms["old_fixed"]["A"]<=len(tape),"captured prefix should be expressible in pinned arm")
    if arms["old_moved"]["status"]==arms["new_moved"]["status"]=="validated":
        delta=arms["old_moved"]["A"]-arms["new_moved"]["A"]
        row.update(status="paired",same_E_delta_A=delta,outcome="strict" if delta>0 else "tie_or_worse")
    elif not out["stop"]:
        row["status"]="no_paired_validated_result"
    return row

def main():
    p=argparse.ArgumentParser(__doc__)
    p.add_argument("archive",type=Path)
    p.add_argument("ledger",type=Path)
    p.add_argument("driver",type=Path)
    p.add_argument("driver_sha")
    p.add_argument("qa_stdout",type=Path)
    a=p.parse_args()
    exe=a.driver.resolve()
    need(sha(exe.read_bytes())==a.driver_sha,"driver SHA mismatch")
    qa=a.qa_stdout.read_text()
    need(all(m in qa for m in QA_MARKERS),"artificial prerequisites did not pass")
    assets=read_assets(a.archive,a.ledger)
    rows=[]
    for info,(data,raw) in assets:
        try:
            rows.append(case(exe,info,data,raw))
        except (ValueError,IndexError,subprocess.SubprocessError) as err:
            rows.append(omitted(row_label(info,data,raw),"readback_error",{"reason":str(err)}))
    need(len(rows)==6,"denominator lost")
    need(sha(a.archive.read_bytes())==ARCHIVE and sha(a.ledger.read_bytes())==LEDGER and
         sha(exe.read_bytes())==a.driver_sha,"saved source mutated")
    report={"scope":"six previously used development captures only", "raw_members_verified":12,
            "statuses":dict(Counter(r["status"] for r in rows)),
            "all_arm_statuses":dict(Counter(v["status"] for r in rows for v in r["arms"].values())),
            "paired":sum(r["status"]=="paired" for r in rows),
            "strict":sum(r.get("outcome")=="strict" for r in rows),"cases":rows,
            "driver_sha":a.driver_sha,"qa_stdout_sha":sha(a.qa_stdout.read_bytes())}
    print(json.dumps(report,sort_keys=True,indent=2))
if __name__=="__main__":main()

