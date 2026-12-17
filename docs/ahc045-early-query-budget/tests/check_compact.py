"""Recalculate ranking from the checked-in official per-case absolute results. No solver runs."""
from pathlib import Path
import argparse,csv,json,hashlib
from array import array
from decimal import Decimal,ROUND_HALF_UP
from collections import Counter
p=argparse.ArgumentParser()
p.add_argument('public_numeric',type=Path,help='directory containing seeds, input, result')
p.add_argument('audit',nargs='?',default=Path('authentic/audit'),type=Path)
a=p.parse_args();d=a.public_numeric
for name,known in {'seeds':'e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618','input':'aa651d583fb5c8ade1fee0bbf1a9715fee97ec3c4711c8c10c89502556f3bdf2','result':'126880ede7e13358d79d5217c5c0fbcbd0d069bed868af1df62a3a93c38dcaaf'}.items():
    assert hashlib.sha256((d/name).read_bytes()).hexdigest()==known
with (d/'result').open() as f:
    z=csv.reader(f);assert next(z)[:2]==['min','1000000000']
    old={name:array('q',map(int,x)) for name,*x in z}
assert len(old)==1299 and all(len(v)==3000 for v in old.values())
M=10**9
def pts(c,s):return (2*M*c+s)//(2*s) if s>0 else 0
def dec(c,s):return int((Decimal(c)*M/s).to_integral_value(rounding=ROUND_HALF_UP)) if s>0 else 0
rows=[r for p in sorted(a.audit.glob('cases-*.csv')) for r in csv.DictReader(p.open())]
meta=list(csv.DictReader((d/'input').open()))
keys=(d/'seeds').read_text().splitlines()
diag=[r for p in sorted(a.audit.glob('diag-*.csv')) for r in csv.DictReader(p.open())]
assert len(rows)==len(diag)==len(meta)==len(keys)==3000
s=json.loads((a.audit/'summary.json').read_text())
totals=Counter();wlt=Counter();counts=Counter()
for i,(r,h,o,seed) in enumerate(zip(rows,diag,meta,keys)):
    assert r['file']==h['file']==o['file']==f'{i:04d}' and r['seed']==o['seed']==seed
    for v in ('M','Q','L','W'):assert r[v.lower()]==o[v]
    assert int(r['queries'])<=400 and int(r['exact_small'])+int(r['subset_small'])==int(r['eligible_small'])
    assert float(r['wall'])<2
    c=int(r['candidate']);b=int(r['incumbent']);nik=old['nikaj'][i]
    assert c==int(h['new'])>0 and b==int(h['old'])>0
    wlt['wins' if c<b else 'ties' if c==b else 'losses']+=1
    orig=min(v[i] for v in old.values() if v[i]>0)
    u=min(orig,c);q=min(orig,b);z=min(u,q)
    assert int(r['archive_best'])==orig and int(r['nikaj_raw'])==nik
    assert int(r['mutual_basis'])==z and int(r['incumbent_basis'])==q and int(r['candidate_basis'])==u
    assert pts(u,c)==int(r['candidate_points'])==dec(u,c)
    assert pts(u,nik)==int(r['nikaj_at_candidate_points'])==dec(u,nik)
    assert pts(q,b)==int(r['incumbent_points'])==dec(q,b)
    assert int(h['points'])==pts(z,c)-pts(z,b)
    for tag,who,n in [('candidate',c,u),('incumbent',b,q),('common_candidate',c,z),('common_incumbent',b,z)]:
        counts[tag]+=pts(n,who);counts[tag+'-leader']+=pts(n,nik)
    for player,v in old.items():totals[player]+=pts(u,v[i])
for key in ['candidate','incumbent','common_candidate','common_incumbent']:
    assert counts[key]==s[key]['score'] and counts[key+'-leader']==s[key]['nikaj']
assert 1+sum(score>counts['candidate'] for score in totals.values())==s['candidate']['rank_eq']
assert totals.most_common(1)[0][0]=='nikaj'
assert wlt==Counter(s['wtl_raw'])
print('3,000 cases, 1,299 numerical records, two independent roundings, paired totals and rank verified.',s['candidate']['rank_eq'])
