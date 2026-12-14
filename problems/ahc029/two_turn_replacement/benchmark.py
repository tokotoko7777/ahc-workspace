#!/usr/bin/env python3
"""AHC029: official tester, independent chronological replay, and live smoke."""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import re
import select
from statistics import median
import subprocess
from time import perf_counter

SIZES={"dev":24,"holdout":80,"bare":8}
FIELDS=("opportunities","orig_cancel","veto_evals","veto_changes","pro_evals","proposals",
        "pro_changes","protected","deadline_skips","model_gain","logged_level","logged_score")


def sha(b):
    return hashlib.sha256(b).hexdigest()


def csv_save(f,rows):
    with f.open("w",newline="") as out:
        w=csv.DictWriter(out,fieldnames=list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


def generate(tool,work):
    official=set(map(int,(tool.parent/"system_seeds.txt").read_text().split()))
    old=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    assert len(official)==3000 and len(old)==126 and official.isdisjoint(old)
    used=official|old
    rows=[]
    for g,cnt in SIZES.items():
        for i in range(cnt):
            label=f"dot-ahc029-known-hand-two-turn-replacement-b1/{g}/{i}"
            s=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert s not in used
            used.add(s)
            rows.append(dict(split=g,index=i,seed=s,label=label,file=f'{len(rows):04}.txt'))
    seed_file=work/"seeds.txt"
    seed_file.write_text("".join(f"{r['seed']}\n" for r in rows))
    subprocess.run([tool/"target/release/gen",seed_file],cwd=work,check=True)
    forbidden={sha(p.read_bytes()) for p in (tool/"in").glob("*.txt")}
    assert len(forbidden)==100
    for r in rows:
        body=(work/"in"/r["file"]).read_bytes()
        h=sha(body);assert h not in forbidden
        forbidden.add(h);r["input_sha256"]=h
    csv_save(work/"cases.csv",rows)
    return rows


class Game:
    def __init__(self,data):
        z=iter(map(int,data.split()))
        self.n,self.m,self.k,self.t=(next(z) for _ in range(4))
        assert 2<=self.n<=7 and 2<=self.m<=8 and 2<=self.k<=5
        def pairs(n):
            return [(next(z),next(z)) for _ in range(n)]
        self.p=pairs(self.m)
        self.queue=pairs(self.m*self.t)
        self.hand=pairs(self.n)
        self.offers=[[(next(z),next(z),next(z)) for _ in range(self.k)] for _ in range(self.t)]
        assert next(z,None) is None
        assert all(row[0]==(0,1,0) for row in self.offers)
        self.money=self.pos=self.l=self.turn=0
        self.got=[0]*5;self.used=[0]*5
        self.finished=self.canceled=self.earned=self.expense=0
        self.level_turns=[]
        self.first_growth_cash=-1
        self.prefix_count=0
        self.rows=[]

    @staticmethod
    def lines(x):
        return "".join(" ".join(map(str,r))+"\n" for r in x).encode()

    def intro(self):
        return self.lines([(self.n,self.m,self.k,self.t),*self.hand,*self.p])

    def play(self,c,j):
        assert 0<=c<self.n and 0<=j<self.m and self.turn<self.t
        assert len(self.rows)==2*self.turn
        self.rows.append((c,j))
        kind,s=self.hand[c]
        assert kind not in (1,3,4) or j==0
        self.used[kind]+=1
        if kind==4:
            if self.l==0:self.first_growth_cash=self.money
            self.l+=1
            self.level_turns.append(self.turn+1)
            assert self.l<=20
        else:
            replace=[]
            for i,(h,v) in enumerate(self.p):
                if i!=j and kind in (0,2):continue
                if kind<2:
                    result=h-s
                    if result>0:
                        self.p[i]=(result,v)
                        continue
                    self.money+=v;self.earned+=v;self.finished+=1
                else:self.canceled+=1
                replace.append(i)
            for i in replace:
                h,v=self.queue[self.pos]
                self.p[i]=(h<<self.l,v<<self.l);self.pos+=1
        self.menu=[(typ,w<<self.l,p<<self.l) for typ,w,p in self.offers[self.turn]]
        return self.lines([*self.p,(self.money,),*self.menu])

    def pick(self,c,a):
        assert 0<=a<self.k and len(self.rows)==2*self.turn+1
        self.rows.append((a,))
        t,w,p=self.menu[a]
        assert 0<=p<=self.money
        self.money-=p;self.expense+=p;self.got[t]+=1
        self.hand[c]=(t,w)
        self.turn+=1
        if not self.level_turns or self.level_turns[0]==self.turn:
            self.prefix_count=len(self.rows)

    def result(self):
        assert self.turn==self.t and len(self.rows)==2*self.t
        assert self.money==self.earned-self.expense and self.money>=0
        return dict(score=self.money,level=self.l,n=self.n,m=self.m,k=self.k,
                    finished=self.finished,canceled=self.canceled,earned=self.earned,spent=self.expense,
                    level_turns=":".join(map(str,self.level_turns)),first_growth=self.level_turns[0] if self.level_turns else 0,
                    first_growth_cash=self.first_growth_cash,pre_growth_sha256=sha(self.lines(self.rows[:self.prefix_count])),
                    transcript_sha256=sha(self.lines(self.rows)),
                    **{f'used{i}':x for i,x in enumerate(self.used)},
                    **{f'bought{i}':x for i,x in enumerate(self.got)})


def replay(data,actions):
    game=Game(data)
    rows=[tuple(map(int,x.split())) for x in actions.splitlines() if x and not x.startswith(b"#")]
    assert len(rows)==2*game.t
    for t in range(game.t):
        c,j=rows[2*t];(a,)=rows[2*t+1]
        game.play(c,j);game.pick(c,a)
    return game.result()


def official(tool,work,row,arm):
    case=work/"in"/row["file"]
    data=case.read_bytes()
    t=perf_counter()
    x=subprocess.run([tool/"target/release/tester",work/arm],input=data,cwd=work,capture_output=True,timeout=3)
    sec=perf_counter()-t
    assert x.returncode==0 and 0<sec<2,(row,arm,sec,x.stderr[:300],x.stdout[-200:])
    score=replay(data,x.stdout)
    score.update(split=row["split"],seed=row["seed"],arm=arm,seconds=round(sec,6))
    lines=x.stderr.splitlines()
    official_line=[s for s in lines if s.startswith(b"Score =")]
    assert official_line==[b"Score = "+str(score["score"]).encode()],x.stderr
    if arm in ("old","bare"):
        assert lines==official_line,(arm,x.stderr)
    else:
        tags=[s for s in lines if s.startswith(b"REROLL ")]
        assert len(tags)==1 and len(lines)==2,(arm,x.stderr)
        assert re.fullmatch(rb"REROLL "+rb" ".join([rb"(\d+)"]*len(FIELDS)),tags[0]),tags[0]
        score.update(zip(FIELDS,map(int,tags[0].split()[1:]),strict=True))
        assert score["logged_level"]==score["level"] and score["logged_score"]==score["score"]
        assert score["deadline_skips"]==0 and score["veto_changes"]<=score["veto_evals"]
        assert score["pro_changes"]<=score["pro_evals"]
    (work/(row["file"]+"."+arm+".txt")).write_bytes(x.stdout)
    return score


def simulate_live(exe,data):
    start=perf_counter()
    g=Game(data)
    with subprocess.Popen([exe],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,bufsize=0) as p:
        try:
            stop=start+2
            raw=b""
            def line(length):
                nonlocal raw
                while b"\n" not in raw:
                    wait=stop-perf_counter()
                    assert wait>0 and select.select([p.stdout],[],[],wait)[0],"turn timed out"
                    new=os.read(p.stdout.fileno(),4096);assert new
                    raw+=new
                    assert len(raw)<16384
                z,raw=raw.split(b"\n",1)
                result=tuple(map(int,z.split()))
                assert len(result)==length
                return result
            p.stdin.write(g.intro())
            for _ in range(g.t):
                c,j=line(2)
                p.stdin.write(g.play(c,j))
                a,=line(1)
                g.pick(c,a)
            p.stdin.close()
            rc=p.wait(timeout=max(.005,stop-perf_counter()))
            assert rc==0 and not raw and not p.stdout.read() and not p.stderr.read()
            assert perf_counter()<stop
            return g.result(),perf_counter()-start
        finally:
            if p.poll() is None:p.kill()


def quantile(z,p):
    z=sorted(z)
    i=(len(z)-1)*p; k=int(i)
    return z[k]+(z[min(k+1,len(z)-1)]-z[k])*(i-k)


def delta(a,b):
    assert [z["seed"] for z in a]==[z["seed"] for z in b]
    diff=[y["score"]-x["score"] for x,y in zip(a,b)]
    log=[math.log1p(y["score"])-math.log1p(x["score"]) for x,y in zip(a,b)]
    dsum=sum(diff)
    lsum=math.fsum(log)
    losses=sorted((v,i) for i,v in enumerate(diff) if v<0)
    gains=sorted(((v,i) for i,v in enumerate(diff) if v>0),reverse=True)
    def extremes(z):
        return [dict(delta=d,seed=b[i]["seed"],old_score=a[i]["score"],new_score=b[i]["score"],
                     n=b[i]["n"],m=b[i]["m"],k=b[i]["k"],old_level=a[i]["level"],new_level=b[i]["level"],
                     veto=b[i].get("veto_changes",0),pro=b[i].get("pro_changes",0)) for d,i in z[:4]]
    return dict(total_delta=dsum,median_delta=median(diff),wtl=[sum(v>0 for v in diff),sum(v==0 for v in diff),sum(v<0 for v in diff)],
                median_log_ratio=math.exp(median(log)),geomean_log1p_ratio=math.exp(lsum/len(diff)),
                sum_old=sum(z["score"] for z in a),sum_new=sum(z["score"] for z in b),
                without_biggest_gain_sensitivity=dsum-(gains[0][0] if gains else 0),
                without_biggest_loss_sensitivity=dsum-(losses[0][0] if losses else 0),
                best=extremes(gains),worst=extremes(losses))


def aggregate(rows):
    grouped=defaultdict(list)
    for r in rows:grouped[r["arm"]].append(r)
    report={}
    for arm,z in grouped.items():
        v=[r["score"] for r in z]
        d=dict(cases=len(z),sum_score=sum(v),min=min(v),p10=quantile(v,.1),median=median(v),p90=quantile(v,.9),
               max=max(v),max_wall=max(x["seconds"] for x in z),median_wall=median(x["seconds"] for x in z),
               groups={})
        for k in ("level","finished","canceled","earned","spent")+FIELDS[:10]+tuple(f"used{i}" for i in range(5)):
            d[k]=sum(x.get(k,0) for x in z)
        by_level={}
        for h in (1,2,4,8,12,16,20):
            ts=[int(x["level_turns"].split(":")[h-1]) for x in z if x["level"]>=h]
            by_level[str(h)]=dict(achieved=len(ts),median_turn=median(ts) if ts else None)
        d["by_level"]=by_level
        if arm in ("veto","both"):
            d["changed_cases"]=sum((x["veto_changes"]+x["pro_changes"])>0 for x in z)
        report[arm]=d
    for a,b in (("base","veto"),("base","both"),("veto","both")):
        if a not in grouped or b not in grouped:continue
        arrays=grouped[a],grouped[b]
        report[b+"_vs_"+a]=delta(*arrays)
        by_size={}
        for axis in ("n","m","k"):
            by_size[axis]={}
            for v in sorted({x[axis] for x in arrays[0]}):
                u,w=(list(r for r in q if r[axis]==v) for q in arrays)
                by_size[axis][str(v)]=delta(u,w)
        report[b+"_vs_"+a]["by_input"]=by_size
    return report


def main():
    p=argparse.ArgumentParser()
    p.add_argument("tool",type=Path);p.add_argument("work",type=Path)
    p.add_argument("--part",choices=("dev","holdout","bare","all"),default="all")
    p.add_argument("--generate-only",action="store_true")
    a=p.parse_args();tool,work=a.tool.resolve(),a.work.resolve()
    if a.generate_only:
        generate(tool,work);return
    if (work/"cases.csv").exists():
        with (work/"cases.csv").open() as f:rows=list(csv.DictReader(f))
    else:rows=generate(tool,work)
    for part in SIZES:
        if a.part not in (part,"all"):continue
        group=[x for x in rows if x["split"]==part]
        if part=="dev":arms=("old","base","veto","both")
        elif part=="holdout":arms=("base","veto","both")
        else:arms=("bare",)
        out=[]
        for i,row in enumerate(group):
            z={}
            for v in range(len(arms)):
                arm=arms[(v+i)%len(arms)]
                z[arm]=official(tool,work,row,arm)
            if part!="bare":
                assert len({q["pre_growth_sha256"] for q in z.values()})==1,row
                if part=="dev":
                    assert z["base"]["transcript_sha256"]==z["old"]["transcript_sha256"],row
            else:
                a,sec=simulate_live(work/"bare",(work/"in"/row["file"]).read_bytes())
                assert all(a[k]==z["bare"][k] for k in a),row
                z["bare"]["independent_live_seconds"]=round(sec,6)
            out.extend(z[arm] for arm in arms)
            csv_save(work/(part+".csv"),out)
            print(part,row["seed"]," ".join(f'{u}={z[u]["score"]}/{z[u]["level"]}/{z[u]["seconds"]}'
                                            for u in arms),flush=True)
        report=aggregate(out)
        (work/(part+"-summary.json")).write_text(json.dumps(report,indent=2)+"\n")
        short={k:({q:x[q] for q in ("cases","sum_score","median","level","max_wall")} if "cases" in x
                   else {q:x[q] for q in ("total_delta","median_delta","wtl","geomean_log1p_ratio")})
               for k,x in report.items()}
        print(json.dumps(short,indent=2),flush=True)


if __name__=="__main__":
    main()
