#!/usr/bin/env python3
"""Independent OS-random inputs for the separately approved nine solo probes."""
import csv,hashlib,json,secrets,subprocess,sys
from pathlib import Path
assert len(sys.argv)==2 and sys.argv[1]=='authorized-probes-only'
gate=Path('run/k5-widegate/summary.json')
raw=gate.read_bytes()
assert json.loads(raw)['wide_gate_pass']
gen=Path('official/tools/target/release/gen')
assert hashlib.sha256(gen.read_bytes()).hexdigest()=='03927425e622bff5aec80ce24f05f2070c7e9b8a1d0477ac5ba63f3b80894c72'
used=set(range(5000))
sources=[Path('official/formal-seeds.txt'),*sorted(Path('prior').glob('*-seeds.txt')),*sorted(Path('prior').glob('*-seeds.csv')),*sorted(Path('run').glob('*/seeds.txt'))]
for f in sources:
    if f.suffix=='.csv':used.update(int(x['seed']) for x in csv.DictReader(f.open()))
    else:used.update(map(int,f.read_text().split()))
plan=Path('run/k5-formal-probe-plan');plan.mkdir(exist_ok=False)
(plan/'exclusion-seeds.txt').write_text(''.join(f'{s}\n' for s in sorted(used)))
(plan/'exclusion-sources.json').write_text(json.dumps({str(f):hashlib.sha256(f.read_bytes()).hexdigest() for f in sources},indent=2)+'\n')
spec=[
 ('k5-boundary',3,5,14005,10000),
 ('k5-long-high',1,5,64000,10000),
 ('k5-long-low',1,5,64000,10),
 ('k5-off',1,5,14004,None),
 ('k4-active',1,4,12004,None),
 ('k4-off',1,4,4000,None),
 ('k20-off',1,20,16000,None),
]
seeds=[];collisions=0
while len(seeds)<sum(n for _,n,*_ in spec):
    s=secrets.randbits(64)
    if s in used or s in seeds:
        collisions+=1
        continue
    seeds.append(s)
(plan/'independent-seeds.txt').write_text(''.join(f'{s}\n' for s in seeds))
(plan/'seed-method.json').write_text(json.dumps(dict(method='OS CSPRNG independent u64',excluded=len(used),draw_collisions=collisions,spec=spec,
                                                   prior_widegate=hashlib.sha256(raw).hexdigest()),indent=2)+'\n')
r=[];prefix=0
for key,n,K,T,D in spec:
    dest=Path('run/k5-formal-probe-'+key);dest.mkdir(exist_ok=False)
    a=seeds[prefix:prefix+n];prefix+=n
    (dest/'seeds.txt').write_text(''.join(f'{s}\n' for s in a))
    cmd=[gen,dest/'seeds.txt','-v','-d',dest/'in','--K',str(K),'--T',str(T)]
    if D is not None:cmd+=['--D',str(D)]
    p=subprocess.run(cmd,check=True,text=True,capture_output=True)
    parts=list(csv.DictReader(p.stdout.splitlines()))
    assert [int(w['seed']) for w in parts]==a
    info=[]
    for z in parts:
        inp=dest/'in'/(z['file']+'.txt')
        b=inp.read_bytes();digest=hashlib.sha256(b).hexdigest()
        n0,k0,h0,t0,d0=map(int,b.splitlines()[0].split())
        assert (n0,k0,h0,t0,d0)==(20,K,1000,T,int(z['D']))
        assert d0==D or D is None
        base=dict(seed=z['seed'],input_sha=digest,input_path=str(inp.resolve()),K=K,T=T,D=d0,label=key)
        info.append(dict(**base,gen_file=z['file']))
        r.append(dict(file=f'solo-{len(r):02}',**base))
    with (dest/'meta.csv').open('w') as f:
        w=csv.DictWriter(f,info[0].keys());w.writeheader();w.writerows(info)
assert len(r)==len({x['input_sha'] for x in r})==len({x['seed'] for x in r})==9
assert sum(x['K']==5 and x['T']>=14005 for x in r)==5
with (plan/'solo.csv').open('x') as f:
    w=csv.DictWriter(f,r[0].keys());w.writeheader();w.writerows(r)
print('Nine non-derived seeds, prior exclusion',len(used),'collisions',collisions)
