#!/usr/bin/env python3
"""Use the official AHC059 generator/vis and a separate board replayer."""
from pathlib import Path
import json,csv,hashlib,argparse,subprocess,re,time,os,tempfile
from old_replay import replay,verify_vis
COHORTS={"dev":12,"holdout":40,"fixed":10,"standalone":10,"reserve":40,"sample150":150}
STUDY={
  "old1550":("prior","11","1550","0","617231"),
  "old1720":("prior","11","1720","0","617231"),
  "old1880":("prior","11","1880","0","617231"),
  "same":("search","11","1720","0","617231","0","0"),
  "solo":("search","11","1720","0","617231","1","12"),
  "pair":("search","11","1720","0","617231","2","19"),
  "joint25":("search","11","1720","0","617231","3","25"),
  "joint55":("search","11","1720","0","617231","3","55"),
  "timed25":("search2","11","1720","0","617231","4","25"),
  "timed55":("search2","11","1720","0","617231","4","55"),
  "global55":("search3","11","1720","0","617231","6","55"),
  "mixed55":("search3","11","1720","0","617231","5","55"),
  "carry35":("search4","11","1720","0","617231","7","35"),
  "carry55":("search4","11","1720","0","617231","8","55"),
  "twist":("search5","12","1720","0","617231","0","0"),
  "twist_run":("search5","13","1720","0","617231","0","0"),
  "twist_edit":("search5","13","1720","0","617231","3","25"),
  "tape25":("search6","11","1720","0","617231","10","25"),
  "tape50":("search6","11","1720","0","617231","11","50"),
  "tape_twist":("search6","13","1720","0","617231","10","25"),
  "frozen_rotation":("candidate_rotation",),
  "frozen_slack":("candidate_slack",),
  "frozen_reversible":("candidate_reversible",),
  "oldboost":("incumbent_more","11","1720","0","617231"),
  "rescue25":("search7","11","1720","0","617231","12","25"),
  "rescue0":("search7","11","1720","0","617231","12","0"),
  "frozen_rescue":("candidate_rescue",),
  "frozen_rescue_slack":("candidate_rescue_slack",),
  "carry_fixed25":("search8","11","1720","0","617231","7","25"),
  "carry_fixed0":("search8","11","1720","0","617231","7","0"),
  "quiet":("quiet",),
  "quiet_rescue":("quiet_rescue",),
  "diag":("diag",),
}
def sha(d):return hashlib.sha256(d).hexdigest()
def csvrows(p):return list(csv.DictReader(p.open()))
def write(p,records):
 with p.open("w",newline="") as f:
  w=csv.DictWriter(f,list(dict.fromkeys(k for q in records for k in q)),lineterminator="\n")
  w.writeheader();w.writerows(records)
def generate(a):
 prior=set(map(int,(a.tools/"seeds.txt").read_text().split()))
 for f in (Path(__file__).parent/"excluded").glob("*.txt"):
  prior.update(map(int,f.read_text().split()))
 rows=[]
 for g,n in COHORTS.items():
  for i in range(n):
   seed=int.from_bytes(hashlib.sha256(f"dot-ahc059-reversible-relay-20261216/{g}/{i}".encode()).digest()[:8],"big")
   assert seed not in prior
   prior.add(seed)
   rows.append(dict(case=f"{len(rows):04d}",split=g,index=i,seed=seed))
 s=a.work/"seeds.txt";s.write_text("".join(f"{r['seed']}\n" for r in rows))
 subprocess.run([a.tools/"target/release/gen",s,"-d",a.work/"in"],cwd=a.work,check=True,timeout=90)
 tools_hash={sha(f.read_bytes()) for f in (a.tools/"in").glob("*.txt")}
 assert len(tools_hash)==100
 for r in rows:
  x=sha((a.work/"in"/(r["case"]+".txt")).read_bytes())
  assert x not in tools_hash; tools_hash.add(x); r["input_sha256"]=x
 write(a.work/"cases.csv",rows)
def agg(x,y):
 a=[int(z["moves"]) for z in x];b=[int(z["moves"]) for z in y]
 delta=[v-u for u,v in zip(a,b,strict=True)]
 return dict(raw=sum(b),points=16400*len(b)-sum(b),delta=sum(delta),wtl=[sum(z<0 for z in delta),delta.count(0),sum(z>0 for z in delta)],
             worst=max(delta),best=min(delta),max_us=max(int(z["elapsed_us"]) for z in y),
             max_cmd=max(int(z["commands"]) for z in y))
def run(a):
 os.sched_setaffinity(0,{a.cpu})
 rows=[r for r in csvrows(a.work/"cases.csv") if r["split"]==a.cohort]
 assert rows
 rows=rows[a.start:a.stop]; assert rows
 d=a.work/("ledger-"+a.key);d.mkdir(exist_ok=True)
 args={k:STUDY[k] for k in a.arms}
 man={k:sha((a.build/z[0]).read_bytes()) for k,z in args.items()}
 meta=d/"manifest.json"
 if meta.exists():assert json.loads(meta.read_text())==man
 else:meta.write_text(json.dumps(man)+"\n")
 for j,r in enumerate(rows):
  f=a.work/"in"/(r["case"]+".txt"); inp=f.read_bytes()
  assert sha(inp)==r["input_sha256"]
  order=a.arms[j%len(a.arms):]+a.arms[:j%len(a.arms)]
  with tempfile.TemporaryDirectory(dir=a.work) as tmp:
   wd=Path(tmp)
   for arm in order:
    dest=d/(r["case"]+"."+arm+".json")
    if dest.exists():continue
    exe,*c=args[arm]
    t0=time.perf_counter_ns()
    p=subprocess.run([a.build/exe,*c],input=inp,cwd=wd,timeout=(20 if a.diag else 2),capture_output=True,check=True)
    elapsed=(time.perf_counter_ns()-t0)//1000
    assert a.diag or elapsed<2000000,(r,arm,elapsed)
    m,s,_,k=replay(inp,p.stdout)
    assert verify_vis(a.tools/"target/release/vis",f,p.stdout,wd)==s
    mt=re.search(rb'Moves = (\d+)',p.stderr);assert mt is not None and int(mt[1])==m,(r,arm,p.stderr)
    note=dict(re.findall(r"(\w+)=(\d+)",p.stderr.decode()))
    if "transfers" in note:assert int(note["transfers"])==k
    actual=dict(r)|dict(arm=arm,moves=m,points=s,commands=len(p.stdout.splitlines()),puts=k,elapsed_us=elapsed,output_sha256=sha(p.stdout))|note
    (d/(r["case"]+"."+arm+".out")).write_bytes(p.stdout)
    dest.write_text(json.dumps(actual)+"\n")
  print(r["case"], {arm:json.loads((d/(r["case"]+"."+arm+".json")).read_text())["moves"] for arm in a.arms},flush=True)
 key=a.key if a.start is None and a.stop is None else f"{a.key}-{a.start}-{a.stop}"
 arms={arm:[json.loads((d/(r["case"]+"."+arm+".json")).read_text()) for r in rows] for arm in a.arms}
 write(a.work/(key+".csv"),[q for seq in arms.values() for q in seq])
 output={k:agg(next(iter(arms.values())),v) for k,v in arms.items()}
 (a.work/(key+".json")).write_text(json.dumps(output,indent=2)+"\n")
 print(output,flush=True)
def main():
 p=argparse.ArgumentParser()
 p.add_argument("task",choices=["generate","run"])
 for k in ["tools","work","build"]:p.add_argument(f"--{k}",type=lambda x:Path(x).resolve(),required=True)
 p.add_argument("--cohort",choices=list(COHORTS),default="dev")
 p.add_argument("--key",default="bench")
 p.add_argument("--cpu",type=int,default=7)
 p.add_argument("--arms",nargs="+",default=["old1720","joint25"])
 p.add_argument("--start",type=int);p.add_argument("--stop",type=int)
 p.add_argument("--diag",action="store_true")
 a=p.parse_args()
 if a.task=="generate":generate(a)
 else:run(a)
if __name__=="__main__":main()
