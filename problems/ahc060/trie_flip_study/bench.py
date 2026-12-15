#!/usr/bin/env python3
import csv,hashlib,re,subprocess,sys,tempfile,time
from pathlib import Path
FIELDS='dispatch t steps score adaptive novel cost flipped frozen_novel frozen_cost frozen_min frozen_edges frozen_cap frozen_drop wide_min wide_edges wide_novel exact_min exact_mask exact_proof exact_edges exact_states shortcut plain_min plain_mask plain_proof plain_edges plain_states'.split()
def sha(b):return hashlib.sha256(b).hexdigest()
def independent(data,answer):
    n,m,k,t,*rest=map(int,data.split())
    assert len(rest)==2*m+2*n and (n,k,t)==(100,10,10000)
    edges={tuple(sorted(rest[i:i+2])) for i in range(0,2*m,2)}
    seen=[set() for _ in range(k)]
    ops=list(map(int,answer.split()))
    assert len(ops)<=t and all(0<=x<n or x==-1 for x in ops)
    prev=-1;v=0;cone='';red=set();initial_score=None
    for i,x in enumerate(ops):
        if x==-1:
            assert v>=k and v not in red
            red.add(v)
        else:
            assert x!=prev and tuple(sorted((v,x))) in edges
            prev,v=v,x
            if v<k:
                seen[v].add(cone)
                cone=''
            else:cone+=('R' if v in red else 'W')
        if initial_score is None and i>=359 and v<k:
            initial_score=sum(map(len,seen))
    return sum(map(len,seen)),len(ops),len(red),initial_score
def benchmark(tools,bin,out,split,count,arms):
    starts=dict(dev=60121500,holdout=60121700,alternate=60121700,bare=60122100,released=0)
    with tempfile.TemporaryDirectory() as tmp,out.open('w') as f:
        w=Path(tmp)
        seeds=list(range(starts[split],starts[split]+count))
        (w/'seeds.txt').write_text('\n'.join(map(str,seeds))+'\n')
        subprocess.run([tools/'target/release/gen',w/'seeds.txt','-d',w/'in'],cwd=w,check=True)
        fields='set seed arm score commands flips initial elapsed_us input_sha256 output_sha256'.split()
        info='base probes calls attempts applied alt_steps flip_arms lookups vetoes extra_flips delayed used_look dispatch runs extra_seed warm_hash'.split()
        results=csv.DictWriter(f,fieldnames=fields+info,lineterminator='\n')
        results.writeheader()
        with out.with_suffix('.diag.csv').open('w') as stream:
            diag=csv.writer(stream,lineterminator='\n');diag.writerow(['seed']+FIELDS)
            for i,seed in enumerate(seeds):
                path=w/f'in/{i:04d}.txt';data=path.read_bytes()
                if split=='released':assert data==(tools/f'in/{i:04d}.txt').read_bytes()
                h={};values={};warm=set()
                for arm in arms[i%len(arms):]+arms[:i%len(arms)]:
                    argv=[bin/arm] if arm in ('old','plain') else [bin/'search',*arm.split('_')[-1].split('.')]
                    a0=time.monotonic_ns()
                    p=subprocess.run(argv,input=data,cwd=w,capture_output=True,check=True,timeout=4)
                    us=(time.monotonic_ns()-a0)//1000
                    assert us<2000000
                    s,lines,flips,initial=independent(data,p.stdout)
                    assert lines==10000 or arm in ('plain','rep_5','flip_6')
                    (w/'answer.txt').write_bytes(p.stdout)
                    vis=subprocess.run([tools/'target/release/vis',path,w/'answer.txt'],cwd=w,check=True,capture_output=True,timeout=8)
                    assert vis.stdout.strip()==f'Score = {s}'.encode(),(seed,arm,s,vis.stdout)
                    last=p.stderr.decode().splitlines()[-1]
                    tags=dict(re.findall(r'(\w+)=(\d+)',last))
                    assert int(tags.pop('score'))==s and int(tags['base'])==initial
                    if tags.get('warm_hash'):warm.add(tags['warm_hash'])
                    h[arm]=sha(p.stdout);values[arm]=s
                    results.writerow(dict(set=split,seed=seed,arm=arm,score=s,commands=lines,flips=flips,initial=initial,elapsed_us=us,input_sha256=sha(data),output_sha256=h[arm],**tags));f.flush()
                    for line in p.stderr.decode().splitlines():
                        if line.startswith('D,'):
                            r=line.split(',')[1:]
                            assert len(r)==len(FIELDS)
                            diag.writerow([seed]+r)
                    stream.flush()
                assert len(warm)<=1
                if 'old' in h and 'diag_scan' in h:assert h['old']==h['diag_scan']
                if 'old' in h and 'diag_scan' in h and 'legacy_0' in h:assert h['old']==h['legacy_0']
                print(seed,values,flush=True)
if __name__=='__main__':
    _,tools,bin,out,split,count,*arms=sys.argv
    benchmark(Path(tools).resolve(),Path(bin).resolve(),Path(out).resolve(),split,int(count),arms)
