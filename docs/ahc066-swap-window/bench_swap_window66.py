#!/usr/bin/env python3
"""Exact fixed-window AHC066 diagnostic. No case-specific rules or official finals."""
import argparse
from bisect import bisect_right
import csv
import hashlib
import json
from pathlib import Path
import re
import runpy
import subprocess
from typing import NamedTuple


def digest(data):
    return hashlib.sha256(data).hexdigest()


class Grid(NamedTuple):
    text: bytes
    n: int
    m: int
    T: int
    vertical: tuple
    horiz: tuple
    original: tuple
    baskets: tuple


def read_world(b):
    a=b.decode().splitlines()
    n,m,t=map(int,a[0].split())
    v,h=tuple(a[1:n+1]),tuple(a[n+1:2*n])
    c=[tuple(map(int,line.split())) for line in a[2*n:]]
    assert len(c)==m
    o=tuple(u*n+v for u,v,_,_ in c)
    d=tuple(u*n+v for _,_,u,v in c)
    assert len(set(o+d))==2*m
    return Grid(b,n,m,t,v,h,o,d)


class Snap(NamedTuple):
    xy: int
    direct: int
    held: int
    floor: tuple
    saved: str
    rec: str | None
    expanded: int


class State:
    def __init__(self,g,prior=None):
        self.w=g
        if prior is None:
            a=[-1]*(g.n*g.n)
            for i,c in enumerate(g.original):a[c]=i
            prior=Snap(0,0,-1,tuple(a),'',None,0)
        self.p,self.d,self.h,b,self.mem,self.rec,self.x=prior
        self.b=list(b)

    def snap(self):
        return Snap(self.p,self.d,self.h,tuple(self.b),self.mem,self.rec,self.x)

    def take(self,c,idx=0):
        if c=='M':
            if self.rec is None:self.rec=''
            else:self.mem,self.rec=self.rec,None
            return []
        macro=self.mem if c=='P' else c
        if self.rec is not None:self.rec+=macro
        n=self.w.n
        seen=[]
        for a in macro:
            assert self.x<self.w.T
            self.x+=1
            if a=='S':
                x,y=self.h,self.b[self.p]
                self.h,self.b[self.p]=y,x
                seen.append((idx,x,y,self.p,c))
            elif a=='R':self.d=(self.d+1)%4
            elif a=='L':self.d=(self.d-1)%4
            elif a=='F':
                y,x=divmod(self.p,n)
                if self.d==0 and x+1<n and self.w.vertical[y][x]=='0':self.p+=1
                if self.d==1 and y+1<n and self.w.horiz[y][x]=='0':self.p+=n
                if self.d==2 and x>0 and self.w.vertical[y][x-1]=='0':self.p-=1
                if self.d==3 and y>0 and self.w.horiz[y-1][x]=='0':self.p-=n
            else:assert False,a
        return seen


def cmds(o):
    q=o.decode().split()
    assert all(len(x)==1 and x in "FRLPSM" for x in q)
    return ''.join(q)


def emit(x):
    return ('\n'.join(x)+'\n').encode()


def simulate(g,word):
    assert len(word)<=g.T
    a=State(g)
    points=[a.snap()]
    event=[]
    for i,c in enumerate(word):
        event.extend(a.take(c,i));points.append(a.snap())
    f=a.snap()
    assert f.rec is None
    assert sorted([i for i in f.floor+(f.held,) if i>=0])==list(range(g.m))
    return points,event,sum(f.floor[x]==i for i,x in enumerate(g.baskets))


class Win(NamedTuple):
    lo: int
    hi: int
    ballA: int
    ballB: int
    initial: int
    terminal: int
    cells: tuple
    keys: int
    expanded: int
    macro: str


def windows(g,word,p,e):
    if len(e)!=g.m*2:return [],'not_direct',0
    order=[]
    for j in range(g.m):
        ix,hand,i,c,op=e[2*j]
        iy,ret,emp,d,oq=e[2*j+1]
        if not (hand==emp==-1 and 0<=i<g.m and i==ret and c==g.original[i] and d==g.baskets[i]):
            return [],'not_direct',0
        order.append((i,ix,iy,op,oq))
    assert len({x[0] for x in order})==g.m
    result=[]
    possible=0
    for j in range(g.m-1):
        a,pa,qa,op,oq=order[j]
        b,pb,qb,rp,rq=order[j+1]
        start=order[j-1][2]+1 if j else 0
        end=qb+1
        if op+oq+rp+rq!='SSSS':continue
        # Move the left boundary past a completed movement-only registration if it occurred
        # before both pickups. Never move it into or across a pickup.
        for k in range(start,pa):
            if word[k]=='M' and p[k+1].rec is None:
                start=k+1
        w0,w1=p[start],p[end]
        if w0.rec is not None or w1.rec is not None or 'M' in word[start:end]:continue
        if w0.saved!=w1.saved or any(k not in "FRL" for k in w0.saved):continue
        active=(g.original[a],g.original[b],g.baskets[a],g.baskets[b])
        assert pa<qa<pb<qb and start<=pa
        assert w0.held==w1.held==-1
        assert [w0.floor[i] for i in active]==[a,b,-1,-1]
        assert [w1.floor[i] for i in active]==[-1,-1,a,b]
        assert all(w0.floor[i]==w1.floor[i] for i in range(len(w0.floor)) if i not in active)
        possible+=1
        # Same documented cap for every arm; no time-based truncation in this diagnostic.
        if (end-start+1)*4*g.n*g.n*25>32_000_000:continue
        result.append(Win(start,end,a,b,w0.xy*4+w0.direct,w1.xy*4+w1.direct,active,
                          end-start,w1.expanded-w0.expanded,w0.saved))
    return result,'ok',possible


def add_probe_input(g,group):
    s=[str(len(group))]
    for q in group:
        s.append(' '.join(map(str,[q.initial,q.terminal,*q.cells,q.keys,q.expanded,q.macro or '-'])))
    return g.text.rstrip()+b'\n'+('\n'.join(s)+'\n').encode()


def key(d):
    return (d['keys'],d['expanded']) if d['keys']>=0 else (10**9,10**9)


def local_replay(g,q,old,finish,d):
    if d['keys']<0:
        assert not d['cmd'] and d['expanded']==-1
        return None
    assert 'M' not in d['cmd'] and len(d['cmd'])==d['keys']<=q.keys
    sta=State(g,old);swaps=0;temps=0
    for i,o in enumerate(d['cmd']):
        for _,hand,ground,cell,_ in sta.take(o,i):
            assert cell in q.cells and (hand in (q.ballA,q.ballB) or ground in (q.ballA,q.ballB))
            if hand>=0:
                swaps+=ground>=0
                temps+=g.baskets[hand]!=cell
    y=sta.snap()
    assert y._replace(expanded=finish.expanded)==finish  # all board positions, orientation, hand, dictionary.
    delta=y.expanded-old.expanded
    assert 0<=delta==d['expanded']<=q.expanded
    return dict(hand_to_occupied=swaps,temporary_releases=temps,executed_expanded=delta)


def plan(word,picks):
    picks=sorted(picks,key=lambda q:(q[0].hi,q[0].lo))
    m=len(picks)
    right=[q[0].hi for q in picks]
    best=[(0,[])]
    for i,(w,res) in enumerate(picks):
        k=bisect_right(right,w.lo,0,i)
        candidate=(best[k][0]+w.keys-res['keys'],best[k][1]+[i])
        best.append(candidate if candidate[0]>best[-1][0] else best[-1])
    cuts=[picks[i] for i in best[-1][1]]
    out=[];lo=0
    for w,c in cuts:
        assert lo<=w.lo
        out.append(word[lo:w.lo]);out.append(c['cmd']);lo=w.hi
    out.append(word[lo:])
    x=''.join(out)
    assert len(word)-len(x)==best[-1][0]
    return x,cuts


def analyze(g,word,r):
    p,e,complete=simulate(g,word)
    assert complete==g.m
    gr,l,possible=windows(g,word,p,e)
    f=subprocess.run([str(r)],input=add_probe_input(g,gr),capture_output=True,check=True)
    logs=[json.loads(s) for s in f.stdout.decode().splitlines()]
    assert len(logs)==len(gr) and not f.stderr
    d0=[];ds=[];stats=[]
    for i,(w,q) in enumerate(zip(gr,logs)):
        assert q['window']==i
        cert0,cert1=(local_replay(g,w,p[w.lo],p[w.hi],z) for z in q['direct'])
        certs=local_replay(g,w,p[w.lo],p[w.hi],q['swap'])
        for cert in [cert0,cert1]:
            assert cert is None or (cert['hand_to_occupied']==0 and cert['temporary_releases']==0)
        dd=min(q['direct'],key=key)
        sw=q['swap']
        assert 0<=dd['keys']<=w.keys and certs is not None and key(sw)<=key(dd)
        if dd['keys']<w.keys:d0.append((w,dd))
        # Retain the direct solution if the attainable button count is tied.
        proposal=sw if sw['keys']<dd['keys'] else dd
        if proposal['keys']<w.keys:ds.append((w,proposal))
        if sw['keys']<dd['keys']:
            assert certs['hand_to_occupied'] or certs['temporary_releases']
        z=dict(q)
        z.update(group=w._asdict(),gap_to_direct=dd['keys']-sw['keys'],use=certs)
        stats.append(z)
    new0,cut0=plan(word,d0)
    new1,cut1=plan(word,ds)
    for x in (new0,new1):
        b,_,done=simulate(g,x)
        assert done==g.m and b[-1]._replace(expanded=p[-1].expanded)==p[-1]
        assert b[-1].expanded<=p[-1].expanded<=g.T
    assert len(new1)<=len(new0)<=len(word)
    return [word,new0,new1],dict(windows=len(gr),possible=possible,status=l,local=stats,selected=[
           [(w.lo,w.hi,c['keys'],c['expanded']) for w,c in cut0],
           [(w.lo,w.hi,c['keys'],c['expanded']) for w,c in cut1]])


def toy():
    n=10; m=5
    rows=['10 5 300']+['0'*9]*10+['0'*10]*9
    rows+=['0 0 0 9','0 6 0 3','2 9 3 9','4 9 5 9','6 9 7 9']
    g=read_world(('\n'.join(rows)+'\n').encode())
    word='F'*6+'SRR'+'F'*3+'S'+'F'*3+'SRR'+'F'*9+'S'
    assert len(word)==29
    return g,word+'RFFSFS'+'FSFS'+'FSFS'


def judge(vis,inp,out,cwd,unknown):
    reply=subprocess.run([str(vis),str(inp),str(out)],cwd=cwd,text=True,capture_output=True,check=True)
    p=re.fullmatch(r'\s*Score\s*=\s*(\d+)\s*',reply.stdout)
    assert p and not reply.stderr,(reply.stdout,reply.stderr)
    assert int(p[1])==unknown
    return int(p[1])


def fresh(work,gen,excluded):
    seen=set()
    for s in excluded:
        # Plain lines identify used numbers; CSV detects the published 'seed' field.
        l=s.read_text().splitlines()
        seen.update(int(q.strip()) for q in l if q.strip().isdigit())
        if l and 'seed' in l[0].lower().split(','):
            reader=csv.DictReader(l)
            col=next(k for k in reader.fieldnames if k.lower()=='seed')
            seen.update(int(row[col]) for row in reader)
    assert seen,'require exclusions including original official seed metadata'
    seeds=[]
    i=0
    while len(seeds)<6:
        z=int.from_bytes(hashlib.sha256(f'AHC066/hand-exchange/20261217/normal/v1/{i}'.encode()).digest()[:8],'little')
        i+=1
        if z in seen:continue
        seen.add(z);seeds.append(z)
    f=work/'seeds.txt';f.write_text(''.join(f'{z}\n' for z in seeds))
    path=work/'in';path.mkdir(exist_ok=True)
    subprocess.run([str(gen),str(f),'--dir',str(path)],check=True)
    a=[]
    for i,z in enumerate(seeds):
        g=read_world((path/f'{i:04}.txt').read_bytes())
        a.append(dict(case=f'{i:04}',seed=z,n=g.n,m=g.m,T=g.T,sha256=digest(g.text)))
    (work/'manifest.json').write_text(json.dumps(a,indent=2)+'\n')


def main():
    p=argparse.ArgumentParser()
    p.add_argument('work',type=Path)
    p.add_argument('--gen', type=Path)
    p.add_argument('--exclude',type=Path,nargs='*')
    p.add_argument('--prepare-only',action='store_true')
    p.add_argument('--cases',nargs='*')
    p.add_argument('--vis',type=Path)
    p.add_argument('--probe',type=Path)
    p.add_argument('--independent',type=Path)
    p.add_argument('--baseline',nargs='*',default=[],help='label=/abs/path/to/frozen_solver')
    p.add_argument('--toy-only',action='store_true')
    a=p.parse_args()
    work=a.work.resolve()
    work.mkdir(parents=True,exist_ok=True)
    manifest=work/'manifest.json'
    if not a.toy_only and not manifest.exists():
        if a.gen is None or not a.exclude:p.error('Require official --gen and --exclude seed metadata')
        fresh(work,a.gen.resolve(),a.exclude)
    if a.prepare_only:return
    if a.probe is None or a.vis is None or a.independent is None:p.error('Both exact replay and official test required.')
    official=a.vis.resolve();probe=a.probe.resolve()
    checker=runpy.run_path(str(a.independent))['independent']
    def compare(g,inp,prefix,baseline):
        u,stats=analyze(g,baseline,probe)
        stats['results']={}
        score_seen={}
        for j,s in enumerate(['old','direct','exchange']):
            f=Path(str(prefix)+'.'+s+'.out')
            raw=emit(u[j]);f.write_bytes(raw)
            b=checker(g.text,raw)
            assert b[0]==len(u[j]) and b[2]==b[3]==g.m and b[1]<=g.T
            ds=digest(raw)
            if ds not in score_seen:score_seen[ds]=judge(official,inp,f,work,b[0])
            stats['results'][s]=dict(score=b[0],expand=b[1],sha256=ds)
        print(json.dumps(dict(case=inp.stem,base=prefix.name,input_sha=digest(g.text),n=g.n,m=g.m,T=g.T,**stats)),flush=True)
    if a.toy_only:
        g,u=toy()
        inp=work/'toy.txt';inp.write_bytes(g.text)
        compare(g,inp,work/'toy',u)
        return
    if not a.baseline:p.error('At least one protected baseline capture required')
    profiles=dict((label,Path(cmd).resolve()) for label,cmd in (x.split('=',1) for x in a.baseline))
    for q in json.loads(manifest.read_text()):
        j=q['case']
        if a.cases is not None and j not in a.cases:continue
        inp=work/'in'/f'{j}.txt'
        g=read_world(inp.read_bytes())
        assert digest(g.text)==q['sha256']
        for label,exe in profiles.items():
            assert re.fullmatch('[A-Za-z0-9_.-]+',label) and '..' not in label
            prefix=work/f'{j}.{label}'
            old=Path(str(prefix)+'.captured.out')
            if old.exists():baseline=cmds(old.read_bytes())
            else:
                r=subprocess.run([str(exe)],input=g.text,check=True,capture_output=True,timeout=4)
                old.write_bytes(r.stdout);baseline=cmds(r.stdout)
                Path(str(prefix)+'.captured.stderr').write_bytes(r.stderr)
            compare(g,inp,prefix,baseline)


if __name__=='__main__':main()
