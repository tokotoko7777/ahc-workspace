#!/usr/bin/env python3
"""Diagnose exactly the six already-used swap-window inputs and 298e captures.
No solving, no new inputs, no official scoring, no timing; no archive member is extracted to disk.
"""
import argparse
from collections import Counter
import csv
from dataclasses import asdict,dataclass
from hashlib import sha256
from io import StringIO
import json
from pathlib import Path
import re
import tarfile
from qa_prefilter import Ahead, Case, DIR, inspect, ref, reference_board, wall

ARCHIVE="44b05f2a60ee649d362daac8f5196dadead8e46fb2657a236e2d2af48b2c3ef8"
LEDGER="1166b5bbb2f05d233e1a2b78cfcc998455720770eb8cb2f97ebbc5b72c3f45af"
MAX_SEEN=50000
MAX_POP=50000
MAX_ROUNDS=6
NARROW_EXPANDED=10
ALPHABET="FLR"


def need(cond,msg):
    if not cond: raise ValueError(msg)


def sha(x): return sha256(x).hexdigest()


def read_assets(archive_path,ledger_path):
    a=archive_path.read_bytes()
    l=ledger_path.read_bytes()
    need(sha(a)==ARCHIVE and sha(l)==LEDGER,"source did not match frozen digests")
    pre=list(csv.DictReader(StringIO(l.decode())))
    need([r["case"] for r in pre]==[f"{i:04}" for i in range(6)],"only the six fixed development captures allowed")
    need(all(r["role"]=="previously_used_development" for r in pre),"other strata not allowed")
    keep=[]
    with tarfile.open(archive_path,"r:gz") as f:
        counts=Counter(x.name for x in f.getmembers())
        for r in pre:
            idx=r["case"]
            names=(f"work/dev/in/{idx}.txt",f"work/dev/{idx}.formalbest.captured.out")
            expect=(r["raw_input_sha"],r["captured_formalbest_sha"])
            contents=[]
            for name,digest in zip(names,expect):
                need(counts[name]==1,"missing or repeated exact member "+name)
                z=f.getmember(name)
                need(z.isfile() and 0<z.size<65536,"member outside expected type/size")
                with f.extractfile(z) as g: raw=g.read()
                need(sha(raw)==digest,"raw member SHA mismatch: "+name)
                contents.append(raw)
            keep.append((r,contents))
    return keep


@dataclass(frozen=True)
class Scene:
    board:Case
    cap:int
    balls:tuple
    bins:tuple
    @property
    def n(self): return self.board.h


def world(raw):
    t=raw.decode("ascii").splitlines()
    n,m,cap=map(int,t[0].split())
    need(10<=n<=20 and n/2<=m<=2*n and 1<=cap<=2*n*n*m,"input dimensions or T")
    need(len(t)==2*n+m,"input line count")
    v,h=t[1:1+n],t[1+n:2*n]
    need(all(len(x)==n-1 and not set(x)-set("01") for x in v),"vertical walls")
    need(all(len(x)==n and not set(x)-set("01") for x in h),"horizontal walls")
    walls=set()
    for y in range(n):
        for x in range(n-1):
            if v[y][x]=="1": walls.add(wall(y*n+x,y*n+x+1))
    for y in range(n-1):
        for x in range(n):
            if h[y][x]=="1": walls.add(wall(y*n+x,(y+1)*n+x))
    balls,bins=[],[]
    for row in t[2*n:]:
        a,b,c,d=map(int,row.split())
        need(all(0<=z<n for z in (a,b,c,d)),"ball coordinates")
        balls.append(a*n+b)
        bins.append(c*n+d)
    need(len(set(balls+bins))==2*m,"overlapping fixture pieces")
    return Scene(Case(n,n,frozenset(walls)),cap,tuple(balls),tuple(bins))


def read_buttons(raw):
    tok=raw.decode("ascii").split()
    need(tok and all(len(x)==1 and x in "FLRSMP" for x in tok),"expected preserved one-character button tokens")
    return "".join(tok)


@dataclass(frozen=True)
class Event:
    key:int
    start:tuple
    end:tuple
    epoch:int
    record_at:int


@dataclass(frozen=True)
class Closed:
    start_key:int
    end_key:int
    before:tuple
    after:tuple
    literal:str
    expanded:str


@dataclass
class Trace:
    end:tuple
    hand:int
    grid:dict
    expanded:int
    swaps:list
    regs:list
    plays:list


def replay(s,buttons):
    """Whole movement/recording/S replay; deliberately not the product transition code."""
    need(len(buttons)<=s.cap,"printed T exceeded")
    refboard=reference_board(s.board)
    at=(0,0,0)
    hand=-1
    grid={p:i for i,p in enumerate(s.balls)}
    expanded=0
    stored=""
    recording=None
    memory_id=-1
    plays,regs,swaps=[],[],[]
    for i,c in enumerate(buttons):
        if c=="M":
            if recording is None:
                recording=(i,at,[])
            else:
                first,begin,buf=recording
                stored="".join(buf)
                regs.append(Closed(first,i,begin,at,buttons[first+1:i],stored))
                memory_id=len(regs)-1
                recording=None
            continue
        origin=at
        for op in (stored if c=="P" else c):
            need(expanded<s.cap,"execution reaches [T+1]st basic; no partial certification")
            expanded+=1
            if op=="S":
                cell=at[0]*s.n+at[1]
                prev=hand
                hand=grid.pop(cell,-1)
                if prev>=0:grid[cell]=prev
                swaps.append((cell,prev,hand))
            else:
                at=ref(refboard,at,op)
            if recording is not None:
                recording[2].append(op)
        if c=="P":
            plays.append(Event(i,origin,at,memory_id,recording[0] if recording else -1))
    need(recording is None,"unclosed registration")
    need(hand==-1 and all(grid.get(cell)==idx for idx,cell in enumerate(s.bins)),"saved trace incomplete")
    return Trace(at,hand,grid,expanded,swaps,regs,plays)


class Product:
    def __init__(self,b):
        self.b=b
        self.table=[]
        for p in range(4*b.h*b.w):
            cell,d=divmod(p,4)
            y,x=divmod(cell,b.w)
            a,c=DIR[d]; yy,xx=y+a,x+c
            to=4*(yy*b.w+xx)+d
            if not(0<=yy<b.h and 0<=xx<b.w) or wall(cell,to//4) in b.walls: to=p
            self.table.append((to,p-d+(d+3)%4,p-d+(d+1)%4))
        self.seen=0;self.pop=0
    def encode(self,p):
        y,x,h=p
        return (y*self.b.w+x)*4+h
    def decode(self,p):
        o,h=divmod(p,4);y,x=divmod(o,self.b.w)
        return y,x,h
    def go(self,p,w):
        z=self.encode(p)
        for c in w: z=self.table[z][ALPHABET.index(c)]
        return self.decode(z)
    def shortest(self,obs,cap):
        base=tuple(self.encode(z["start"]) for z in obs)
        goal=tuple(self.encode(z["end"]) for z in obs)
        if self.seen>=MAX_SEEN or self.pop>=MAX_POP: return "bounded",None
        queued={base:0}
        nodes=[(base,0,0,"")]
        self.seen+=1
        for j,(state,depth,parent,c) in enumerate(nodes):
            if self.pop>=MAX_POP:return "bounded",None
            self.pop+=1
            if state==goal:
                letters=[]
                while j:
                    state,depth,j,c=nodes[j]
                    letters.append(c)
                return "found","".join(reversed(letters))
            if depth==cap:continue
            for c,a in enumerate(ALPHABET):
                new=tuple(self.table[p][c] for p in state)
                if new in queued:continue
                if self.seen>=MAX_SEEN:return "bounded",None
                self.seen+=1
                queued[new]=len(nodes)
                nodes.append((new,depth+1,j,a))
        return "no_shorter",None


def inspect_case(label,data,raw):
    s=world(data); tape=read_buttons(raw); trace=replay(s,tape)
    base=dict(case=label["case"],scope="prior_development_only",input_sha=sha(data),
              raw_formalbest_capture_sha=sha(raw),dimensions=(s.n,len(s.balls)),T=s.cap,A=len(tape),E=trace.expanded,
              printed_slack=s.cap-len(tape),expanded_slack=s.cap-trace.expanded,
              expanded_slack_le_10=(s.cap-trace.expanded)<=NARROW_EXPANDED,
              registered=len(trace.regs),P=len(trace.plays),status="inapplicable",turn_checks=[])
    if len(trace.regs)!=1:
        base["reason"]="not_single_generation"
        return base
    reg=trace.regs[0]
    w=reg.literal
    if not w or len(w)>32 or set(w)-set("FLR") or reg.expanded!=w:
        base["reason"]="not_supported_pure_FRL_literal"
        return base
    if not trace.plays or any(z.epoch!=0 or z.record_at!=-1 for z in trace.plays):
        base["reason"]="not_directly_played_only_outside_recording"
        return base
    rows=[dict(key=reg.start_key,kind="registration",start=reg.before,end=reg.after,uses=1)]
    lookup={reg.before:0}
    for p in trace.plays:
        if p.start not in lookup:
            lookup[p.start]=len(rows)
            rows.append(dict(key=p.key,kind="play",start=p.start,end=p.end,uses=1))
        else:
            q=rows[lookup[p.start]]
            need(q["end"]==p.end,"same FRL starts at a different endpoint")
            q["uses"]+=1
    table=Ahead(s.board)
    pm=Product(s.board)
    exact_ref=reference_board(s.board)
    for z in rows:
        need(pm.go(z["start"],w)==z["end"]==ref(exact_ref,z["start"],w),"old contract cross-check")
    starts=[x["start"] for x in rows]
    ends=[x["end"] for x in rows]
    rule=inspect(table,starts,ends,len(w))
    need(rule.status!="inconsistent","invalid old contract")
    base.update(old_word=w,kind="literal_F" if set(w)=={"F"} else "mixed_FRL",unique_anchors=len(rows),
                copies=1+len(trace.plays),prefilter=asdict(rule),search_seen=0,search_pops=0,limiting_anchors=[],
                anchors=[dict(z,forward_runway=table.tip[z["start"]]) for z in rows])
    vv=None
    if rule.status=="exact_f":
        need(rule.literal is not None,"missing exact F word")
        vv=rule.literal
        base["D_F"]=len(vv)
        for row in rows:
            run=min(len(vv),table.tip[row["start"]])
            if run==len(vv):
                base["limiting_anchors"].append(dict(row,runway=table.tip[row["start"]],reason="attains_D"))
        if len(vv)>=len(w):
            base["status"]="exact_no_shorter_F"
            return base
    elif rule.status=="cannot_shorten":
        base["status"]="exact_no_shorter_bound"
        for k,row in enumerate(rows):
            if len(rows)==1:
                base["limiting_anchors"].append(dict(row,reason="only_anchor"))
                break
            alt=inspect(table,starts[:k]+starts[k+1:],ends[:k]+ends[k+1:],len(w))
            if alt.bound<rule.bound:
                base["limiting_anchors"].append(dict(row,reason="drops_joint_bound",bound_without=alt.bound))
        return base
    else:
        live=list(range(min(2,len(rows))))
        for _ in range(MAX_ROUNDS):
            reason,q=pm.shortest([rows[k] for k in live],len(w)-1)
            base["search_seen"]=pm.seen; base["search_pops"]=pm.pop
            step=dict(rows_used=live.copy(),status=reason,word=q)
            base["turn_checks"].append(step)
            if reason!="found":
                base["status"]="exact_no_shorter_product" if reason=="no_shorter" else "bounded"
                base["reason"]=reason
                return base
            fail=next((j for j,r in enumerate(rows) if pm.go(r["start"],q)!=r["end"]),None)
            if fail is None:
                vv=q; break
            need(fail not in live,"product returned wrong tracked result")
            fail_row=rows[fail]
            step["first_counterexample"]=dict(fail_row,index=fail,got=pm.go(fail_row["start"],q))
            live.append(fail)
        if vv is None:
            base["status"]="bounded";base["reason"]="round_cap"
            return base
    need(len(vv)<len(w),"unproved strict shortening")
    new=tape[:reg.start_key+1]+vv+tape[reg.end_key:]
    now=replay(s,new)
    need(now.end==trace.end and now.swaps==trace.swaps and now.grid==trace.grid and now.hand==trace.hand,
         "edit changes complete swap/board trace")
    need(len(now.regs)==1 and now.regs[0].before==reg.before and now.regs[0].after==reg.after and
         len(now.plays)==len(trace.plays) and all((x.start,x.end,x.epoch)==(y.start,y.end,y.epoch)
                                               for x,y in zip(now.plays,trace.plays)),
         "edit changes registration or playback endpoints")
    change=len(w)-len(vv)
    need(len(tape)-len(new)==change and trace.expanded-now.expanded==change*base["copies"],
         "recording plus playback delta mismatch")
    base.update(status="strict_fixed_replay_confirmed",replacement=vv,new_A=len(new),new_E=now.expanded,
                A_saved=change,E_saved=trace.expanded-now.expanded)
    return base


def main():
    parser=argparse.ArgumentParser(__doc__)
    parser.add_argument("archive",type=Path)
    parser.add_argument("ledger",type=Path)
    cfg=parser.parse_args()
    assets=read_assets(cfg.archive,cfg.ledger)  # verify all 12 original members before parsing any input
    rows=[inspect_case(label,data,old) for (label,(data,old)) in assets]
    need(sha(cfg.archive.read_bytes())==ARCHIVE and sha(cfg.ledger.read_bytes())==LEDGER,"source changed")
    print(json.dumps({"scope":"previously used nonformal development only; no adoption or rank",
                      "eligible":sum(r["status"]!="inapplicable" for r in rows),
                      "statuses":dict(Counter(r["status"] for r in rows)),
                      "A_saved":sum(r.get("A_saved",0) for r in rows),"E_saved":sum(r.get("E_saved",0) for r in rows),
                      "raw_members_verified":12,"cases":rows},indent=2,sort_keys=True))


if __name__=="__main__": main()

