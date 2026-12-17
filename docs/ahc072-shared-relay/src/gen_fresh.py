#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,subprocess,sys,io
root=Path(sys.argv[1]).resolve()
gen=Path(sys.argv[2]).resolve()
W=lambda b:hashlib.sha256(b).hexdigest()
prefix="AHC072/20261217/shared-static-relay/fixed-v1"
rows=[]
for kind,n,opts in (("ordinary",6,()),("long",4,("--fix-n","20","--fix-k","12","--fix-rho","0.55","--fix-beta","0.30"))):
    work=root/kind
    work.mkdir(parents=True,exist_ok=False)
    seeds=[int.from_bytes(hashlib.sha256(f"{prefix}/{kind}/{i}".encode()).digest()[:8],"big")for i in range(n)]
    seedpath=work/"seeds.txt";seedpath.write_text("".join(f"{s}\n"for s in seeds))
    lines=subprocess.check_output([gen,seedpath,"--verbose",*opts],cwd=work,text=True,stderr=subprocess.DEVNULL)
    for i,q in enumerate(csv.DictReader(io.StringIO(lines))):
        assert int(q["seed"])==seeds[i]
        data=(work/"in"/(q["file"]+".txt")).read_bytes()
        assert data.split()[:2]==[q["N"].encode(),q["K"].encode()]
        rows.append(dict(kind=kind,**q,sha=W(data)))
assert len(rows)==10 and len({q["seed"]for q in rows})==10
w=csv.DictWriter(sys.stdout,fieldnames=list(rows[0]),lineterminator="\n")
w.writeheader();w.writerows(rows)
