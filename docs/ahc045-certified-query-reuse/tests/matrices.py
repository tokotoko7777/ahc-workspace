import json,sys
from pathlib import Path
out=[]
for p in sorted(Path(sys.argv[1]).glob('[0-9]*.json')):
    t=json.loads(p.read_text());r=t['record']
    if len(r['qmeta'])!=4:continue
    a=[];b=set();paid=0;known=set()
    for f in t['trace']:
        text,*x=f.split()
        if text=='D2GROUP':known.add(int(x[0]))
        elif text=='LATEACTION':paid+=int(x[4])>2
        elif text=='D2OFFER':
            i,j,*_=map(int,x[:5]);a.append((i,j,max(1,round(1024*float(x[-1])))));b.add(j)
    if not a:continue
    _,_,ending,used=r['qmeta'];cap=ending-used+paid
    assert 0<=cap<=56
    a.sort(key=lambda p:(-p[2],p[0],p[1]))
    out.append((r['m'],cap,b,known,a))
print(len(out))
for m,cap,b,k,a in out:
    print(m,cap,len(a),len(k))
    for x in sorted(k):print(x,end=' ')
    print()
    for x in a:print(*x)
