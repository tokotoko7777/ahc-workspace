"""Verify the compact official result on the public 1,299 x 3,000 numeric matrix.
It does not execute a solver or read a participant's code.
"""
from pathlib import Path
import argparse,array,csv,hashlib,json,collections
from decimal import Decimal,ROUND_HALF_UP as half
p=argparse.ArgumentParser()
p.add_argument('numeric',type=Path);p.add_argument('audit',nargs='?',type=Path,default=Path('authentic/audit'))
x=p.parse_args()
SHA=dict(seeds="e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618",
 input="aa651d583fb5c8ade1fee0bbf1a9715fee97ec3c4711c8c10c89502556f3bdf2",
 result="126880ede7e13358d79d5217c5c0fbcbd0d069bed868af1df62a3a93c38dcaaf")
for k,v in SHA.items():assert hashlib.sha256((x.numeric/k).read_bytes()).hexdigest()==v
with (x.numeric/'result').open() as f:
    it=csv.reader(f)
    assert next(it)[:2]==['min','1000000000']
    people={k:array.array('q',map(int,r)) for k,*r in it}
    assert len(people)==1299 and all(len(v)==3000 for v in people.values())
rows=[r for p in sorted(x.audit.glob('cases-*.csv')) for r in csv.DictReader(p.open())]
meta=list(csv.DictReader((x.numeric/'input').open()))
seed=(x.numeric/'seeds').read_text().splitlines()
assert len(meta)==len(seed)==len(rows)==3000
num=10**9
def pt(d,c):return (2*num*d+c)//(2*c) if c>0 else 0
def dec(d,c):return int((Decimal(num)*d/c).to_integral_value(rounding=half)) if c>0 else 0
tot={k:collections.Counter() for k in ('candidate','incumbent','common_candidate','common_incumbent','candidate_fixed_archive')}
r0=json.loads((x.audit/'summary.json').read_text())
duel=collections.Counter()
raw0=0;raw1=0;wmax=0
for i,(z,j,se) in enumerate(zip(rows,meta,seed,strict=True)):
    assert z['file']==j['file']==f"{i:04d}" and z['seed']==j['seed']==se
    assert all(z[f.lower()]==j[f] for f in ('M','L','Q','W'))
    assert int(z['exact_small'])+int(z['subset_small'])==int(z['eligible_small']) and int(z['queries'])<=400
    assert 0<float(z['wall'])<2;wmax=max(wmax,float(z['wall']))
    A=int(z['incumbent']);B=int(z['candidate']);N=people['nikaj'][i]
    D=min(c for r in people.values() if (c:=r[i])>0)
    assert A>0 and B>0 and int(z['archive_best'])==D and int(z['nikaj_raw'])==N
    U=min(D,A);V=min(D,B);W=min(U,V)
    assert tuple(map(int,[z[k] for k in ['incumbent_basis','candidate_basis','mutual_basis']]))==(U,V,W)
    assert int(z['candidate_points'])==pt(V,B)==dec(V,B)
    assert int(z['incumbent_points'])==pt(U,A)==dec(U,A)
    assert int(z['nikaj_at_candidate_points'])==pt(V,N)==dec(V,N)
    raw0+=A;raw1+=B;duel['wins' if B<A else 'losses' if B>A else 'ties']+=1
    for tag,d,c in [('candidate',V,B),('incumbent',U,A),('common_candidate',W,B),('common_incumbent',W,A),('candidate_fixed_archive',D,B)]:
        tot[tag]['candidate@']=tot[tag]['candidate@']+pt(d,c)
        for person,r in people.items():tot[tag][person]+=pt(d,r[i])
assert r0['raw_incumbent']==raw0 and r0['raw_candidate']==raw1 and r0['wtl_raw']==duel and r0['max_wall']==wmax
for tag,T in tot.items():
    remaining=T.pop('candidate@')
    assert 1+sum(v>remaining for v in T.values())==r0[tag]['rank_eq']
    assert remaining==r0[tag]['score'] and T['nikaj']==r0[tag]['nikaj']
    assert T['nikaj']==max(T.values())
print(x.audit,'verified 3,000 input identities and rows, 1,299 historical rankings, integer and Decimal rounding. Candidate rank equivalent',r0['candidate']['rank_eq'])
