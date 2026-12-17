#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,subprocess,sys,io
root=Path(sys.argv[1]).resolve()
gen=Path(sys.argv[2]).resolve()
H=lambda b:hashlib.sha256(b).hexdigest()
key="AHC072/20261217/initial-two-tributaries/fixed-v1"
out=[]
for kind,n,args in (("ordinary",5,()),("dense",6,("--fix-n","20","--fix-k","12","--fix-rho","0.54","--fix-beta","0.28"))):
    d=root/kind
    d.mkdir(parents=True,exist_ok=False)
    seeds=[int.from_bytes(hashlib.sha256(f"{key}/{kind}/{i}".encode()).digest()[:8],"big")for i in range(n)]
    f=d/"seeds.txt";f.write_text("".join(f"{x}\n"for x in seeds))
    x=subprocess.check_output([gen,f,"--verbose",*args],cwd=d,text=True,stderr=subprocess.DEVNULL)
    for j,r in enumerate(csv.DictReader(io.StringIO(x))):
        assert int(r["seed"])==seeds[j]
        file=d/"in"/(r["file"]+".txt")
        data=file.read_bytes()
        assert data.split()[:2]==[r["N"].encode(),r["K"].encode()]
        out.append(dict(kind=kind,**r,sha=H(data)))
assert len(out)==11 and len({r["seed"]for r in out})==11
writer=csv.DictWriter(sys.stdout,fieldnames=list(out[0]),lineterminator="\n")
writer.writeheader();writer.writerows(out)
