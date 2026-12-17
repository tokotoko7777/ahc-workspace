#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,subprocess,sys
out=Path(sys.argv[1]).resolve()
gen=Path(sys.argv[2]).resolve()
out.mkdir(parents=True,exist_ok=False)
origin="AHC023/local-three-site-calendar/20261217/fixed-v1"
seed=[int.from_bytes(hashlib.sha256(f"{origin}/{i}".encode()).digest()[:8],"big")&~3|i%4 for i in range(8)]
assert len(set(seed))==8
f=out/"seeds.txt";f.write_text("".join(f"{x}\n" for x in seed))
subprocess.run([gen,f],cwd=out,check=True,capture_output=True)
w=csv.writer(sys.stdout,lineterminator="\n")
w.writerow(["case","seed","d","T","H","W","root","K","total_supply","sha"])
for i,s in enumerate(seed):
    k=f"{i:04}"
    data=(out/"in"/(k+".txt")).read_bytes()
    x=data.split();t,h,w0,r=map(int,x[:4]);q=4+h-1+h
    stock=list(map(int,x[q+1:]))
    assert (t,h,w0)==(100,20,20) and len(stock)==2*int(x[q])
    w.writerow([k,s,s%4+1,t,h,w0,r,x[q].decode(),sum(d-a+1 for a,d in zip(stock[::2],stock[1::2],strict=True)),
                hashlib.sha256(data).hexdigest()])
