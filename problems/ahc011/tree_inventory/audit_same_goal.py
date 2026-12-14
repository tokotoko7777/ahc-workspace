#!/usr/bin/env python3
"""Check two actual routes to a single, frozen complete goal."""
import csv,subprocess,sys
from pathlib import Path
exe,dev,out=[Path(x).resolve() for x in sys.argv[1:4]]
with out.open("w",newline="") as f:
    w=csv.writer(f)
    w.writerow(["case","N","arm","status","K","alternate_tiles","parity_compensations"])
    for p in sorted((dev/"in").glob("*.txt")):
        s=p.read_text().split()
        n,t=map(int,s[:2]);b=[int(c,16)for row in s[2:]for c in row]
        z=b.index(0);delta={"L":(0,-1),"U":(-1,0),"R":(0,1),"D":(1,0)}
        route=(dev/(p.stem+"-tree_inventory.out")).read_text().strip()
        for m in route:
            r,c=divmod(z,n);dr,dc=delta[m]
            x,y=r+dr,c+dc
            assert 0<=x<n and 0<=y<n
            j=x*n+y;b[z],b[j]=b[j],b[z];z=j
        assert z==n*n-1 and len(route)<=t
        target="\n".join("".join(format(v,"x")for v in b[i:i+n])for i in range(0,n*n,n))
        r=subprocess.run([exe],input=p.read_text().rstrip()+"\n"+target+"\n",text=True,capture_output=True,timeout=12,check=True)
        for line in r.stdout.strip().splitlines():
            arm,s,k,l,par=map(int,line.split(","))
            w.writerow((p.stem,n,arm,s,k,l,par))

