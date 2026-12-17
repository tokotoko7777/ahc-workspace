"""Official gen + purely structural wide gate selection from the saved design."""
from collections import defaultdict
from pathlib import Path
from hashlib import sha256
import csv,json,subprocess,sys
here=Path(__file__).resolve().parents[1]
old,q19,out=[Path(x).resolve() for x in sys.argv[1:4]]
base=old.parent
par=base/'ahc048_dose_residue_balance_20261217'
spec=list(csv.DictReader((here/'spec/cohorts.csv').open()))
sha=lambda b:sha256(b).hexdigest()
def rows(p):return list(csv.DictReader(p.open()))
def save(p,d):
    with p.open('x') as f:
        w=csv.DictWriter(f,list(d[0]),lineterminator='\n');w.writeheader();w.writerows(d)
g=par/'official/tools/target/release/gen'
assert sha(g.read_bytes())=='03927425e622bff5aec80ce24f05f2070c7e9b8a1d0477ac5ba63f3b80894c72'
inputs={}
old_ids=set(range(5000))
seen=set()
def add(p,kind):
    raw=p.read_bytes()
    if p.is_relative_to(base):label=str(p.relative_to(base))
    else:label=str(p)
    inputs[label]=dict(sha256=sha(raw),kind=kind)
    if kind=='seed-ids':
        old_ids.update(map(int,raw.split()))
    elif kind=='input-sha':
        seen.update(raw.decode().split())
    else:
        assert kind=='meta'
        for r in csv.DictReader(raw.decode().splitlines()):
            s=r.get('seed','')
            if s.isdecimal():old_ids.add(int(s))
            for k in ('sha256','input_sha256','input_sha'):
                z=r.get(k,'')
                if len(z)==64:seen.add(z)
prior=old/'run/frozen'
for p,k in [(prior/'excluded-seeds.txt','seed-ids'),(prior/'excluded-input-hashes.txt','input-sha'),
            (prior/'generated.csv','meta'),(par/'run/k5-formal-probe-plan/solo.csv','meta')]:add(p,k)
for p in sorted((par/'run').glob('*/seeds.txt')):add(p,'seed-ids')
for p in sorted((par/'run').glob('*/meta.csv')):add(p,'meta')
old_formal=par/'official/formal-seeds.txt'
assert sha(old_formal.read_bytes())=='e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04'
add(old_formal,'seed-ids')
assert sha(q19.read_bytes())=='b8902bc1830f3bff76c29a93b4e51eec7310bd319875fa6f1b7a61343e6f2c97'
assert len(set(map(int,q19.read_bytes().split())))==256
# The only q19 input this program ever reads is the approved list of 256 IDs.
add(q19,'seed-ids')
assert all(int(z['seed']) in old_ids for z in rows(par/'run/k5-formal-probe-plan/solo.csv'))
out.mkdir(parents=True,exist_ok=False)
(out/'excluded-seeds.txt').write_text(''.join(f'{n}\n' for n in sorted(old_ids)))
(out/'excluded-input-hashes.txt').write_text(''.join(f'{s}\n' for s in sorted(seen)))
(out/'excluded-source-shas.json').write_text(json.dumps(inputs,indent=2,sort_keys=True)+'\n')
(out/'Q19-exclusion.txt').write_bytes(q19.read_bytes())
tag='AHC048/K6-q30opt-in/48-by-48-independent/20261217/v1'
prior_planned=[]
book={}
for s in spec:
    group=s['subgroup'];n=int(s['generated_candidates']);book[group]=[]
    for i in range(n):
        sd=int.from_bytes(sha256(f'{tag}/{group}/{i}'.encode()).digest()[:8],'big')
        m=dict(subgroup=group,ordinal=i,seed=sd,K=s['K'],T=s['T'],D=s['D'])
        prior_planned.append(m);book[group].append(m)
zz={int(x['seed']) for x in prior_planned}
assert len(prior_planned)==len(zz)==200 and not (zz&old_ids)
save(out/'all-seeds-predeclared.csv',prior_planned)
record=[];selected=[];rs=defaultdict(int)
clocks=[]
for rr in spec:
    group=rr['subgroup'];draft=book[group];vals=[r['seed'] for r in draft];elig=int(rr['eligibility']=='active')
    K,T,D=(rr[k] for k in ('K','T','D'))
    d=out/'generated'/group;d.mkdir(parents=True)
    (d/'seeds.txt').write_text(''.join(f'{i}\n' for i in vals))
    args=[g,d/'seeds.txt','-d',d/'in','-v','--K',K]
    if T:args+=['--T',T]
    if D:args+=['--D',D]
    z=subprocess.run(args,check=True,capture_output=True)
    (d/'official-gen.csv').write_bytes(z.stdout)
    meta=rows(d/'official-gen.csv')
    assert [int(x['seed']) for x in meta]==vals
    local=[]
    for r in meta:
        f=d/'in'/(r['file']+'.txt');x=f.read_bytes();u=sha(x)
        n,k,h,t,c=map(int,x.splitlines()[0].split())
        assert n==20 and h==1000 and k==int(K) and t==int(r['T']) and c==int(r['D'])
        assert (not T or t==int(T)) and (not D or c==int(D))
        assert u not in seen;seen.add(u)
        v=dict(K=k,T=t,D=c,seed=int(r['seed']),sha256=u,input_path=str(f.relative_to(out)),subgroup=group)
        local.append(v)
    good=[v for v in local if v['T']>=16006] if group=='ordinary-k6' else local.copy()
    need=int(rr['selected'])
    if len(good)<need:
        save(out/'incomplete-group.csv',local)
        raise SystemExit('insufficient natural pool: do not extend pool or start measuring')
    take={v['seed'] for v in good[:need]}
    for i,v in enumerate(local):
        selected_flag=int(v['seed'] in take);record.append(dict(v,selected=selected_flag))
        if not selected_flag:continue
        lay=rr['stratum'];j=rs[lay];rs[lay]+=1
        assert elig==(v['K']==6 and v['T']>=16006)
        if elig:
            a='ABD';rot=j%3;order=a[rot:]+a[:rot]
        else:
            a=['A1','D1','A2','D2']
            if (j//4)%2:a=list(reversed(a))
            rot=j%4;order=a[rot:]+a[:rot]
        shape={'ordinary-k6':'app','highD-k6-boundary':'app','k4-12004':'off-default','k5-14005':'off-default',
            'k6-16005':'off-cli','k8-32000':'off-cli'}
        clock=shape.get(group,'') if i==0 else ''
        # Natural may begin after some T<16006 candidate IDs; its first selected
        # row (not the raw first row) is the fixed clock diagnostic.
        if group=='ordinary-k6':clock='app' if j==0 else ''
        case=f'{lay}-{j:02d}'
        if clock:clocks.append(case)
        selected.append(dict(case=case,**v,layer=lay,eligible=elig,live_order=' '.join(order),logical_clock=clock))
assert len(record)==200 and len(selected)==96
assert rs=={'natural':24,'boundary':12,'highD':12,'old-k4-active':12,'old-k5-active':12,
           'threshold-and-short':12,'largeK-long':12}
assert len(clocks)==6 and sum(r['logical_clock']=='off-default' for r in selected)==2
save(out/'generated.csv',record);save(out/'selected.csv',selected)
for layer in rs:
    q=[z for z in selected if z['layer']==layer]
    symbols='ABD' if q[0]['eligible'] else ('A1','A2','D1','D2')
    assert all(sum(d['live_order'].split()[i]==z for d in q)==len(q)//len(symbols)
               for z in symbols for i in range(len(symbols)))
print('wide frozen 200/96, 48 applicable, 48 off; previous IDs',len(old_ids),'q19 added 256; clocks',clocks)
