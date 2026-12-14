"""Official raw-cost invocation and independent cell intervals/flood fill."""
import csv
import hashlib
from pathlib import Path
import re
import subprocess
import time
from collections import deque

METRICS=("cost","commands","broken","mass","overshoot","abandoned_power",
         "probes","probe_cost","unwatered_probe_cost")
COSTS=(1,2,4,8,16,32,64,128)


def rows(path):
    with Path(path).open() as f:
        return list(csv.DictReader(f))


def load_case(casedir,row):
    raw=(casedir/row["case"]).read_bytes()
    assert hashlib.sha256(raw).hexdigest()==row["sha256"]
    return raw


def official(tester,solver,raw):
    start=time.perf_counter()
    cp=subprocess.run(["timeout","--kill-after=0.2","5",tester,solver],input=raw,capture_output=True,check=True)
    elapsed=time.perf_counter()-start
    m=re.fullmatch(rb"Total Cost = (\d+)\s*",cp.stderr)
    assert elapsed<5.0 and m,(elapsed,cp.stderr)
    return cp.stdout,int(m[1]),elapsed


def tdiv(x,y):
    return -(abs(x)//y) if x<0 else x//y


class Ledger:
    def __init__(self,raw,collect=False):
        data=list(map(int,raw.split()))
        self.n,self.w,self.k,self.c=data[:4]
        n=self.n
        self.h=data[4:4+n*n]
        xy=data[4+n*n:]
        self.term=[y*n+x for y,x in zip(xy[::2],xy[1::2],strict=True)]
        assert n==200 and len(self.h)==n*n and len(self.term)==self.w+self.k
        self.sources=set(self.term[:self.w])
        self.houses=set(self.term[self.w:])
        self.paid=[0]*(n*n)
        self.bracket={}
        self.wet=set()
        self.probes={}
        self.cost=self.commands=self.mass=self.overshoot=0
        self.done=False
        self.collect=collect
        self.episodes={}
        self.pending_probe=None
        self.pending_feature=None

    def near(self,p,len_,d):
        y,x=divmod(p,self.n)
        dy,dx=((-1,0),(1,0),(0,-1),(0,1))[d]
        y+=len_*dy
        x+=len_*dx
        return y*self.n+x if 0<=y<self.n and 0<=x<self.n else -1

    def adjacent(self,p):
        for d in range(4):
            q=self.near(p,1,d)
            if q!=-1: yield q

    def feature(self,p):
        msum=wsum=tilt=cnt=two=0
        for d in range(4):
            q=self.near(p,1,d)
            if q not in self.bracket: continue
            lo,hi=self.bracket[q]
            m=(lo+hi)//2
            width=hi-lo+1
            cnt+=1
            msum+=m
            wsum+=width
            r=self.near(p,2,d)
            if r not in self.bracket: continue
            two+=1
            l2,h2=self.bracket[r]
            m2=(l2+h2)//2
            shrink=max(6,m//12)
            blur=(width+h2-l2+1)//2
            corr=tdiv((m-m2)*3*shrink,4*shrink+3*blur)
            cap=m//2+12
            tilt+=max(-cap,min(cap,corr))
        if cnt==0:
            assert p in self.term
            return 0,0,0,256
        k=3 if cnt>=2 else 2 if two else 1
        center=min(5000,max(10,tdiv(msum+tilt,cnt)))
        scale=max(8,msum//(10*cnt)+wsum//(3*cnt))
        return k,sum(center>z for z in (80,240,640,1400)),center,scale

    def feed(self,line):
        assert not self.done
        if line.startswith(b"#"):
            if line.startswith(b"# route-probe "):
                assert self.pending_probe is None
                self.pending_probe=tuple(map(int,line.split()[2:]))
            elif line.startswith(b"# power-feature "):
                assert self.pending_feature is None
                self.pending_feature=tuple(map(int,line.split()[2:]))
            else:
                raise AssertionError(line)
            return None
        y,x,power=map(int,line.split())
        assert 0<=y<self.n and 0<=x<self.n and 1<=power<=5000
        p=y*self.n+x
        before=self.paid[p]
        assert before<self.h[p] and p not in self.bracket
        probe=self.pending_probe is not None
        if probe:
            assert self.pending_probe==(y,x,power)
            self.pending_probe=None
            assert before==0 and 70<=power<=620 and p not in self.probes
            self.probes[p]=self.c+power
        elif self.collect:
            if p not in self.episodes:
                f=self.feature(p)
                if self.pending_feature is not None:
                    assert self.pending_feature==(p,before,*f),(self.pending_feature,(p,before,*f))
                    self.pending_feature=None
                self.episodes[p]=[self.c,before,*f,self.h[p],0,0]
            else: assert self.pending_feature is None
            self.episodes[p][7]+=self.c+power
            self.episodes[p][8]+=1
        self.paid[p]+=power
        self.cost+=self.c+power
        self.commands+=1
        if self.paid[p]<self.h[p]: return 0
        self.bracket[p]=(max(10,before+1),min(5000,self.paid[p]))
        assert self.bracket[p][0]<=self.h[p]<=self.bracket[p][1]
        self.mass+=self.h[p]
        self.overshoot+=self.paid[p]-self.h[p]
        if p in self.sources or any(q in self.wet for q in self.adjacent(p)):
            self.wet.add(p)
            queue=deque([p])
            while queue:
                for r in self.adjacent(queue.popleft()):
                    if r in self.bracket and r not in self.wet:
                        self.wet.add(r)
                        queue.append(r)
        self.done=self.houses<=self.wet
        return 2 if self.done else 1

    def summary(self):
        assert self.done and self.pending_probe is None and self.pending_feature is None
        assert len(self.probes)<=2*self.k
        probes=sum(self.probes.values())
        assert probes<=min(1550*self.k,2*self.k*(620+self.c))
        abandoned=sum(self.paid[p] for p in self.probes if p not in self.bracket)
        assert self.cost==self.mass+self.overshoot+abandoned+self.commands*self.c
        if self.collect:
            assert set(self.episodes)<=self.bracket.keys()
            assert sum(e[7] for e in self.episodes.values())+probes==self.cost
            assert sum(e[8] for e in self.episodes.values())+len(self.probes)==self.commands
        return (self.cost,self.commands,len(self.bracket),self.mass,self.overshoot,abandoned,
                len(self.probes),probes,sum(c for p,c in self.probes.items() if p not in self.wet))


def replay(raw,trace,collect=False):
    ledger=Ledger(raw,collect)
    for line in trace.splitlines(): ledger.feed(line)
    ledger.summary()
    return ledger
