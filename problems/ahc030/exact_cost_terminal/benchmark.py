#!/usr/bin/env python3
"""Official cost A/B, independent reveal/score/protocol and separate live smoke."""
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
from statistics import mean, median
import subprocess
from time import perf_counter

COHORT={"dev":16,"holdout":56,"bare":6}
TAGS=("phases","components","complete","nodes","eliminated","joint_proof","pool","pool_size",
      "pool_questions","answer_actions","binary_visits","one_shot","scan","survey_k","gain_micros")


def sha(body):
    return hashlib.sha256(body).hexdigest()


def save(p,rows):
    with p.open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(rows)


def generate(tool,work):
    old=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    official=set(map(int,(tool.parent/"system_seeds.txt").read_text().split()))
    assert len(old)==160 and len(official)==3000 and old.isdisjoint(official)
    used=old|official
    rows=[]
    for cohort,c in COHORT.items():
        for i in range(c):
            label=f"dot-ahc030-joint-cost-terminals-b1/{cohort}/{i}"
            seed=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert seed not in used
            used.add(seed)
            rows.append(dict(cohort=cohort,index=i,seed=seed,label=label,file=f'{len(rows):04d}.txt'))
    seedfile=work/"seeds.txt"
    seedfile.write_text("".join(f'{r["seed"]}\n' for r in rows))
    subprocess.run([tool/"target/release/gen",seedfile],cwd=work,check=True)
    forbid={sha(f.read_bytes()) for f in (tool/"in").glob("*.txt")}
    assert len(forbid)==100
    for r in rows:
        h=sha((work/"in"/r["file"]).read_bytes())
        assert h not in forbid
        forbid.add(h);r["input_sha256"]=h
    save(work/"cases.csv",rows)
    return rows


class Judge:
    def __init__(self,data):
        z=iter(data.split())
        n,m,eps=int(next(z)),int(next(z)),float(next(z))
        self.n,self.m,self.eps=n,m,eps
        self.l=n*n
        assert 10<=n<=20 and 2<=m<=20 and .01<=eps<=.20
        self.shapes=[]
        for _ in range(m):
            k=int(next(z))
            self.shapes.append([(int(next(z)),int(next(z))) for _ in range(k)])
        shifts=[(int(next(z)),int(next(z))) for _ in range(m)]
        hidden=[0]*self.l
        for sh,(dy,dx) in zip(self.shapes,shifts,strict=True):
            for dy0,dx0 in sh:
                y,x=dy+dy0,dx+dx0
                assert 0<=y<n and 0<=x<n
                hidden[y*n+x]+=1
        declared=[int(next(z)) for _ in range(self.l)]
        assert hidden==declared
        self.hidden=hidden
        self.truth={i for i,h in enumerate(hidden) if h>0}
        self.noise=[float(next(z)) for _ in range(2*self.l)]
        assert next(z,None) is None
        self.step=0;self.solved=False
        self.drills=self.surveys=self.guesses=self.wrong=0
        self.paid=0.;self.fractional=0.
        self.obs=set()
        self.actions=[]
        self.comments=[]
        self.survey_history=[]

    def intro(self):
        rows=[f"{self.n} {self.m} {self.eps:.2f}\n"]
        rows += [str(len(sh))+" "+" ".join(f"{y} {x}" for y,x in sh)+"\n" for sh in self.shapes]
        return "".join(rows).encode()

    def operate(self,line):
        line=line.strip()
        if not line:return
        if line.startswith(b"#"):
            self.comments.append(line)
            return
        assert not self.solved and 0<=self.step<2*self.l
        cmd,k,*data=line.split()
        k=int(k);data=list(map(int,data))
        assert cmd in (b"q",b"a") and 1<=k<=self.l and len(data)==2*k
        assert all(0<=v<self.n for v in data)
        cells={y*self.n+x for y,x in zip(data[::2],data[1::2],strict=True)}
        assert len(cells)==k
        self.actions.append(line)
        if cmd==b"a":
            self.guesses+=1
            ans=int(cells==self.truth)
            if ans:self.solved=True
            else:
                self.wrong+=1;self.paid+=1
        elif k==1:
            self.drills+=1
            site=next(iter(cells))
            assert site not in self.obs
            self.obs.add(site)
            self.paid+=1
            ans=self.hidden[site]
        else:
            self.surveys+=1
            price=1/math.sqrt(k)
            self.fractional+=price;self.paid+=price
            v=sum(self.hidden[i] for i in cells)
            mu=(k-v)*self.eps+v*(1-self.eps)
            sigma=math.sqrt(k*self.eps*(1-self.eps))
            ans=max(0,math.floor(mu+sigma*self.noise[self.step]+.5))
            self.survey_history.append((self.step+1,k,v,ans))
        self.step+=1
        return ans

    def result(self):
        score=math.floor(1e6*max(self.paid,1./self.n)+.5) if self.solved else 10**9
        return dict(n=self.n,m=self.m,eps=self.eps,score=score,solved=int(self.solved),ops=self.step,
                    cost=self.paid,drills=self.drills,surveys=self.surveys,guesses=self.guesses,wrong=self.wrong,
                    fractional=self.fractional,action_sha256=sha(b"\n".join(self.actions)),
                    survey_history=json.dumps(self.survey_history,separators=(",",":")))


def replay(data,actions):
    j=Judge(data)
    for line in actions.splitlines():j.operate(line)
    return j


def official(tool,work,row,arm):
    case=work/"in"/row["file"]
    data=case.read_bytes()
    t=perf_counter()
    r=subprocess.run([tool/"target/release/tester",work/arm],input=data,capture_output=True,cwd=work,timeout=4)
    sec=perf_counter()-t
    assert r.returncode==0 and sec<3,(row,arm,sec,r.stderr)
    independent=replay(data,r.stdout)
    out=independent.result()
    assert re.fullmatch(rb"Score = "+str(out["score"]).encode()+rb"\s*",r.stderr),(row,arm,out,r.stderr)
    out.update(cohort=row["cohort"],seed=row["seed"],arm=arm,seconds=round(sec,6))
    if arm not in ("base","bare"):
        notes=[x for x in independent.comments if x.startswith(b"#COST ")]
        assert notes
        fields=notes[-1].split()[1:]
        out.update(zip(TAGS,map(int,fields),strict=True))
        assert out["answer_actions"]==out["guesses"] and out["one_shot"]==out["surveys"]
    else:assert not independent.comments
    (work/(row["file"]+"."+arm+".txt")).write_bytes(r.stdout)
    return out


def independent_live(binary,data):
    t=perf_counter();j=Judge(data)
    with subprocess.Popen([binary],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,bufsize=0) as p:
        try:
            p.stdin.write(j.intro())
            raw=b""
            stop=t+3
            while not j.solved and j.step<2*j.l:
                while b"\n" not in raw:
                    left=stop-perf_counter()
                    assert left>0 and select.select([p.stdout],[],[],left)[0],"response timed out"
                    new=os.read(p.stdout.fileno(),8192)
                    assert new
                    raw+=new
                    assert len(raw)<65536
                line,raw=raw.split(b"\n",1)
                v=j.operate(line)
                if v is not None:p.stdin.write(f"{v}\n".encode())
            p.stdin.close()
            rc=p.wait(timeout=max(.01,stop-perf_counter()))
            assert rc==0 and not raw and not p.stdout.read() and not p.stderr.read()
            assert perf_counter()<stop
            return j.result(),perf_counter()-t
        finally:
            if p.poll() is None:p.kill()


def paired(a,b):
    rows=list(zip(a,b,strict=True))
    assert all(x["seed"]==y["seed"] for x,y in rows)
    delta=[y["score"]-x["score"] for x,y in rows]
    ratio=[y["score"]/x["score"] for x,y in rows]
    return dict(cases=len(rows),best_delta=min(delta),worst_delta=max(delta),total_delta=sum(delta),
                wtl=[sum(x<0 for x in delta),sum(x==0 for x in delta),sum(x>0 for x in delta)],
                mean_paired_ratio=mean(ratio),median_paired_ratio=median(ratio),
                regression=[dict(seed=y["seed"],n=y["n"],m=y["m"],eps=y["eps"],old=x["score"],new=y["score"],
                                 delta=d,old_drills=x["drills"],new_drills=y["drills"],new_wrong=y["wrong"],
                                 new_survey=y["surveys"]) for (x,y),d in zip(rows,delta) if d>0])


def summarize(rows):
    arms=defaultdict(list)
    for r in rows:arms[r["arm"]].append(r)
    report={}
    for k,v in arms.items():
        z=dict(cases=len(v),max_wall=max(r["seconds"] for r in v),median_wall=median(r["seconds"] for r in v),
               max_ops=max(r["ops"] for r in v),max_cost=max(r["cost"] for r in v),
               median_cost=median(r["cost"] for r in v),min_cost=min(r["cost"] for r in v),
               max_wrong=max(r["wrong"] for r in v))
        for t in ("score","solved","ops","cost","drills","surveys","guesses","wrong","fractional")+TAGS:
            z[t]=sum(x.get(t,0) for x in v)
        if k=="bare":z["max_independent_wall"]=max(r["independent_seconds"] for r in v)
        report[k]=z
    for x,y in (("base","joint"),("base","guess"),("base","survey"),("joint","guess"),("guess","survey")):
        if x in arms and y in arms:
            q=paired(arms[x],arms[y])
            for dim,key in (("noise",lambda z: "low" if z["eps"]<=.1 else "high"),
                            ("shape_count",lambda z:str(z["m"]) if z["m"]<=4 else "5+" )):
                q[dim]={}
                for k in sorted({key(z) for z in arms[y]}):
                    a,b=(list(z for z in arms[t] if key(z)==k) for t in (x,y))
                    q[dim][k]=paired(a,b)
            asked=[i for i,r in enumerate(arms[y]) if r["surveys"]>0]
            if asked:q["on_surveys_only"]=paired([arms[x][i] for i in asked],[arms[y][i] for i in asked])
            report[y+"_vs_"+x]=q
    return report


def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path);p.add_argument("work",type=Path)
    p.add_argument("--part",choices=("dev","holdout","bare","all"),default="all")
    p.add_argument("--generate-only",action="store_true")
    a=p.parse_args();tool,work=a.tools.resolve(),a.work.resolve()
    if a.generate_only:
        generate(tool,work);return
    if (work/"cases.csv").exists():
        with (work/"cases.csv").open() as f: rows=list(csv.DictReader(f))
    else: rows=generate(tool,work)
    for cohort in COHORT:
        if a.part not in (cohort,"all"):continue
        arms=("bare",) if cohort=="bare" else ("base","joint","guess","survey")
        results=[]
        for i,row in enumerate(r for r in rows if r["cohort"]==cohort):
            vals={}
            for j in range(len(arms)):
                name=arms[(i+j)%len(arms)]
                vals[name]=official(tool,work,row,name)
            if cohort=="bare":
                ext,sec=independent_live(work/"bare",(work/"in"/row["file"]).read_bytes())
                assert all(ext[k]==vals["bare"][k] for k in ext)
                vals["bare"]["independent_seconds"]=round(sec,6)
            results.extend(vals[name] for name in arms)
            save(work/(cohort+".csv"),results)
            print(cohort,row["seed"]," ".join(f'{name}={vals[name]["score"]}/{vals[name]["drills"]}/{vals[name]["surveys"]}/{vals[name]["wrong"]}/{vals[name]["seconds"]}'
                                                  for name in arms),flush=True)
        s=summarize(results)
        (work/(cohort+"-summary.json")).write_text(json.dumps(s,indent=2)+"\n")
        print(json.dumps({k:{p:q for p,q in r.items() if isinstance(q,(int,float,list)) and p!="regression"}
                          for k,r in s.items()},indent=2),flush=True)


if __name__=="__main__":
    main()
