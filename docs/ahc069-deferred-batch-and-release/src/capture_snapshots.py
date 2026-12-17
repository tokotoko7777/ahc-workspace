#!/usr/bin/env python3
"""Generate published-solver states legally, then serialize present-only snapshots."""
import argparse,csv,hashlib,math,random,re,subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('cohort',type=Path);p.add_argument('dest',type=Path)
q=p.parse_args();q.dest.mkdir(parents=True)
ROOT=Path(__file__).resolve().parent.parent
H=lambda b:hashlib.sha256(b).hexdigest()
def border(c):
    t=set(c);assert len(t)==len(c)
    return sum(4-int((x+1,y)in t)-int((x-1,y)in t)-int((x,y+1)in t)-int((x,y-1)in t)for x,y in c)
def fee(v,a,l):return (math.isqrt(64*v*v*a)+l)//(2*l)
def sampling(key,part,a,n):
    # Reservoir for benchmark selection, not an input into solver decisions.
    g=random.Random(int(H(f'{key}/{part}/sampling'.encode())[:16],16))
    return g.sample(a,min(n,len(a)))
ret=[]
for r in csv.DictReader((q.cohort/'manifest.csv').open()):
    key=r['file'];f=q.cohort/'in'/(key+'.txt');b=f.read_bytes();assert H(b)==r['sha']
    r0=subprocess.run([ROOT/'build/tester',ROOT/'build/incumbent'],input=b,check=True,capture_output=True,timeout=4)
    expected=re.search(rb'^Score = (\d+)$',r0.stderr,re.M)
    assert expected
    rr=subprocess.check_output([ROOT/'build/replay-fast',f],input=r0.stdout).split()
    assert int(expected[1])==int(rr[0])
    (q.dest/(key+'.raw')).write_bytes(r0.stdout);(q.dest/(key+'.stderr')).write_bytes(r0.stderr)
    bang=b.splitlines()
    n,m,cost=bang[0].split();n=int(n);m=int(m);c1000=int(round(float(cost)*1000))
    terrains=bang[1:n+1];capacity=sum(z.count(b'.')for z in terrains)
    rows=[tuple(map(int,x.split()))for x in bang[n+1:]];assert len(rows)==m
    it=iter(r0.stdout.splitlines());groups={};outcomes=[[],[]]
    obs_d=obs_p=obs_q=0.
    def coords(sz):
        return [tuple(map(int,next(it).split()))for _ in range(sz)]
    for idx,now,end,size,value in rows:
        for j in tuple(groups):
            if groups[j][0]<now:del groups[j]
        nmove=int(next(it))
        plan=[]
        for _ in range(nmove):
            j=int(next(it));plan.append((j,coords(groups[j][1])))
        a=next(it);assert a in (b'Yes',b'No')
        loc=coords(size) if a==b'Yes' else []
        crowded=sum(x[1]for x in groups.values());free=capacity-crowded
        duration=end-now;density=value/(size*duration);hold=False
        if 32<=idx and idx+24<m:
            tail=min(duration,100000-now)
            mean_l=obs_p/idx;mean_a=obs_q/idx;rate=max(.007,min(.014,(idx+20.)/(now+2000.)))
            x=0.
            for i in range(6):
                delta=(i+.5)*tail/6
                fut=.84*rate*mean_a*mean_l*(-math.expm1(-delta/mean_l))
                u=(size+crowded+fut)/capacity
                x+=max(0.,min(1.40,(u-.68)/.51))
            hold=density<.94*(obs_d/idx)*(x/6)
        obs_p+=duration;obs_q+=size;obs_d+=min(4.,density)
        net=(fee(value,size,border(loc)) if loc else 0)
        change=[]
        for j,c in plan:
            endj,pj,vj,prior,c0=groups[j]
            w=max(prior,border(c))
            net+=fee(vj,pj,w)-fee(vj,pj,prior)-max(1,(c1000*vj+500)//1000)
            change.append((j,(endj,pj,vj,w,c)))
        if 50<=idx<m-20 and not hold and free>=size and (not loc or nmove>=2):
            old_current=0 if not loc else 1
            part=old_current
            dat=b'\n'.join([bang[0],*terrains])+b'\n'
            dat+=f'{idx} {now} {end} {size} {value} {old_current} {nmove} {net}\n{len(groups)}\n'.encode()
            for j,(e,p,v,l,c) in groups.items():
                dat+=f'{j} {e} {p} {v} {l} '.encode()
                dat+=(' '.join(f'{x} {y}'for x,y in c)+'\n').encode()
            outcomes[part].append((idx,dat,free,net,nmove))
        for j,data in change:groups[j]=data
        if loc:groups[idx]=(end,size,value,border(loc),loc)
    assert next(it,None)is None
    sel=sampling(r['seed'],'reloc-success',outcomes[1],6)+sampling(r['seed'],'initial-failure',outcomes[0],8)
    for fid,dat,free,net,nmove in sorted(sel):
        out=q.dest/f'{key}-{fid:04}.state';out.write_bytes(dat)
        ret.append(r|dict(turn=fid,snapshot=out.name,free=free,old_return=net,old_moved=nmove,state_sha=H(dat),
                          old_log_score=int(expected[1]),raw_sha=H(r0.stdout)))
    print(key,'eligibles',[len(s)for s in outcomes],'snapshots',len(sel),flush=True)
with (q.dest/'states.csv').open('w')as f:
    w=csv.DictWriter(f,fieldnames=list(ret[0]),lineterminator='\n');w.writeheader();w.writerows(ret)
