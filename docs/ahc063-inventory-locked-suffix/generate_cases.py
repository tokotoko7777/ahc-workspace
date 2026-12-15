#!/usr/bin/env python3
"""Use official generator, choose strata from input header only, not outcomes."""
import argparse,csv,subprocess,tempfile
from pathlib import Path
a=argparse.ArgumentParser()
a.add_argument("gen",type=Path);a.add_argument("out",type=Path);a.add_argument("start",type=int)
a.add_argument("groups",nargs=3,type=int)
r=a.parse_args();out=r.out.resolve();gen=r.gen.resolve();out.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory() as dd:
 d=Path(dd);p=d/"seeds";p.write_text("".join(f"{s}\n" for s in range(r.start,r.start+240)))
 b=subprocess.run([gen,p,"-v","-d",d/"in"],capture_output=True,text=True,check=True).stdout
 count=[0,0,0];groups=r.groups
 outrows=[]
 for row in csv.DictReader(b.splitlines()):
  n,m,c=[int(row[k]) for k in ("N","M","C")]
  q=0 if 5*m<2*n*n else 1 if 5*m<3*n*n else 2
  if count[q]>=groups[q]:continue
  path=d/"in"/(row["file"]+".txt")
  dest=out/f"{len(outrows):04d}.txt";dest.write_bytes(path.read_bytes())
  outrows.append({**row,"file":dest.stem});count[q]+=1
 assert count==groups,(count,groups)
 with (out/"meta.csv").open("w") as f:
  q=csv.DictWriter(f,fieldnames=['file','seed','N','M','C'],lineterminator="\n");q.writeheader();q.writerows(outrows)

