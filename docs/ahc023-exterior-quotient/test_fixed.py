#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,subprocess,re,sys,tempfile
from replay import replay
f,inc,one,two,vis,dst=[Path(x).resolve() for x in sys.argv[1:]]
with dst.open("w",newline="") as out,tempfile.TemporaryDirectory() as w:
    keys="file arm area score gain accepted fixed_us frames proposals input_sha256 output_sha256".split()
    wr=csv.DictWriter(out,fieldnames=keys,lineterminator="\n");wr.writeheader()
    for j,case in enumerate(sorted(f.glob("*.txt"))):
        data=case.read_bytes()
        base=subprocess.run([inc],input=data,capture_output=True,check=True,timeout=2).stdout
        both=[]
        for name,b in ([("single",one),("paired",two)] if j%2==0 else [("paired",two),("single",one)]):
            p=subprocess.run([b],input=data+b"\n"+base,capture_output=True,check=True,timeout=20)
            val,area,early,planted=replay(data,p.stdout)
            h=Path(w)/"out";h.write_bytes(p.stdout)
            s=subprocess.run([vis,case,h],cwd=w,capture_output=True,check=True,timeout=5)
            assert s.stdout.strip()==f"Score = {val}".encode()
            d=dict(re.findall(r"(\w+)=(\d+)",p.stderr.decode()))
            assert int(d["area"])==area
            r=dict(file=case.name,arm=name,input_sha256=hashlib.sha256(data).hexdigest(),
                   output_sha256=hashlib.sha256(p.stdout).hexdigest(),score=val,**d)
            wr.writerow(r);out.flush()
            both.append(r)
        a,b=both
        assert all(a[k]==b[k] for k in ["area","score","gain","accepted","proposals","output_sha256"]),both
        print(case.name,a["score"],a["fixed_us"],b["fixed_us"],flush=True)
