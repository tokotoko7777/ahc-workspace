#!/usr/bin/env python3
"""Post-gate only. Compare one new arm on the original corpus using a shared denominator."""
from collections import defaultdict
from pathlib import Path
from array import array
import argparse,hashlib,json,csv
K=10**9
def points(v,d):
    assert v>=0 and d>0
    return (2*K*v+d)//(2*d)
def other(v,d):
    x,y=divmod(K*v,d)
    return x+int(y*2>=d)
def aggregate(scores,maxima):
    return sum(points(x,y) for x,y in zip(scores,maxima,strict=True))
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
sha256={
 'seeds':'24432b101519407fc0e5c2f92f3b939089115b79fd2e71ab3ee737ebc53e0601',
 'metadata':'4d0ae86fb6a35f0ec06d94ba2d6126a19958ac85e4a44d752eac15a91cf89efa',
 'historical':'aeb7fcde7cfd8ec5437fd4290ab3ed7e33c584e8a207281936b84ecbfeed41cf',
 'rank':'f4a9a7e01e9cfeee90551a337562497159486ca5fc6fff5cb9a08f589ce5d9d9'}
def main():
 p=argparse.ArgumentParser()
 for k in ('gate','freeze','sources','previous','runs','out'):p.add_argument(k,type=Path)
 a=p.parse_args()
 gate=json.loads(a.gate.read_text())
 assert gate['passed'] and all(gate['checks'].values())
 freeze=json.loads(a.freeze.read_text())
 for name,h in sha256.items():assert sha(a.sources/name)==h
 metadata=list(csv.DictReader((a.sources/'metadata').open()))
 seeds=(a.sources/'seeds').read_text().splitlines()
 assert len(seeds)==len(set(seeds))==len(metadata)==3000
 assert [v['seed'] for v in metadata]==seeds
 auth={}
 for f in sorted(a.previous.glob('cases-*.csv')):
    for r in csv.DictReader(f.open()):
        assert r['seed'] not in auth
        auth[r['seed']]=r
 assert set(auth)==set(seeds)
 prior=['incumbent','control','prefix','adaptive','static','candidate_revisit']
 before={k:[int(auth[s][k]) for s in seeds] for k in prior}
 oldmax=[int(auth[s]['common_best']) for s in seeds]
 historical={}
 with (a.sources/'historical').open() as f:
    rows=csv.reader(f)
    assert next(rows)[:2]==['max',str(K)]
    for person,*v in rows:
        assert len(v)==3000 and person not in historical
        historical[person]=array('i',(max(0,int(x)) for x in v))
 assert len(historical)==1171
 archive=[max(col) for col in zip(*historical.values(),strict=True)]
 assert aggregate(historical['cuthbert'],archive)==2424667397941
 original=sorted(json.loads((a.sources/'rank').read_text()),key=lambda v:v['Place'])
 assert original[0]['UserScreenName']=='cuthbert'
 assert oldmax==[max(c) for c in zip(archive,*before.values(),strict=True)]
 assert aggregate(historical['cuthbert'],oldmax)==2424026986327
 assert aggregate(before['candidate_revisit'],oldmax)==1725773248502
 fresh={}
 for f in sorted(a.runs.glob('*/cases.csv')):
    run=json.loads(f.with_name('meta.json').read_text())
    assert run['tester']==freeze['tester'] and run['arms']=={'candidate':freeze['binaries']['candidate']}
    assert run['locked'] and len(run['cpu'])==1
    assert run['runner']==freeze['inputs']['bench.py'] and run['replay']==freeze['inputs']['replay.py']
    assert run['inputs']==sha(a.runs.parent/'inputs'/'authentic'/'meta.csv')
    for r in csv.DictReader(f.open()):
        assert r['arm']=='candidate' and r['rep']=='0' and 0<float(r['wall'])<1.70
        assert r['seed'] not in fresh
        fresh[r['seed']]=r
 assert set(fresh)==set(auth)
 inputs=list(csv.DictReader((a.runs.parent/'inputs'/'authentic'/'meta.csv').open()))
 assert len(inputs)==3000
 for i,(s,m,inp) in enumerate(zip(seeds,metadata,inputs,strict=True)):
    assert all(src[k]==m[k] for k in ('seed','M','U') for src in (auth[s],fresh[s],inp))
    assert inp['sha256']==auth[s]['input_sha']
    assert inp['file']==m['file']==fresh[s]['file']==f'{i:04}'
    assert auth[s]['case']==m['file']
 new=[int(fresh[s]['score']) for s in seeds]
 protected=[s for s in seeds if int(auth[s]['M'])==2]
 identical=sum(fresh[s]['moves']==auth[s]['candidate_revisit_trace_sha'] for s in protected)
 both=[max(y,x) for x,y in zip(new,oldmax)]
 rank=sorted(((aggregate(v,both),k) for k,v in historical.items()),reverse=True)
 totals={k:aggregate(v,both) for k,v in before.items()}
 totals['candidate']=aggregate(new,both)
 totals['cuthbert']=aggregate(historical['cuthbert'],both)
 assert totals['candidate']==sum(other(x,d) for x,d in zip(new,both))
 assert totals['cuthbert']==sum(other(x,d) for x,d in zip(historical['cuthbert'],both))
 report={'verified_standings':len(rank),'two_count':len(protected),'two_trace_equal':identical,'official_arms':totals,'new_maxima':sum(a>b for a,b in zip(new,oldmax)),
         'updated_reference_top':rank[:3],'rank_equivalent':1+sum(x>totals['candidate'] for x,_ in rank),
         'ties':sum(x==totals['candidate'] for x,_ in rank),'strict_win':totals['candidate']>rank[0][0],
         'maximum_wall':max(float(r['wall']) for r in fresh.values()),'frozen_sha256':freeze['inputs']['candidate.cpp']}
 a.out.mkdir(parents=True,exist_ok=True)
 for k in range(0,len(seeds),200):
    with (a.out/f'candidate-{k//200:02}.csv').open('w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow('file seed M U old new oldD commonD cuthbert t moves'.split())
        for i in range(k,min(len(seeds),k+200)):
            s=seeds[i];r=fresh[s]
            w.writerow((r['file'],s,r['M'],r['U'],before['candidate_revisit'][i],new[i],oldmax[i],both[i],historical['cuthbert'][i],r['wall'],r['moves']))
 (a.out/'summary.json').write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps(report,indent=2))
if __name__=='__main__':main()
