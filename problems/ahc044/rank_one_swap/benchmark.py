#!/usr/bin/env python3
"""Official scoring and a separately written rotor simulation."""
import argparse,csv,hashlib,io,pathlib,re,subprocess,time
GROUP={"dev":(440202615,8),"holdout":(440204715,20),"bare":(440206815,12)}
STATS="rankings ratings ratings_swap checked disconnected sim sim_swap accepted accepted_swap accepted_a padding".split()
def replay(inp,out):
    n,L,*target=map(int,inp.split())
    assert n==100 and L==500000 and len(target)==n and sum(target)==L
    lines=[line.split() for line in out.splitlines() if line.strip()]
    assert len(lines)==n and all(len(line)==2 for line in lines)
    edges=[tuple(map(int,x)) for x in lines]
    assert all(0<=a<n and 0<=b<n for a,b in edges)
    rotor=[0]*n;visits=[0]*n;v=0
    for _ in range(L):
        visits[v]+=1
        at=edges[v][rotor[v]]
        rotor[v]=1-rotor[v]
        v=at
    return sum(abs(a-b) for a,b in zip(visits,target,strict=True)),min(visits),sum(c==0 for c in visits)

def main():
    a=argparse.ArgumentParser()
    a.add_argument("tools",type=pathlib.Path);a.add_argument("run",type=pathlib.Path)
    a.add_argument("group",choices=GROUP);a.add_argument("--arms",required=True)
    a.add_argument("--cpu",default="7");a.add_argument("--published",type=pathlib.Path,required=True)
    a.add_argument("--previous",type=pathlib.Path,action="append",default=[])
    a.add_argument("--label");a.add_argument("--start",type=int,default=0);a.add_argument("--stop",type=int)
    x=a.parse_args()
    base=x.run.resolve();g=base/(x.label or x.group);g.mkdir(parents=True,exist_ok=True)
    low,num=GROUP[x.group];seeds=list(range(low,low+num))
    used=set(map(int,x.published.read_text().split()))
    for p in x.previous:used.update(int(r['seed']) for r in csv.DictReader(p.open()))
    assert set(seeds).isdisjoint(used)
    (g/'seeds.txt').write_text("".join(f'{i}\n' for i in seeds))
    tool=x.tools.resolve();opts=['taskset','-c',x.cpu] if x.cpu!="none" else []
    meta=subprocess.check_output([str(tool/'gen'),str(g/'seeds.txt'),"--dir",str(g/'in'),"--verbose"],text=True)
    names=x.arms.split(',')
    columns='group file seed input_sha output_sha arm score error wall common common_hash old_trials min_count unvisited'.split()+STATS
    with (g/'results.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=columns);w.writeheader()
        for j,r in enumerate(csv.DictReader(io.StringIO(meta))):
            if j<x.start or (x.stop is not None and j>=x.stop):continue
            inp=g/'in'/(r['file']+'.txt');data=inp.read_bytes();same=set()
            for k in names[j%len(names):]+names[:j%len(names)]:
                start=time.perf_counter()
                z=subprocess.run(opts+[str(base/k)],input=data,capture_output=True,timeout=2.5,check=True)
                elapsed=time.perf_counter()-start
                assert elapsed<2,(k,r,elapsed)
                op=g/f'{r["file"]}-{k}.out';op.write_bytes(z.stdout)
                (g/f'{r["file"]}-{k}.stderr').write_bytes(z.stderr)
                err,least,unvisited=replay(data,z.stdout)
                legal=subprocess.check_output(opts+[str(tool/'vis'),str(inp),str(op)],cwd=g,text=True)
                score=int(re.fullmatch(r"Score = (\d+)\s*",legal)[1])
                assert score==1000000-err,(score,err)
                aux={}
                old=re.search(rb'error=(\d+).* trials=(\d+)',z.stderr)
                if old:
                    assert err==int(old[1]);aux['old_trials']=int(old[2])
                c=re.search(rb'(?m)^common ([\d]+) ([\d]+)$',z.stderr)
                if c:
                    warm=int(c[1]);hash=c[2].decode()
                    same.add((warm,hash));assert len(same)==1 and err<=warm
                    aux.update(common=warm,common_hash=hash)
                d=re.search(rb'(?m)^detail ([\d ]+)$',z.stderr)
                if d:aux.update(dict(zip(STATS,map(int,d[1].split()),strict=True)))
                w.writerow(dict(group=x.group,**r,input_sha=hashlib.sha256(data).hexdigest(),output_sha=hashlib.sha256(z.stdout).hexdigest(),
                    arm=k,score=score,error=err,wall=f"{elapsed:.6f}",min_count=least,unvisited=unvisited,**aux));f.flush()
                print(f"{x.group}/{r['file']} {k:10} error {err:5} {elapsed:.3f}s warm={aux.get('common',0)} "
                      f"sim {aux.get('sim',0)} swaps {aux.get('accepted_swap',0)}",flush=True)
if __name__=='__main__':main()
