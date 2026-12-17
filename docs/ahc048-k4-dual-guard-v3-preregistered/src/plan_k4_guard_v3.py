#!/usr/bin/env python3
"""Build a frozen case/arm ledger before any scoring."""
import csv,hashlib,itertools,json,sys
from pathlib import Path
P=Path('run')
out=Path(sys.argv[1]);out.mkdir()
groups=('short','edge','kshort','klong')
prefix='k4-dual-guard-v3-'
seeds=set(range(5000))
formal=Path('official/formal-seeds.txt')
assert hashlib.sha256(formal.read_bytes()).hexdigest()=='e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04'
seeds.update(map(int,formal.read_text().split()))
for p in Path('prior').glob('*-seeds.txt'):seeds.update(map(int,p.read_text().split()))
for p in Path('prior').glob('*-seeds.csv'):seeds.update(int(r['seed']) for r in csv.DictReader(p.open()))
for p in P.glob('*/seeds.txt'):
    if not p.parent.name.startswith(prefix):seeds.update(map(int,p.read_text().split()))
sha=lambda x:hashlib.sha256(x).hexdigest()
existing=set()
for p in P.glob('*/meta.csv'):
    if not p.parent.name.startswith(prefix):
        existing.update(r['sha256'] for r in csv.DictReader(p.open()) if r.get('sha256'))
cohorts={}
used=set();used_sha=set()
for g in groups:
    root=P/(prefix+g)
    rows=list(csv.DictReader((root/'meta.csv').open()))
    s=[int(x) for x in (root/'seeds.txt').read_text().split()]
    assert len(rows)==len(s)==12
    assert [int(r['seed']) for r in rows]==s
    ks=[]
    for r,k in zip(rows,s,strict=True):
        assert k not in seeds and k not in used
        used.add(k)
        b=(root/'in'/f"{r['file']}.txt").read_bytes()
        hh=sha(b);assert hh==r['sha256'] and hh not in existing and hh not in used_sha
        used_sha.add(hh)
        N,K,H,T,D=map(int,b.splitlines()[0].split())
        assert (N,H)==(20,1000) and (K,T,D)==tuple(int(r[x]) for x in ('K','T','D'))
        assert (K==4 and T==4000 if g=='short' else K==4 and T==12003 if g=='edge'
                else K in (5,7,13,20) and T==(4000 if g=='kshort' else 16000))
        ks.append(K)
    if g.startswith('k'):assert sorted(ks)==[5]*3+[7]*3+[13]*3+[20]*3
    cohorts[g]=rows
orders=(('A1','D1','A2','D2'),('D2','A2','D1','A1'),('D1','A1','D2','A2'),('A2','D2','A1','D1'))
assert all(sum(o.index(a)<o.index(b) for o in orders)==2 for a,b in itertools.combinations(orders[0],2))
q=[]
for t in ('negative','fixed'):
    for i in range(12):
        for g in groups:
            r=cohorts[g][i];base=prefix+g;case=f"{base}.{r['file']}"
            order=orders[i%4] if t=='negative' else ('FA','FD') if not i%2 else ('FD','FA')
            for j,m in enumerate(order):
                a=m[1] if m.startswith('F') else m[0]
                q.append(dict(seq=len(q)+1,group=base,case=case,trial=t,mode=m,index=i,position=j,
                    seed=r['seed'],K=r['K'],T=r['T'],D=r['D'],in_sha=r['sha256'],
                    solver='render_only' if a=='A' else 'k4_dual',
                    cli='render' if a=='A' else 'dual-portfolio',work=0 if t=='negative' else 30,
                    artifact_stem=f'{case}.{t}.{m}'))
assert len(q)==288 and len({v['artifact_stem'] for v in q})==288 and len(used)==48
with (out/'schedule.csv').open('w') as f:
    w=csv.DictWriter(f,q[0].keys());w.writeheader();w.writerows(q)
(out/'new_seeds.txt').write_text(''.join(f'{x}\n' for x in sorted(used)))
(out/'excluded_prior_seeds.txt').write_text(''.join(f'{x}\n' for x in sorted(seeds)))
decl=dict(
    input_scope={g:len(c) for g,c in cohorts.items()},excluded_prior_seeds=len(seeds),
    checked_prior_input_hashes=len(existing),live=192,fixed=96,all_runs=288,lock_cpu=6,
    expected_seconds_v2_extrapolation=512.0,status='preregistered_not_started',
    scheduled_log_hashes={'runner':'run/k4-guard-v3-run.log','start':'run/k4-guard-v3-start.txt',
         'end':'run/k4-guard-v3-end.txt','scores':'run/k4-guard-v3/scores.csv',
         'raw':'run/k4-guard-v3/raw/<case>.<trial>.<arm>.{out,err,judge}',
         'digest_file_after_completion':'run/k4-guard-v3/artifact_hashes.sha256'},
    timed_layers_reversal_period=4,legacy_seconds_live=2.3270947098437498,
    legacy_seconds_fixed=0.5136228670625,prior_v2_live_and_fixed_total=165.369993176)
(out/'plan.json').write_text(json.dumps(decl,indent=2,sort_keys=True)+'\n')
print(json.dumps(decl,indent=2,sort_keys=True))
