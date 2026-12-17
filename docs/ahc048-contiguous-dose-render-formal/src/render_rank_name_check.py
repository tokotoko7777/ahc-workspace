#!/usr/bin/env python3
import csv,json,collections,argparse
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('arc',type=Path);a=p.parse_args()
x=json.loads((a.arc/'ranks').read_text())
with (a.arc/'scores').open() as f:
 r=csv.reader(f);next(r);score={u.casefold():list(map(int,v)) for u,*v in r}
mins=[min(a for a in vs if a>0) for vs in zip(*score.values(),strict=True)]
totals={u:sum((2*10**9*a+b)//(2*b) for a,b in zip(mins,v,strict=True) if b>0) for u,v in score.items()}
pos={u:1+sum(y>z for y in totals.values()) for u,z in totals.items()}
places={z['UserScreenName'].casefold():z['Place'] for z in x}
result={}
for cut in (150,480):
 matched=[(p0,pos[u]) for u,p0 in places.items() if p0<=cut and u in pos]
 missing=sorted(p0 for u,p0 in places.items() if p0<=cut and u not in pos)
 alternate=sorted(r for u,r in pos.items() if r<=cut and u not in places)
 result[str(cut)]=dict(matched_rows=len(matched),same_place=sum(a==b for a,b in matched),missing=missing,
                      absent_names_same_place=missing==alternate)
print(json.dumps(result,indent=2))
