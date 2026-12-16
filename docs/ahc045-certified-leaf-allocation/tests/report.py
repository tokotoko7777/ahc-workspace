"""Compact table and adverse-case split, with per-case results still in the input CSV."""
import csv,collections,json,sys
from pathlib import Path
files=[Path(f) for f in sys.argv[1:]]
out={}
for file in files:
    rows=list(csv.DictReader(file.open()))
    cases=collections.defaultdict(dict)
    for r in rows:cases[r['file']][r['arm']]=r
    arms=sorted(set(r['arm'] for r in rows))
    data=[v for v in cases.values() if len(v)==len(arms)]
    def cmp(aa,bb,subset):
        comp=[(int(v[aa]['score']),int(v[bb]['score']),v[aa]['file'],v[aa]['seed']) for v in subset]
        if not comp:return {'count':0}
        a=sum(x for x,_,_,_ in comp);b=sum(y for _,y,_,_ in comp)
        d=[(x-y,(x-y)/y,i,s) for x,y,i,s in comp]
        return dict(count=len(comp),current=a,reference=b,delta=a-b,percent=(a-b)*100/b,
          wins=sum(x[0]<0 for x in d),ties=sum(x[0]==0 for x in d),losses=sum(x[0]>0 for x in d),
          trim=a-b-min(x[0] for x in d),worst=max((x[1],x[0],x[2],x[3]) for x in d),
          query=sum(int(v[aa]['queries']) for v in subset),
          wall=max(float(v[aa]['wall']) for v in subset),
          late_gain=sum(int(v[aa].get('late_gain',0)) for v in subset),
          late_applied=sum(int(v[aa].get('late_actions',0)) for v in subset),
          late_larger=sum(int(v[aa].get('late_larger',0)) for v in subset))
    out[file.stem]={'cases':len(data),'arms':{}}
    for a in arms:
        comp={b:cmp(a,b,data) for b in arms if b!=a}
        comp['by_M']={f'{low}-{high}':cmp(a,'old',[x for x in data if low<=int(x[a]['m'])<=high])
          for low,high in ((1,100),(101,250),(251,400)) if 'old' in arms}
        out[file.stem]['arms'][a]=comp
print(json.dumps(out,indent=2))
