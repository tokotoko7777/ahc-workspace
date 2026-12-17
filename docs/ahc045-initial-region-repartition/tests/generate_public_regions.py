"""Bench tapes of public estimated distances only; never read private coordinates."""
from pathlib import Path
import itertools,math,json,random
p=Path(__file__).resolve().parent.parent
rng=random.Random(1319021)
def run():
    for split in ('diag_nat','diag_mid','diag_many'):
        d=p/'results'/split
        meta=json.loads((p/'dev'/split/'manifest.json').read_text())["rows"]
        for r in meta:
            f=p/'dev'/split/'in'/(r['file']+'.txt')
            # Read only the public header, sizes, and boxes.
            with f.open() as s:
                n,m,*_=map(int,s.readline().split())
                sizes=list(map(int,s.readline().split()))
                box=[list(map(int,s.readline().split())) for _ in range(n)]
            cy=[((a+b)//2,(c+d)//2) for a,b,c,d in box]
            T=(d/(r["file"]+'.out')).read_text().splitlines();at=T.index('!')+1
            groups=[]
            for K in sizes:
                groups.append(list(map(int,T[at].split())));at+=K
            def near(a,b):
                return min((cy[i][0]-cy[j][0])**2+(cy[i][1]-cy[j][1])**2 for i in a for j in b)
            avail=[z for z in range(m) if sizes[z]<=7]
            if len(avail)<3:continue
            for a in rng.sample(avail,min(8,len(avail))):
                order=sorted((b for b in avail if a!=b),key=lambda b:near(groups[a],groups[b]))
                sel=[a];n0=sizes[a]
                for b in order:
                    if n0+sizes[b]>12:continue
                    sel.append(b);n0+=sizes[b]
                    if len(sel)==3:break
                if len(sel)!=3 or n0<6:continue
                nodes=list(itertools.chain(*(groups[q] for q in sel)))
                from math import hypot
                def w(i,j):
                    a,b,c,d=box[i];e,f,g,h=box[j]
                    x,y=cy[i][0]-cy[j][0],cy[i][1]-cy[j][1]
                    sx=math.sqrt(((b-a)**2+(f-e)**2)/6)
                    sy=math.sqrt(((d-c)**2+(h-g)**2)/6)
                    return int((hypot(x-sx,y)+hypot(x+sx,y)+hypot(x,y-sy)+hypot(x,y+sy))*.25)
                print(n0,len(sel),*(sizes[q] for q in sel),*(w(i,j) if i!=j else 0 for i in nodes for j in nodes))
run()
