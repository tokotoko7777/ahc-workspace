#!/usr/bin/env python3
"""Official-first reproducible AHC036 checks; solver wall excludes scorers."""
import argparse,csv,hashlib,json,re,subprocess,time,os
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
from reference_replay import replay,cmp,sheet
EXPECTED={"system-seeds.txt":"607aca150bd5f8f062937b02e6d14c15f7661aefbd279f150043e6d7e47f8d3c","input.csv":"f8cfcd01fcd78ecd9d6573189e369985306768c61577e7d4a3c79e5a9225b19f","result.csv":"da6d10f8d1339445009649d4e746709ca24751329a3434eb3ed645043174dccb","tools.zip":"6eb27811e0af9703ec36fc8bd44efdec110d1faa762161d4934d0a29d232944b","results.json":"af2c6161acceaa8f1b3fc8c31483375d54f21c2f707651d6f94c9684d0cb2174"}
PARTS={"dev":10,"hold":32,"verify":8,"fixed":8,"reserve":32}
def sha(x):return hashlib.sha256(x).hexdigest()
def verify(assets):
 for f,s in EXPECTED.items(): assert sha((assets/f).read_bytes())==s,f
 seeds=list(map(int,(assets/"system-seeds.txt").read_text().split()))
 assert len(seeds)==len(set(seeds))==2000
 return seeds
def head(x):return list(map(int,x.splitlines()[0].split()))
def generate(a):
 system=verify(a.assets)
 if a.cohort=="official":
  seed_file=a.assets/"system-seeds.txt"
  features=list(csv.DictReader((a.assets/"input.csv").open()))
  assert len(features)==2000
  records=[dict(seed=s,cohort="official",index=i,file=f"{i:04d}.txt") for i,s in enumerate(system)]
 else:
  older=list(map(int,(Path(__file__).parent/"prior-study-seeds.txt").read_text().split()))
  oldest=list(map(int,(Path(__file__).parent/"prior-archive-seeds.txt").read_text().split()))
  distributed=list(map(int,(a.assets/"tools/seeds.txt").read_text().split()))
  used=set(system+older+oldest+distributed)
  assert len(used)==2000+36+72+100
  records=[]
  for cohort,n in PARTS.items():
   for i in range(n):
    label=f"dot-ahc036-route-coverage-feedback-r2/{cohort}/{i}"
    s=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
    assert s not in used
    used.add(s)
    records.append(dict(seed=s,cohort=cohort,index=i,file=f"{len(records):04d}.txt"))
  seed_file=a.work/"seeds.txt"
  seed_file.write_text("".join(f"{r['seed']}\n" for r in records))
 if a.cohort!="official" or not (a.work/"gen.csv").exists() or (a.work/"gen.csv").stat().st_size==0:
  with (a.work/"gen.csv").open("wb") as f:
   subprocess.run([a.assets/"tools/target/release/gen",seed_file,"-v"],stdout=f,cwd=a.work,check=True,timeout=600)
 gen=list(csv.DictReader((a.work/"gen.csv").open()))
 assert len(gen)==len(records)
 for row,g in zip(records,gen,strict=True):
  f=row["file"]; assert int(g["seed"])==row["seed"] and g["file"]==f[:-4]
  raw=(a.work/"in"/f).read_bytes()
  n,m,t,la,lb=head(raw)
  assert n==t==600 and 4<=lb<=24
  if a.cohort=="official":
   o=features[int(row["index"])]
   assert (o["file"],int(o["seed"]),int(o["M"]),int(o["LA"]),int(o["LB"]))==(f[:-4],row["seed"],m,la,lb)
  row.update(input_sha256=sha(raw),m=m,la=la,lb=lb)
 assert len(set(r["input_sha256"] for r in records))==len(records)
 sheet(a.work/"cases.csv",records)
def task(args):
 a, row, cycle, core=args
 os.sched_setaffinity(0,{core})
 tag=row["file"].removesuffix(".txt")
 c=a.work/"in"/row["file"]
 data=c.read_bytes()
 assert sha(data)==row["input_sha256"]
 folder=a.work/(f"ledger-{a.key}")
 for j in range(len(a.arms)):
  name=a.arms[(j+cycle)%len(a.arms)]
  solver=(a.build/name)
  path=folder/f"{tag}.{name}.json"
  if path.exists():continue
  start=time.perf_counter()
  p=subprocess.run([solver],input=data,capture_output=True,check=True,timeout=(90 if a.diagnostic else 3))
  now=time.perf_counter()-start
  assert a.diagnostic or now<3,(name,tag,now)
  stats=replay(data,p.stdout)
  ofile=folder/f"{tag}.{name}.out"
  ofile.write_bytes(p.stdout)
  raw=subprocess.run([a.assets/"tools/target/release/vis",c,ofile],cwd=a.work,capture_output=True,check=True,timeout=25)
  official=re.search(rb"Score = (\d+)",raw.stderr+raw.stdout)
  assert official and int(official[1])==stats["score"],(name,tag,official,stats)
  model=re.search(rb"Model = (\d+)",p.stderr)
  assert not p.stderr or (model and int(model[1])==stats["score"]),(name,tag,p.stderr)
  if a.cohort!="official": (folder/f"{tag}.{name}.stderr").write_bytes(p.stderr)
  else: ofile.unlink()
  diag=" ".join(q for q in p.stderr.decode().splitlines() if q.startswith(("Trial","Feedback","Fixed","FAST","Splice","Trim","Motif")))
  stats.update(seconds=round(now,6),arm=name,seed=row["seed"],case=tag,input_sha256=row["input_sha256"],m=int(row["m"]),la=int(row["la"]),lb=int(row["lb"]),details=diag)
  tmp=path.with_suffix(".tmp")
  tmp.write_text(json.dumps(stats)+"\n"); tmp.replace(path)
def run(a):
 rows=[r for r in csv.DictReader((a.work/"cases.csv").open()) if r["cohort"]==a.cohort]
 assert rows
 rows=rows[a.start:a.stop]; assert rows
 folder=a.work/f"ledger-{a.key}"; folder.mkdir(exist_ok=True)
 man={n:sha((a.build/n).read_bytes()) for n in a.arms}|{"cases":sha((a.work/"cases.csv").read_bytes()),"scorer":sha((a.assets/"tools/target/release/vis").read_bytes())}
 meta=folder/"manifest.json"
 if meta.exists():assert json.loads(meta.read_text())==man
 else:meta.write_text(json.dumps(man)+"\n")
 cores=[int(c) for c in a.cores.split(",")]
 chunks=[[(a,r,i,c) for i,r in enumerate(rows) if i%len(cores)==j] for j,c in enumerate(cores)]
 def out():
  key=a.key+((f"-{a.start}-{a.stop}") if a.start is not None or a.stop is not None else "")
  allrows=[json.loads((folder/f"{r['file'][:-4]}.{arm}.json").read_text()) for r in rows for arm in a.arms]
  sheet(a.work/f"{key}.csv",allrows)
  groups={b:[q for q in allrows if q["arm"]==b] for b in a.arms}
  summary={b:dict(total=sum(q["score"] for q in v),max_seconds=max(q["seconds"] for q in v),max_actions=max(q["actions"] for q in v),comp=cmp(next(iter(groups.values())),v)) for b,v in groups.items()}
  (a.work/f"{key}.json").write_text(json.dumps(summary,indent=2)+"\n")
  print({k:{j:w for j,w in d.items() if j!="comp"}|{"wtl":d["comp"]["wtl"]} for k,d in summary.items()},flush=True)
 if len(cores)==1: worker(chunks[0])
 else:
  with ProcessPoolExecutor(max_workers=len(cores)) as p:list(p.map(worker,chunks))
 out()
def worker(chunk):
 for j,q in enumerate(chunk):
  task(q)
  if j%25==24:print(f"{q[3]} {j+1}/{len(chunk)}",flush=True)
def main():
 p=argparse.ArgumentParser()
 p.add_argument("action",choices=["generate","run"])
 p.add_argument("cohort",choices=["fresh","official",*PARTS])
 for k in ["assets","work","build"]:p.add_argument(f"--{k}",type=lambda x:Path(x).resolve(),required=True)
 p.add_argument("--arms",nargs="+",default=[])
 p.add_argument("--cores",default="8")
 p.add_argument("--key",default="bench")
 p.add_argument("--diagnostic",action="store_true")
 p.add_argument("--start",type=int); p.add_argument("--stop",type=int)
 a=p.parse_args()
 if a.action=="generate":generate(a)
 else:run(a)
if __name__=="__main__":main()
