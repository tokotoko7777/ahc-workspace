#!/usr/bin/env python3
"""Independent command semantics and Rust scorer cross-check."""
import argparse,csv,hashlib,re,subprocess as sp,tempfile,time
from pathlib import Path

def independent(inp,out):
    row=inp.decode().splitlines()
    n,m,t=map(int,row[0].split())
    v=row[1:n+1];h=row[n+1:2*n]
    state=[-1]*(n*n);bins=[]
    for i,line in enumerate(row[2*n:]):
        a,b,c,d=map(int,line.split());state[a*n+b]=i;bins.append(c*n+d)
    f=list(range(n*n*4))
    for u in range(n*n):
        y,x=divmod(u,n)
        for d,q,ok in ((0,u+1,x<n-1 and v[y][x]=='0'),(1,u+n,y<n-1 and h[y][x]=='0'),
                      (2,u-1,x>0 and v[y][x-1]=='0'),(3,u-n,y>0 and h[y-1][x]=='0')):
            if ok:f[u*4+d]=q*4+d
    p=0;carry=-1;macro=[];prepared=None;nested=0;registered=0;expanded=0
    actions=out.decode().split()
    assert len(actions)<=t and all(len(c)==1 and c in 'FRLSMP' for c in actions)
    for c in actions:
        if c=='M':
            if prepared is None:prepared=[]
            else:macro=prepared;prepared=None;registered+=1
            continue
        if c=='P':
            s=macro
            nested+=(prepared is not None)
        else:s=[c]
        if prepared is not None:prepared.extend(s)
        for o in s:
            expanded+=1
            assert expanded<=t
            if o=='F':p=f[p]
            elif o=='L':p=(p&~3)|((p-1)&3)
            elif o=='R':p=(p&~3)|((p+1)&3)
            elif o=='S':carry,state[p//4]=state[p//4],carry
            else:raise RuntimeError(o)
    complete=sum(state[u]==i for i,u in enumerate(bins))
    assert prepared is None
    assert sorted(x for x in state+[carry] if x>=0)==list(range(m))
    return (len(actions) if complete==m else t*(m-complete)),expanded,complete,m,nested,registered

def judge(vis,case,out,cwd):
    r=sp.run([str(vis),str(case),str(out)],cwd=cwd,capture_output=True,text=True,check=True,timeout=5)
    m=re.fullmatch(r'\s*Score\s*=\s*(\d+)\s*',r.stdout)
    assert m,(r.stdout,r.stderr)
    return int(m[1])

FIELDS='seed file sha256 output_sha arm score expanded complete balls nested registered elapsed_ms before graphs beams mutants pairs switched site wordA wordB'.split()
def run_case(case,seed,arm,vis,cpu,d):
    x=case.read_bytes();out=Path(d)/'answer.txt'
    t=time.monotonic()
    prefix=['taskset','-c',str(cpu)] if cpu is not None else []
    r=sp.run(prefix+[str(arm)],input=x,capture_output=True,timeout=2,check=True)
    ms=(time.monotonic()-t)*1000
    y,e,k,m,nested,registered=independent(x,r.stdout)
    out.write_bytes(r.stdout)
    assert k==m and ms<2000 and judge(vis,case,out,d)==y
    words=dict(re.findall(r'(\w+)=([\w-]+)',r.stderr.decode()))
    assert y==int(words.get('case_score',words.get('score',y)))
    assert e==int(words.get('exp',words.get('expanded',e)))
    assert nested==int(words.get('nested',nested))
    assert registered-1==int(words.get('switched',registered-1))
    return dict({k:words[k] for k in ('before','graphs','pairs','switched','site','wordA','wordB') if k in words},
      seed=seed,file=case.stem,sha256=hashlib.sha256(x).hexdigest(),output_sha=hashlib.sha256(r.stdout).hexdigest(),
      arm=arm.name,score=y,expanded=e,complete=k,balls=m,nested=nested,registered=registered,elapsed_ms=f'{ms:.3f}')
def main():
    q=argparse.ArgumentParser()
    q.add_argument('vis',type=Path);q.add_argument('inputs',type=Path);q.add_argument('seeds',type=Path);q.add_argument('csv',type=Path)
    q.add_argument('arms',nargs='+',type=Path);q.add_argument('--cpu',type=int,default=7)
    a=q.parse_args()
    arms=[x.resolve() for x in a.arms]
    with tempfile.TemporaryDirectory() as d,a.csv.open('w',newline='') as out:
      w=csv.DictWriter(out,fieldnames=FIELDS);w.writeheader()
      for i,seed in enumerate(a.seeds.read_text().split()):
        for arm in arms[i%len(arms):]+arms[:i%len(arms)]:w.writerow(run_case((a.inputs/f'{i:04}.txt').resolve(),seed,arm,a.vis.resolve(),a.cpu,d))
        out.flush()
        if i%4==3:print(f'{a.csv.name}: {i+1} cases',flush=True)
if __name__=='__main__':main()
