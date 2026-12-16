from pathlib import Path
import json,sys
files=sorted(Path(sys.argv[1]).glob('[0-9]*.json')); rows=[]
for fn in files:
    z=json.loads(fn.read_text())
    g=z['states']; m=len(g); a=z['offers']; b=z['picks']['basis']
    old=set(b)
    busy={h for i in b if a[i][6]>1 and a[i][7]>1 for h in a[i][:2]}
    out=[]
    for i,(A,B,u,v,x,y,gA,gB,val) in enumerate(a):
        if A in busy or B in busy:continue
        if gB==1:A,B,gA,gB=B,A,gB,gA
        if gA!=1:continue
        out.append((A,B,val*(m+1)+(i in old)))
    rows.append((m,out))
print(len(rows))
for m,out in rows:
    print(m,m,len(out))
    for r in out:print(*r)
