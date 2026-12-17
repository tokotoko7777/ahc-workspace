#!/usr/bin/env python3
from pathlib import Path
from hashlib import sha256
import argparse,subprocess,json,csv
p=argparse.ArgumentParser();p.add_argument("splits",nargs="+");a=p.parse_args()
root=Path(__file__).resolve().parent.parent
seeds=root/"official/seeds.txt"
assert sha256(seeds.read_bytes()).hexdigest()=="e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618"
used=set(map(int,seeds.read_text().split()))
f=root/"history/excluded-used-seeds.txt"; used.update(map(int,f.read_text().split()))
for base in (root.parent/"ahc045_two_leaf_20261217/dev",root/"dev"):
    for f in base.glob("*/manifest.json"):
        if base==root/"dev" and f.parent.name in a.splits:continue
        used.update(int(r["seed"]) for r in json.loads(f.read_text())["rows"])
spec={
 "hold_nat":(60,[]),"hold_sparse":(14,["--M","31","--L","8","--W","1830"]),
 "hold_mid":(16,["--M","201","--L","9","--W","1580"]),"hold_many":(16,["--M","351","--L","10","--W","1810"]),
 "hold_narrow":(12,["--M","292","--L","3","--W","1720"]),
 "diag_nat":(24,[]),"diag_sparse":(12,["--M","18","--L","8","--W","1550"]),
 "diag_mid":(12,["--M","165","--L","8","--W","1500"]),"diag_many":(12,["--M","365","--L","10","--W","1750"]),
 "dev6_nat":(16,[]),"dev6_sparse":(10,["--M","37","--L","8","--W","1610"]),
 "dev6_mid":(10,["--M","172","--L","8","--W","1710"]),"dev6_many":(12,["--M","363","--L","10","--W","1590"]),
 "dev5_nat":(22,[]),"dev5_sparse":(12,["--M","23","--L","9","--W","1900"]),
 "dev5_mid":(13,["--M","195","--L","7","--W","1700"]),"dev5_many":(14,["--M","358","--L","10","--W","1650"]),
 "dev4_nat":(20,[]),"dev4_sparse":(12,["--M","39","--L","9","--W","1750"]),
 "dev4_mid":(12,["--M","189","--L","9","--W","1650"]),"dev4_many":(14,["--M","345","--L","10","--W","1900"]),
 "dev3_nat":(20,[]),"dev3_sparse":(12,["--M","34","--L","10","--W","1700"]),
 "dev3_mid":(12,["--M","206","--L","8","--W","1750"]),"dev3_many":(14,["--M","328","--L","10","--W","1600"]),
 "dev2_nat":(20,[]),"dev2_sparse":(12,["--M","25","--L","8","--W","1600"]),
 "dev2_mid":(12,["--M","188","--L","8","--W","1550"]),"dev2_many":(12,["--M","352","--L","9","--W","1850"]),
 "dev_nat":(24,[]),"dev_sparse":(14,["--M","27","--L","12","--W","1750"]),
 "dev_mid":(14,["--M","196","--L","7","--W","1950"]),"dev_many":(14,["--M","337","--L","10","--W","1450"]),
}
for split in a.splits:
    if split.startswith("hold"):
        for item in ("FREEZE.md","FROZEN_READBACK.txt","GATE.sha256"):
            assert (root/"checkpoints"/item).is_file()
    n,flags=spec[split]
    s=[int.from_bytes(sha256(f"ahc045-after-zero-query-reuse/independent-initial-structure/v1/{split}/{i}".encode()).digest()[:8],"little") for i in range(n)]
    assert len(set(s))==len(s) and not used.intersection(s)
    used.update(s)
    dest=root/"dev"/split;dest.mkdir(exist_ok=True)
    (dest/"seeds.txt").write_text("\n".join(map(str,s))+"\n")
    raw=subprocess.check_output([root/"official/gen",dest/"seeds.txt","-v","-d",dest/"in",*flags],text=True)
    (dest/"meta.csv").write_text(raw)
    rows=list(csv.DictReader(raw.splitlines()))
    assert [int(r["seed"]) for r in rows]==s
    for r in rows:r["sha256"]=sha256((dest/"in"/(r["file"]+".txt")).read_bytes()).hexdigest()
    (dest/"manifest.json").write_text(json.dumps(dict(split=split,flags=flags,rows=rows),indent=2)+"\n")
