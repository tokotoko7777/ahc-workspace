#!/usr/bin/env python3
"""Official generator only; predetermined disjoint hash streams."""
from pathlib import Path
from hashlib import sha256
import argparse,subprocess,json,csv
p=argparse.ArgumentParser();p.add_argument("splits",nargs="+");a=p.parse_args()
root=Path(__file__).resolve().parent.parent
seeds=root/"official/seeds.txt"
assert sha256(seeds.read_bytes()).hexdigest()=="e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618"
used=set(map(int,seeds.read_text().split()))
f=root/"history/excluded-used-seeds.txt";used.update(map(int,f.read_text().split()))
for f in (root/"dev").glob("*/manifest.json"):
    if f.parent.name in a.splits:continue
    used.update(int(r["seed"]) for r in json.loads(f.read_text())["rows"])
spec=json.loads((root/"dev/spec.json").read_text())
for split in a.splits:
    if split.startswith("hold"):
        subprocess.run(["sha256sum","-c","checkpoints/frozen.sha256"],cwd=root,check=True)
    n,*params=spec[split]
    flags=[item for k,v in zip(["M","L","W"],params) if v for item in ("--"+k,str(v))]
    s=[int.from_bytes(sha256(f"ahc045-ordinal-query-flow-20261217-fresh/v1/{split}/{i}".encode()).digest()[:8],"little") for i in range(n)]
    assert len(set(s))==len(s) and not used.intersection(s)
    used.update(s)
    dest=root/"dev"/split;dest.mkdir(exist_ok=True)
    (dest/"seeds.txt").write_text("\n".join(map(str,s))+"\n")
    raw=subprocess.check_output([root/"official/gen",dest/"seeds.txt","-v","-d",dest/"in",*flags],text=True)
    (dest/"meta.csv").write_text(raw)
    rows=list(csv.DictReader(raw.splitlines()))
    assert [int(r["seed"]) for r in rows]==s
    for r in rows:
        data=(dest/"in"/(r["file"]+".txt")).read_bytes()
        r["sha256"]=sha256(data).hexdigest()
        first,second,_=data.split(b'\n',2)
        n,m,q,l,w=map(int,first.split())
        r['cover']=sum(z for z in map(int,second.split()) if 2<=z<=l)
    (dest/"manifest.json").write_text(json.dumps(dict(split=split,flags=flags,rows=rows),indent=2)+"\n")
    print(split,len(s),sum(r['cover']*2>=800 for r in rows),'eligible')
