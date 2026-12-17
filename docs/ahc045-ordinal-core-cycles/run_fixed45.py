#!/usr/bin/env python3
"""Runner: replay fixed own query commands through official judge; send only public results to planner."""
import argparse, gzip, hashlib, itertools, json, math, os, re, subprocess, sys
from pathlib import Path

REPLAY=r"""
import gzip,json,sys
x=gzip.decompress(open(sys.argv[1],'rb').read())
known=x.split(b'!\n',1)
assert len(known)==2
d=sys.stdin.buffer
head=d.readline()
N,M,Q,L,W=map(int,head.split())
sizes=tuple(map(int,d.readline().split()))
for _ in range(N):assert len(d.readline().split())==4
obs=[]
for line in known[0].splitlines():
    assert line.startswith(b'? ')
    tag,k,*p=line.split()
    assert 2<=int(k)==len(p)<=L and len(set(p))==len(p)
    sys.stdout.buffer.write(line+b'\n');sys.stdout.flush()
    a=[list(map(int,d.readline().split())) for _ in range(int(k)-1)]
    assert all(len(x)==2 for x in a)
    obs.append([list(map(int,p)),a])
assert len(obs)<=Q
body=bytes.fromhex(sys.argv[2]) if len(sys.argv)>2 else known[1]
sys.stdout.buffer.write(b'!\n'+body);sys.stdout.flush()
print('OBS '+json.dumps(obs,separators=(',',':')),file=sys.stderr,flush=True)
"""

def digest(x):return hashlib.sha256(x).hexdigest()

def body(P,T):
    out=[]
    for p,t in zip(P,T,strict=True):
        out.append(' '.join(map(str,p))+'\n')
        for a,b in t:out.append(f'{a} {b}\n')
    return ''.join(out).encode()

def parse_out(raw,counts):
    q,ans=raw.split(b'!\n')
    it=iter(ans.splitlines())
    G=[];T=[]
    for s in counts:
        G.append(list(map(int,next(it).split())))
        T.append([list(map(int,next(it).split())) for _ in range(s-1)])
        assert len(G[-1])==s
    assert next(it,None) is None
    return q,G,T

def condition(inp):
    rows=inp.splitlines();n,m,Q,L,W=map(int,rows[0].split())
    S=list(map(int,rows[1].split()));B=[list(map(int,x.split())) for x in rows[2:n+2]]
    assert len(S)==m and sum(S)==n and len(rows)==2*n+2
    return dict(n=n,L=L,sizes=S,boxes=B),rows[n+2:]

def run_one(root,tape_path,case_path,solver,mode):
    def official(run=None):
        args=[str(root/'official/tester'),sys.executable,'-B','-c',REPLAY,str(tape_path)]
        if run is not None:args+=[run.hex()]
        t=subprocess.run(args,input=raw,capture_output=True,check=True,timeout=7)
        s=re.search(rb'^Score = (\d+)\s*$',t.stderr,re.M)
        q=re.search(rb'^OBS (.+)$',t.stderr,re.M)
        assert s and q and int(s[1])>0,(t.stderr[:200],len(t.stdout))
        return int(s[1]),json.loads(q[1]),t.stdout
    raw=case_path.read_bytes()
    original=gzip.decompress(tape_path.read_bytes())
    pub,hidden_raw=condition(raw);S=pub['sizes'];n=pub['n']
    old,obs,out=official()
    pre,G,T=parse_out(original,S)
    assert out==original
    data=pub|dict(tape=obs,group=G,tree=T)
    x=subprocess.run([sys.executable,'-B','-c',solver,'--mode',mode],input=json.dumps(data).encode(),
                    capture_output=True,check=True,timeout=18)
    if mode in ('relaxed','density'):
        return dict(L=pub['L'],m=len(S),queries=len(obs),score=old,official_checks=1,
            q_sha=digest(pre),orig_sha=digest(original),input_sha=digest(raw),
            evidence_sha=digest(json.dumps(obs,separators=(',',':')).encode()),result=json.loads(x.stdout))
    candidates,result=json.loads(x.stdout)
    # Independent audit sees coordinates after all candidate decisions are made in a separate process.
    xy=[tuple(map(int,x.split())) for x in hidden_raw]
    def dist(a,b):
        assert a!=b
        return math.isqrt(sum((x-y)**2 for x,y in zip(xy[a],xy[b])))
    def total(T):return sum(dist(a,b) for g in T for a,b in g)
    assert total(T)==old
    evidence={}
    _,base_note=original.split(b'!\n',1)
    cache={}
    for k,z in candidates.items():
        r=result[k]
        for form,gb,tb in [('summary',z['new'],z['edges']),('pair',z['swap_group'],z['swap_edges'])]:
            tag=r[form]
            test=body(gb,tb)
            if tag['proof']:
                if test not in cache:
                    score,rr,so=official(test)
                    assert rr==obs and so==pre+b'!\n'+test
                    cache[test]=score
                x=cache[test]
            else:
                assert gb==list(map(sorted,G)) and tb==[sorted(map(sorted,t))for t in T]
                x=old
            assert 0<x<=old and total(tb)==x
            gain=0
            ev=[]
            for p in tag['proof']:
                path=p['path'];keys=[(dist(*divmod(e,n)),e) for e in path]
                assert keys==sorted(keys,reverse=True) and len(set(keys))==len(keys)
                assert p['lb']<=keys[0][0]-keys[-1][0]
                gain+=keys[0][0]-keys[-1][0]
                ev.append([p['ref'],p['f'],keys[0][0],keys[-1][0]])
            assert x+gain==old
            tag.update(score=x,gain=gain,truth_audit=ev,output_sha=digest(pre+b'!\n'+(test if tag['proof'] else base_note)))
    return dict(L=pub['L'],m=len(S),queries=len(obs),score=old,official_checks=len(cache)+1,
            q_sha=digest(pre),orig_sha=digest(original),input_sha=digest(raw),
            evidence_sha=digest(json.dumps(obs,separators=(',',':')).encode()),result=result)

def main(src=None):
    p=argparse.ArgumentParser();p.add_argument('root',type=Path);p.add_argument('--natural',type=int,default=6)
    p.add_argument('--stress',action=argparse.BooleanOptionalAction,default=True)
    p.add_argument('--mode',choices=['original','weak','relaxed','density'],default='original')
    a=p.parse_args();r=a.root.resolve()
    if src is None:src=Path(__file__).with_name('ordinal_core_cycles45.py').read_text()
    for mode,name,count in [('d3','d3_natural',a.natural)]+(
                [('d2','d2_l3',1)]+[('d3','d3_'+z,1) for z in ('l4a','l4b','l5','l6','l7')] if a.stress else []):
        g=r/'raw'/f'{mode}-{name}'
        for f in sorted(g.glob('*-incumbent.out.gz'))[:count]:
            i=f.name.split('-')[0]
            case=r/'dev'/name/'in'/f'{i}.txt'
            d=run_one(r,f,case,src,a.mode)
            print(json.dumps(dict(case=i,cohort=name,**d),separators=(',',':')),flush=True)
if __name__=='__main__':main()
