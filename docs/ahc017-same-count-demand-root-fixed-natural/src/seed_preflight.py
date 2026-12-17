"""Confirm only public/our own seed identities; no score or input reading."""
from pathlib import Path
import csv,hashlib,json,sys
p=Path(sys.argv[1]).resolve();ws=p.parent
reg=p/'protocol/LATEST_SEEDS.json'
d=json.loads((p/'protocol/DESIGN.json').read_bytes())
r=json.loads((p/'protocol/REMOTE_REGISTRY.json').read_bytes())
reserved=d['fresh_natural_ids']+d['metadata_only_capacity_pool_ids']
assert len(set(reserved))==10
seen=set(map(int,[*(r['ar'] or ()),*(r['br'] or ())]));receipts={}
roots=[x for x in ws.glob('ahc017_*') if x.is_dir() and x.name not in ('ahc017_repo',p.name)]
candidates=[ws/'ahc017_cut_holes_20261216/official/seeds']
for root in roots:
    for q in root.rglob('*'):
        if not q.is_file() or q.stat().st_size>3_000_000 or any(t in q.parts for t in ('.git','.cache','formal-state','formal-live')):continue
        if 'seed' in q.name and q.suffix=='.txt':candidates.append(q)
        if q.suffix=='.csv' and any(a in q.stem for a in ('manifest','population','metadata','root-seed','gen-meta')):candidates.append(q)
for q in sorted(set(candidates)):
    buf=q.read_bytes()
    if q.suffix=='.csv':
        with q.open(newline='') as f:
            rd=csv.DictReader(f)
            seed=[int(v['seed']) for v in rd if v.get('seed','').isdigit()] if 'seed' in (rd.fieldnames or []) else []
    else:
        z=buf.split();seed=list(map(int,z)) if z and all(a.isdigit() for a in z) else []
    if seed:
        seen.update(seed);receipts[str(q.relative_to(ws))]=hashlib.sha256(buf).hexdigest()
x=sorted(set(reserved)&seen)
assert len(seen)>=16654 and not x,(len(seen),x)
z=dict(phase='metadata only',seen_count=len(seen),intersection=x,registry_sources=receipts,pinned_research_head=r['ref'],
      registered_seed_ids=reserved,registered_seed_file_sha=hashlib.sha256(''.join(f'{a}\n' for a in reserved).encode()).hexdigest(),
      forecast_or_input_read=False)
with reg.open('x') as f:json.dump(z,f,indent=2);f.write('\n')
print('seed identity guard',len(seen),'from',len(receipts),'unchanged ids',len(reserved),'overlap',len(x))
