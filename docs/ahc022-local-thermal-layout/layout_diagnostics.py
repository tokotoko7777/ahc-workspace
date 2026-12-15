"""Post-freeze geometry only: public exits and emitted thermal fields."""
import csv,json,sys,math
from functools import lru_cache
from pathlib import Path
from collections import defaultdict
from statistics import median
from bench import official
tool,cohort,base,candidate,out=map(lambda s:Path(s).resolve(),sys.argv[1:])
def masks(s):
    left=11 if s<=45 else 17 if s<=220 else 23
    d=[]
    for h in range(4):
        for y in range(-h,h+1):
            x=h-abs(y);d.append((y,x))
            if x:d.append((y,-x))
    return d[:left]
@lru_cache(None)
def mass(s,t):
    q=[];d=s*math.sqrt(2)
    for z in range(1001):
        a=(z-.5-t)/d;b=(z+.5-t)/d
        v=.5*math.erfc(-b) if z==0 else .5*math.erfc(a) if z==1000 else (.5*(math.erfc(a)-math.erfc(b)) if a>=0 else .5*(math.erfc(-b)-math.erfc(-a)))
        q.append(math.sqrt(max(v,1e-280)))
    return q
@lru_cache(None)
def dis(s,a,b):
    if a==b:return 0.
    return -math.log(min(1.,sum(x*y for x,y in zip(mass(s,a),mass(s,b)))))
def cls(l,a,b):
    d=sum(min(abs(x-y),l-abs(x-y)) for x,y in zip(a,b))
    return 'adjacent' if d==1 else 'two_or_three' if d<=3 else 'far'
def summarize(v):
    q=sorted(u/a for a,u,b,vv in v)
    return dict(count=len(q),old_median=median(a for a,u,b,vv in v),new_median=median(u for a,u,b,vv in v),
                ratio_median=median(q),ratio_p05=q[len(q)//20],best_ratio_median=median(vv/b for a,u,b,vv in v if b>0))
groups=defaultdict(list);by=[]
for row in csv.DictReader((cohort/'meta.csv').open()):
    inp=(cohort/'in'/(row['file']+'.txt')).read_bytes();lines=inp.splitlines()
    l,n,s=list(map(int,lines[0].split()))
    pts=[tuple(map(int,line.split())) for line in lines[1:n+1]]
    shift=masks(s); dd=defaultdict(list)
    grids=[]
    for bin in (base,candidate):
        o,d,*_=official(tool,bin,inp)
        g=[list(map(int,z.split())) for z in [z for z in o.splitlines() if not z.startswith(b'#')][:l]]
        grids.append(g)
    words=[[[g[(y+a)%l][(x+b)%l] for a,b in shift] for y,x in pts] for g in grids]
    for i in range(n):
      for j in range(i):
        s0=[]
        for w in words:
          v=[dis(s,*sorted((a,b)))*11/(10+abs(y)+abs(x)) for a,b,(y,x) in zip(w[i],w[j],shift)]
          s0.append((sum(v),max(v)))
        (a,b),(u,v)=s0
        if a>0:
            k=cls(l,pts[i],pts[j]);groups[k].append((a,u,b,v));dd[k].append((a,u,b,v))
    by.append({**row,'groups':{k:summarize(q) for k,q in dd.items()}})
out.parent.mkdir(parents=True,exist_ok=True)
d=dict(cases=len(by),groups={k:summarize(v) for k,v in groups.items()},casewise=by)
out.write_text(json.dumps(d,indent=2)+'\n')
print(json.dumps(d['groups'],indent=2))
