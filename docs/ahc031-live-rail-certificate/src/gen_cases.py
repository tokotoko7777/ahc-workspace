#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,subprocess,sys
root=Path(sys.argv[1]).resolve()
gen=Path(sys.argv[2]).resolve()
groups=(("normal",6,()),("tight",3,("--D","32","--N","45","--E","3200")),
        ("dense",3,("--D","23","--N","32","--E","10000")),
        ("saturated",2,("--D","31","--N","45","--E","1200")))
key="AHC031/live-certificate-four-arms/20261217"
rows=[]
for group,n,flags in groups:
    where=root/group
    where.mkdir(parents=True,exist_ok=False)
    seeds=[int.from_bytes(hashlib.sha256(f"{key}/{group}/{i}".encode()).digest()[:8],"little")for i in range(n)]
    assert len(set(seeds))==n
    seed_file=where/"seeds.txt"
    seed_file.write_text("".join(f"{s}\n"for s in seeds))
    raw=subprocess.check_output([gen,seed_file,"--verbose",*flags],cwd=where,text=True)
    for i,r in enumerate(csv.DictReader(raw.splitlines())):
        name=where/"in"/(r["file"]+".txt")
        data=name.read_bytes()
        w,d,n,*want=map(int,data.split());assert w==1000 and len(want)==d*n
        assert int(r["seed"])==seeds[i]
        slack=w*w-max(sum(want[i*n:(i+1)*n])for i in range(d))
        rows.append(dict(group=group,id=r["file"],seed=r["seed"],D=d,N=n,E=r["E"],slack=slack,
                         eligible=int(31*n<slack<=20000),size=len(data),sha=hashlib.sha256(data).hexdigest()))
assert len(rows)==14 and len({r["seed"]for r in rows})==14
writer=csv.DictWriter(sys.stdout,fieldnames=list(rows[0]),lineterminator="\n")
writer.writeheader();writer.writerows(rows)
