#!/usr/bin/env python3
"""Plan/render a frozen H=1000 AHC048 q19 tape. No candidate generation or timing."""
import argparse
import hashlib
import json
import math
from pathlib import Path
from fractions import Fraction

import reusable_wells48 as oracle
from matched_pool48 import Req, plan, predicted, min_pool_for_budget, geometry_one

def sha(x):return hashlib.sha256(x).hexdigest()

def parse_color(s):
    head,_,tail=s.partition('.')
    assert head.isdigit() and len(tail)<=5 and (not tail or tail.isdigit())
    p=int(head)*100000+int(tail.ljust(5,'0'))
    assert 0<=p<=100000
    return p

def read_case(raw,tape):
    n,k,h,T,D=map(int,raw.splitlines()[0].split())
    assert n==20 and 6<=k<=20 and h==1000 and 6000<T<=64000 and 10<=D<=10000
    lines=tape.decode().splitlines()
    q,*meta=map(int,lines[0].split())
    assert q==19 and meta==[k,h,T,D] and len(lines)==h+1
    seq=[]
    for li in lines[1:]:
        kind,*tok=li.split()
        d=list(map(int,tok))
        if kind=='P':
            assert len(d)==1 and 0<=d[0]<k
            seq.append(Req.raw(d[0]))
        else:
            assert kind=='M' and len(d)==k and sum(d)==q and min(d)>=0
            assert 2<=sum(x>0 for x in d)<=3
            seq.append(Req(-1,tuple(d)))
    colors=[tuple(map(parse_color,s.split())) for s in raw.decode().splitlines()[1:]]
    assert len(colors)==k+h and all(len(s)==3 for s in colors)
    return n,k,h,T,D,q,seq,colors[:k],colors[k:]

def integer_paints(seq,q,k):
    return [r.mixed if r.pure<0 else tuple(q if c==r.pure else 0 for c in range(k)) for r in seq]

def dot(a,b):return sum(x*y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))

def line_sq(target,a,b):
    d=sub(target,a);u=sub(b,a);a0=dot(u,u);t=dot(d,u)
    if t<=0:return Fraction(dot(d,d))
    if t>=a0:return Fraction(dot(sub(target,b),sub(target,b)))
    return dot(d,d)-Fraction(t*t,a0)

def projection_sq(target,chosen):
    a=chosen[0];d=sub(target,a)
    if len(chosen)==1:return Fraction(dot(d,d))
    b=chosen[1]
    if len(chosen)==2:return line_sq(target,a,b)
    c=chosen[2];u=sub(b,a);v=sub(c,a)
    uu,vv,uv=dot(u,u),dot(v,v),dot(u,v)
    du,dv=dot(d,u),dot(d,v)
    det=uu*vv-uv*uv
    if det>0:
        x,y=vv*du-uv*dv,uu*dv-uv*du
        if min(x,y)>=0 and x+y<=det:return dot(d,d)-Fraction(x*du+y*dv,det)
    return min(line_sq(target,a,b),line_sq(target,a,c),line_sq(target,b,c))

def opportunity(q,colors,targets,V,V0,D):
    # Error and headroom over the SAME supports, in units of 10^4*E.
    n0=d0=cont0=cont1=count=0
    mul=10**7
    for col,desired in zip(V,targets):
        ds=sum((sum(w*colors[c][i] for c,w in enumerate(col))-q*desired[i])**2
               for i in range(3))
        s=projection_sq(desired,[colors[c] for c,w in enumerate(col) if w])
        assert 0<=s<=Fraction(ds,q*q)
        x=ds*mul*mul
        l=math.isqrt(x);u=l+int(x!=l*l)
        n0+=l;d0+=u;count+=x!=l*l
        x=s.numerator*mul*mul*q*q;y=s.denominator
        l=math.isqrt(x//y);u=l+int(l*l*y!=x)
        cont0+=l;cont1+=u
    D0=10*q*mul
    points_lo=(2*n0+D0)//(2*D0)
    points_hi=points_lo if not count else (2*d0+D0-1)//(2*D0)
    upper_num=max(0,d0-cont0)
    lower_num=max(0,n0-cont1)
    fee=[1+D*V0+points_lo,1+D*V0+points_hi]
    # One-extra-gram budget gate; use conservative headroom LOWER
    # bound to avoid granting a gate at a rounding/geometry numerical tie.
    open_gate=(lower_num-D*D0 >= ((fee[1]+49)//50)*D0)
    return dict(q19_abs_interval=fee,err_cost_interval=[n0,d0,D0],
                support_headroom_interval=[lower_num,upper_num,D0],
                one_extra_gram_headroom_gate=open_gate)

def make(s,k,kind,B):
    if kind=='ded-min':
        return [i for i,z in enumerate(s['cap_by_color']) for _ in range(z)]
    if kind=='pool-equal':return [None]*s['Dmin']
    if kind=='pool-minT':return [None]*B if B is not None else None
    raise AssertionError(kind)

def render(n,q,tape,s,owners,g,paths):
    paths=paths[:len(owners)]
    walls_v=[[1]*(n-1) for _ in range(n)]
    walls_h=[[1]*n for _ in range(n-1)]
    def clear(a,b):
        (i,j),(y,x)=a,b
        assert abs(i-y)+abs(j-x)==1
        if i==y:walls_v[i][min(j,x)]=0
        else:walls_h[min(i,y)][j]=0
    for a,b in zip(g,g[1:]):clear(a,b)
    for row in paths:
        for a,b in zip(row,row[1:]):clear(a,b)
    cmd=[]
    state={};virgin=[True]*len(paths);side=[0]*len(paths)
    for r,d in zip(tape,s['starts']):
        if r.pure>=0:
            cmd.extend(((1,*g[0],r.pure),(2,*g[0])));continue
        pend={};busy=set(state.values())
        for c in d['new']:
            loc=min((i for i,a in enumerate(owners) if a in (None,c) and i not in busy),
                    key=lambda i:(not virgin[i],i))
            x=paths[loc][0]
            if not virgin[loc]:
                assert side[loc]==q
                cmd.append((4,*g[x[0]],*x))
            cmd.append((1,*x,c))
            side[loc]=0;virgin[loc]=False;busy.add(loc);pend[c]=loc
        assert len(busy)==d['peak']
        for c,w in enumerate(r.mixed):
            while w:
                if c not in state:state[c]=pend.pop(c)
                loc=state[c];row=paths[loc];s0=side[loc]
                use=min(w,q-s0);assert use>0
                after=s0+use
                if after<q:cmd.append((4,*row[after-1],*row[after]))
                cmd.append((4,*(row[s0-1] if s0 else g[row[0][0]]),*row[s0]))
                side[loc]=after
                if after==q:del state[c]
                w-=use
        assert not pend and len(state)==d['ongoing']
        cmd.append((2,*g[0]))
    out=[*walls_v,*walls_h,*cmd]
    opened={oracle.edge(a,b) for a,b in zip(g,g[1:])}
    for row in paths:opened.update(oracle.edge(a,b) for a,b in zip(row,row[1:]))
    return '\n'.join(' '.join(map(str,w)) for w in out)+'\n',cmd,opened

def run(raw,tape,odir,compare_exact,keep_steps):
    n,k,h,T,D,q,seq,colors,targets=read_case(raw,tape)
    s=plan(q,k,seq)
    goal=integer_paints(seq,q,k)
    g,path=geometry_one(n,q)
    poolneed=min_pool_for_budget(h,s,T)
    assert s['V']==h+s['rem_units']//q
    meta=dict(input_sha256=sha(raw),tape_sha256=sha(tape),K=k,T=T,H=h,q=q,D=D,
              **{j:v for j,v in s.items() if j!='starts'},pool_for_T=poolneed,
              geom_cap=len(path),O_at_P=predicted(q,h,s,[None]*s['peak'])['O'])
    meta['geom24_headroom_screen']=poolneed is not None and poolneed<=15<s['Dmin']
    meta['geom38_exact_scaled_tape_witness']=poolneed is not None and poolneed<=10
    if keep_steps:meta['steps']=s['starts']
    meta.update(opportunity(q,colors,targets,goal,s['V']-h,D))
    rows={}
    for kind in ('ded-min','pool-equal','pool-minT'):
        a=make(s,k,kind,poolneed)
        if a is None:
            rows[kind]=dict(reason='T',reserved_slots=None);continue
        rr=predicted(q,h,s,a)
        row=dict(reserved_slots=len(a),area=n+q*len(a),**rr)
        rows[kind]=row
        assert rr['O']<=10038
        if len(a)>len(path):
            row['reason']='capacity';continue
        if rr['O']>T:
            row['reason']='T';continue
        text,cmd,opening=render(n,q,seq,s,a,g,path)
        assert len(cmd)==rr['O']
        assert sum(c[0]==1 for c in cmd)==s['V'] and sum(c[0]==2 for c in cmd)==h
        row.update(reason='planned',output_sha256=sha(text.encode()))
        if compare_exact:
            # Public-board exact checker from the preceding fixed study.
            # Explicitly generalized constants; estimate runtime separately.
            oracle.N=n;oracle.K=k
            r=oracle.ExactReplay(q,opening)
            for c in cmd:r.apply(c)
            assert r.delivered==goal and r.v==s['V']
            assert r.removed==0 and sum(sum(p) for p in r.paint)==s['rem_units']
            row['integer_replay']=True
        if odir is not None:(odir/f'{kind}.out').write_text(text)
    d=rows['ded-min'];eq=rows['pool-equal'];p=rows['pool-minT']
    assert d['reason']==eq['reason'] and d.get('O')==eq.get('O')
    assert not(d['reason']=='planned' and p['reason']!='planned')
    meta['arms']=rows
    return meta

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('input',type=Path)
    p.add_argument('tape',type=Path)
    p.add_argument('--outdir',type=Path)
    p.add_argument('--exact-replay',action='store_true')
    p.add_argument('--keep-steps',action='store_true')
    a=p.parse_args()
    if a.outdir is not None:a.outdir.mkdir(parents=True,exist_ok=False)
    print(json.dumps(run(a.input.read_bytes(),a.tape.read_bytes(),a.outdir,a.exact_replay,a.keep_steps),indent=2,ensure_ascii=False))
if __name__=='__main__':main()
