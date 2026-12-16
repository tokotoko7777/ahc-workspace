#!/usr/bin/env python3
"""Compare raw sums on official AHC023 files without reading any submission code."""
import argparse, csv, collections, hashlib, json
from pathlib import Path
from statistics import median

EXPECTED={
 'system-seeds.txt':'0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32',
 'input':'de78cad24af836d7727a489f960bbca2936037a2e36488ef76bbda4a7d49f49a',
 'result':'34fbe2ecf682d2d6bc6472dff1e636911bca02cd937f627db678ca1cf53acd00',
}

def verify_official(data):
    for f,key in EXPECTED.items():assert hashlib.sha256((data/f).read_bytes()).hexdigest()==key,f
    official=list(csv.DictReader((data/'input').open()))
    seeds=list(map(int,(data/'system-seeds.txt').read_text().split()))
    assert len(official)==len(seeds)==len(set(seeds))==2000
    for i,row in enumerate(official):
        assert row['file']==f'{i:04}' and int(row['seed'])==seeds[i] and int(row['d'])==1+seeds[i]%4
    with (data/'result').open() as f:
        raw=csv.reader(f); assert next(raw)[0]=='raw'
        scores={r[0]:[max(int(x),0) for x in r[1:]] for r in raw}
    assert all(len(x)==2000 for x in scores.values())
    totals=sorted(((sum(x),k) for k,x in scores.items()),reverse=True)
    assert totals[0]==(1782120500,'sugim48') and len(scores)==909
    if (data/'ranks.json').is_file():
        meta=sorted(json.loads((data/'ranks.json').read_text()),key=lambda r:r['Place'])
        assert [k for _,k in totals[:3]]==[r['UserScreenName'] for r in meta[:3]]
    percase=[max(x) for x in zip(*scores.values())]
    return official, scores[totals[0][1]], percase, totals

def allrows(paths,key):
    out={}
    for p in sorted(paths):
        for r in csv.DictReader(p.open()):
            i=int(r[key])
            assert i not in out
            out[i]=r
    assert set(out)==set(range(2000)),len(out)
    return out

def compare(x,y):
    d=[a-b for a,b in zip(x,y,strict=True)]
    return [sum(i>0 for i in d),sum(i==0 for i in d),sum(i<0 for i in d)]

def main():
    a=argparse.ArgumentParser()
    for k in ('official','old_ledger','inputs','runs','out'):
        a.add_argument(k,type=Path)
    a=a.parse_args()
    official,leader,maximum,totals=verify_official(a.official)
    prior=allrows(a.old_ledger.glob('cases-*.csv'),'file')
    trial=allrows(a.runs.glob('audit-*.csv'),'index')
    rows=[]
    for i,(spec,known) in enumerate(zip(official,leader,strict=True)):
        p,q=prior[i],trial[i]
        case=(a.inputs/f'{i:04}.txt').read_bytes()
        columns=case.split();h=int(columns[1])
        crops=list(map(int,columns[3+2*h:]));assert int(crops[0])*2+1==len(crops)
        value=sum(d-s+1 for s,d in zip(crops[1::2],crops[2::2],strict=True))
        sha=hashlib.sha256(case).hexdigest()
        assert p['seed']==q['seed']==spec['seed'] and p['d']==spec['d'] and sha==p['input_sha256']==q['input_sha256']
        assert value==int(spec['L'])==int(p['crop_area'])
        assert known==int(p['winner']) and int(q['score'])==25*int(q['area']) and float(q['seconds'])<2
        rows.append(dict(file=f'{i:04}',seed=spec['seed'],d=spec['d'],crop_area=value,input_sha256=sha,
                         output_sha256=q['output_sha256'],winner=known,case_max=maximum[i],
                         prior=int(p['frozen']),candidate=int(q['score']),wall_s=q['seconds']))
    old=[x['prior'] for x in rows];new=[x['candidate'] for x in rows]
    assert sum(old)==1590450800
    def describe(arm,vals):
        d={}
        for k in range(1,5):
            pair=[(v,r['winner']) for v,r in zip(vals,rows,strict=True) if int(r['d'])==k]
            d[k]={'cases':len(pair),'ours':sum(x for x,_ in pair),'winner':sum(y for _,y in pair)}
        total=sum(vals)
        return {'total': total,'gap_to_winner':totals[0][0]-total,'equiv_place':1+sum(x>total for x,name in totals),
                'wtl_vs_winner':compare(vals,leader),'by_d':d}
    stats={'participants':len(totals),'cases':len(rows),'official_top3':totals[:3],
           'prior':describe('prior',old),'candidate':describe('candidate',new),
           'candidate_wtl_vs_prior':compare(new,old),'candidate_delta':sum(new)-sum(old),
           'candidate_max_wall_s':max(float(r['wall_s']) for r in rows),
           'candidate_median_wall_s':median(float(r['wall_s']) for r in rows)}
    a.out.mkdir(parents=True,exist_ok=True)
    for i in range(0,2000,160):
        with (a.out/f'cases-{i//160:02}.csv').open('w',newline='') as f:
            w=csv.DictWriter(f,list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows[i:i+160])
    (a.out/'summary.json').write_text(json.dumps(stats,indent=2)+'\n')
    print(json.dumps(stats,indent=2))
if __name__=='__main__':main()
