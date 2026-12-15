#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,subprocess
sizes={"dev":12,"held":32,"check":10,"reserve":40,"kernel":6}
def mint():
    p=argparse.ArgumentParser()
    for k in ("gen","system","dest"):p.add_argument(k,type=lambda x:Path(x).resolve())
    a=p.parse_args()
    basis={int(x) for x in a.system.read_text().split()}
    assert len(basis)==2000
    for f in (Path(__file__).parent/"excluded").glob("*.txt"):
        basis.update(map(int,f.read_text().split()))
    ledger=[]
    for group,n in sizes.items():
        dest=a.dest/group;dest.mkdir(exist_ok=True,parents=True)
        seeds=[]
        for i in range(n):
            seed=int.from_bytes(hashlib.sha256(f"dot-ahc023-exterior-quotient-r3/{group}/{i}".encode()).digest()[:8],"big")
            assert seed not in basis;basis.add(seed);seeds.append(seed)
        f=dest/"seeds.txt"
        f.write_text("".join(f"{z}\n" for z in seeds))
        subprocess.run([a.gen,f],cwd=dest,check=True,timeout=120)
        for i,s in enumerate(seeds):
            inp=(dest/"in"/f"{i:04}.txt").read_bytes()
            ledger.append([group,i,s,hashlib.sha256(inp).hexdigest()])
    with (a.dest/"cases.csv").open("w",newline="") as f:
        w=csv.writer(f,lineterminator="\n");w.writerow(["split","index","seed","input_sha256"]);w.writerows(ledger)
if __name__=="__main__":mint()
