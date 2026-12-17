"""Authorized generation/metadata selection only. Does not execute any solver."""
import argparse,csv,hashlib,json,subprocess
from collections import defaultdict
from pathlib import Path
def sha(b):return hashlib.sha256(b).hexdigest()
def rows(p):return list(csv.DictReader(p.open()))
def write(p,rr):
    with p.open('x') as f:
        w=csv.DictWriter(f,list(rr[0]),lineterminator='\n');w.writeheader();w.writerows(rr)
p=argparse.ArgumentParser()
p.add_argument('spec',type=Path);p.add_argument('previous',type=Path);p.add_argument('prior_k6',type=Path);p.add_argument('out',type=Path)
a=p.parse_args();x=a.spec.resolve();par=a.previous.resolve();k=a.prior_k6.resolve()
g=par/'official/tools/target/release/gen'
assert sha(g.read_bytes())=='03927425e622bff5aec80ce24f05f2070c7e9b8a1d0477ac5ba63f3b80894c72'
o=a.out.resolve();o.mkdir(parents=True,exist_ok=False)
seedplan=rows(x/'seed-ledger.csv')
order={(r['layer'],int(r['selected_index'])):r for r in rows(x/'arm-order.csv')}
src=lambda path: str(path.relative_to(par)) if path.is_relative_to(par) else f'prior-k6/{path.relative_to(k)}'
orig=par/'official/formal-seeds.txt'
assert sha(orig.read_bytes())=='e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04'
used=set(range(5000));old_input=set();inventory={}
def consume(f,kind):
    assert f.is_file()
    b=f.read_bytes();inventory[src(f)]={'sha256':sha(b),'kind':kind}
    if kind=='seed-list':
        try:used.update(int(w) for w in b.split())
        except ValueError:
            # Other archived research manifests can have textual headers. Known
            # official and solo lists are separately checked as exact below.
            used.update(int(w) for w in b.split() if w.isdigit())
    elif kind=='metadata':
        for r in rows(f):
            s=str(r.get('seed',''))
            if s.isdecimal():used.add(int(s))
            for key in ('sha256','input_sha','input_sha256'):
                h=r.get(key,'')
                if len(h)==64:old_input.add(h)
    else:raise ValueError(kind)
consume(orig,'seed-list')
assert len(set(map(int,orig.read_bytes().split())))==2000
for f in sorted((par/'prior').glob('*-seeds.txt')):consume(f,'seed-list')
for f in sorted((par/'prior').glob('*-seeds.csv')):consume(f,'metadata')
for f in sorted((par/'run').glob('*/seeds.txt')):consume(f,'seed-list')
for f in sorted((par/'run').glob('*/meta.csv')):consume(f,'metadata')
for f in sorted((par/'run').glob('*-plan/all-new-pool-seeds.txt')):consume(f,'seed-list')
solo=par/'run/k5-formal-probe-plan/solo.csv';solo_seed=solo.with_name('independent-seeds.txt')
assert len(rows(solo))==9 and {int(r['seed']) for r in rows(solo)}==set(map(int,solo_seed.read_bytes().split()))
consume(solo,'metadata');consume(solo_seed,'seed-list')
consume(k/'seeds.txt','seed-list');consume(k/'meta.csv','metadata')
seeds=[int(r['seed']) for r in seedplan]
assert len(seeds)==len(set(seeds))==30 and not (set(seeds)&used),'frozen seed collision; do not change identifiers'
(o/'source-hashes.json').write_text(json.dumps(inventory,indent=2,sort_keys=True)+'\n')
(o/'excluded-seeds.txt').write_text(''.join(f'{d}\n' for d in sorted(used)))
(o/'excluded-input-hashes.txt').write_text(''.join(f'{h}\n' for h in sorted(old_input)))
plan_by=defaultdict(list)
for t in seedplan:plan_by[t['group']].append(t)
records=[];selected=[];new_hash=set();srcidx=defaultdict(int)
for subgroup,ss in plan_by.items():
    vals=[r['seed'] for r in ss]
    d=o/'generated'/subgroup;d.mkdir(parents=True)
    (d/'seeds.txt').write_text(''.join(f'{v}\n' for v in vals))
    k,t,D=(ss[0][name] for name in ('K','T','D'))
    cmd=[g,d/'seeds.txt','-d',d/'in','-v','--K',k]
    if t:cmd+=['--T',t]
    if D:cmd+=['--D',D]
    p=subprocess.run(cmd,check=True,capture_output=True)
    (d/'official-gen.csv').write_bytes(p.stdout)
    data=rows(d/'official-gen.csv')
    assert [r['seed'] for r in data]==vals and len(data)==len(vals)
    local=[]
    for r,s in zip(data,ss,strict=True):
        f=d/'in'/(r['file']+'.txt')
        raw=f.read_bytes()
        N,K,H,T,C=map(int,raw.splitlines()[0].split())
        assert N==20 and H==1000 and K==int(k) and T==int(r['T']) and C==int(r['D'])
        assert (not t or T==int(t)) and (not D or C==int(D))
        v=sha(raw);assert v not in old_input and v not in new_hash
        new_hash.add(v)
        m=dict(seed=r['seed'],K=K,T=T,D=C,subgroup=subgroup,ordinal=s['index'],
               sha256=v,input_path=str(f.relative_to(o)))
        local.append(m)
    expected=4 if subgroup=='natural' else len(vals)
    ok=[r for r in local if r['T']>=16006] if subgroup=='natural' else local.copy()
    if len(ok)<expected:
        write(o/'natural-incomplete.csv',local)
        raise SystemExit('Natural pool insufficient; cannot add seeds or start')
    want={r['seed'] for r in ok[:expected]}
    for v in local:
        records.append(dict(v,selected=int(v['seed'] in want)))
        if v['seed'] not in want:continue
        layer='highD' if subgroup.startswith('highD-') else subgroup
        z=srcidx[layer];srcidx[layer]+=1
        rr=order[(layer,z)]
        eligible=not layer.startswith('off-')
        assert eligible==(v['K']==6 and v['T']>=16006)
        selected.append(dict(case=f'{layer}-{z:02d}',**v,eligible=int(eligible),**rr))
assert len(records)==30 and len(selected)==18 and sum(r['eligible'] for r in selected)==12
write(o/'generated.csv',records);write(o/'selected.csv',selected)
print('freeze: 30 generated, 18 selected;',len(used),'exclusion seeds;',len(old_input),'prior hashes; solo9 included')
for r in selected:print(r['case'],r['K'],r['T'],r['D'],r['live_order'],r['sha256'][:9])
