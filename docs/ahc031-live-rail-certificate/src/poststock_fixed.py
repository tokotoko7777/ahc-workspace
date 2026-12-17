#!/usr/bin/env python3
"""Phase diagnostic on the same captured completed old solves; no wall-clock gate."""
import csv,hashlib,subprocess,sys,re
from pathlib import Path

root=Path(sys.argv[1]).resolve()
prior=Path(sys.argv[2]).resolve()
sys.path.insert(0,str(prior/"src"))
from benchmark import replay
data={ (x["group"],x["id"]):x for x in csv.DictReader((root/"run"/"pilot-output"/"stats.csv").open())
      if x["arm"]=="0" and x["validation"]=="official+independent"}
assert len(data)==14
out=root/"run"/"poststock-fixed"
out.mkdir(exist_ok=False)
table=[]
for (group,i),x in data.items():
    src=root/"run"/"cases"/group/"in"/(i+".txt")
    old=root/"run"/"pilot-output"/(group+"-"+i+".0")
    H=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
    assert H(old)==x["output_sha"] and H(src)==x["sha"]
    new=out/(group+"-"+i+".out")
    r=subprocess.check_output([prior/"build"/"fixed-rail-envelope-diag",src,old,new],text=True)
    fields="initial score avail scanned masks lower_area excluded certified undecided fits changed cpu_us".split()
    got=dict(zip(fields,map(int,r.strip().split(",")),strict=True))
    d=replay(src.read_bytes(),new.read_bytes())
    judge=subprocess.run([prior/"build"/"vis",src,new],cwd=out,check=True,capture_output=True)
    m=re.search(rb"Score = (\d+)",judge.stdout+judge.stderr)
    assert m and int(m[1])==d["score"]==got["score"]<=got["initial"]==int(x["score"])
    table.append(dict(group=group,case=i,seed=x["seed"],eligible=x["eligible"],
        old_wall_ns=x["wall_ns"],filename=new.name,initial_area=x["area"],out_area=d["area"],**got,sha=H(new)))
writer=csv.DictWriter(sys.stdout,fieldnames=list(table[0]),lineterminator="\n")
writer.writeheader();writer.writerows(table)
