#!/usr/bin/env python3
"""Offline only: lower bound from prefix sums of largest items; never a solver feature."""
import argparse,csv,json,itertools,math,random
from fractions import Fraction
from pathlib import Path
from bench import fields,exact_score
def bound(w,d):
    ws=sorted(w,reverse=True);s=sum(w);left=s;q=0;remain=d
    for v in ws[:d]:
        if v*remain<=left:break
        assert remain>=2
        q+=v*v;left-=v;remain-=1
    v=(d*(q+Fraction(left*left,remain))-s*s)*10000
    assert v>=0
    a,b=v.numerator,v.denominator*d*d
    r=math.isqrt(a//b)
    score=1+r+int(4*a>=b*(2*r+1)**2)
    t,rem=divmod(s,d)
    return max(score,exact_score([t+1]*rem+[t]*(d-rem)))
def check():
    rng=random.Random(175147);total=0;hits=0
    for n in range(2,7):
        for d in range(2,min(4,n)+1):
            for _ in range(24):
                w=[rng.randrange(1,28) for _ in range(n)]
                last=10**12
                for a in itertools.product(range(d),repeat=n):
                    if len(set(a))!=d:continue
                    s=[0]*d
                    for g,x in zip(a,w):s[g]+=x
                    last=min(last,exact_score(s))
                b=bound(w,d);assert b<=last,(w,d,b,last)
                total+=1;hits+=b==last
    return dict(brute_cases=total,exact_matching=hits)
def analyze(path,files,keys):
    out={}
    for f in files:
        row={k:{} for k in keys}
        for z in csv.DictReader(f.open()):
            if z['arm'] in row:row[z['arm']][z['file']]=z
        I=set.intersection(*map(set,row.values()));inputs=path/f.stem.removeprefix('gate-')
        c=[]
        for z in sorted(I):
            _,d,_,w=fields((inputs/(z+'.txt')).read_bytes())
            floor=bound(w,d)
            v={k:int(row[k][z]['score']) for k in keys}
            assert min(v.values())>=floor
            c.append((z,d,floor,v))
        res={}
        for name,sel in [('all',lambda d:True),('D2',lambda d:d==2),('D3_7',lambda d:3<=d<8),('D8+',lambda d:d>=8)]:
            a=[z for z in c if sel(z[1])]
            res[name]=dict(n=len(a),lower_bound=sum(z[2] for z in a),
                hit={k:sum(z[2]==z[3][k] for z in a) for k in keys},
                surplus={k:sum(z[3][k]-z[2] for z in a) for k in keys})
        out[f.stem]=res
    return out
p=argparse.ArgumentParser()
p.add_argument('--inputs',type=Path)
p.add_argument('--files',type=Path,nargs='*')
p.add_argument('--keys',nargs='+',default=['old','candidate'])
p.add_argument('--out',type=Path)
a=p.parse_args()
r={'synthetic':check()}
if a.files:r.update(analyze(a.inputs,a.files,a.keys))
s=json.dumps(r,indent=2)+'\n'
if a.out:a.out.write_text(s)
print(s,end='')
