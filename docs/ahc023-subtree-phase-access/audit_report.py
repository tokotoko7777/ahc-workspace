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

def main():
    p=argparse.ArgumentParser()
    p.add_argument('official',type=Path)
    p.add_argument('runs',type=Path)
    p.add_argument('out',type=Path)
    a=p.parse_args()
    official,leader,maximum,totals=verify_official(a.official)
    files=list(a.runs.glob('base-*.csv'))+list(a.runs.glob('cand-*.csv'))
    vals={}
    for path in sorted(files):
        with path.open() as f:
            for r in csv.DictReader(f):
                i=int(r['index']); key=(i,r['arm'])
                assert key not in vals
                assert int(r['seed'])==int(official[i]['seed'])
                assert int(r['score'])==25*int(r['area']) and float(r['seconds'])<2
                vals[key]=r
    arms=('closed','phase','incumbent','frozen')
    assert len(vals)==2000*len(arms),len(vals)
    a.out.mkdir(parents=True,exist_ok=True)
    report={'official_first':totals[:3],'historical_participants':len(totals),'cases':len(official)}
    for arm in arms:
        rr=[vals[i,arm] for i in range(2000)]
        ss=[int(r['score']) for r in rr]; tt=[float(r['seconds']) for r in rr]
        ds=[x-y for x,y in zip(ss,leader,strict=True)]
        vs=[x-int(vals[i,'incumbent']['score']) for i,x in enumerate(ss)]
        total=sum(ss)
        report[arm]={'score':total,'winner_gap':total-totals[0][0],
                     'historical_place_if_inserted':1+sum(x>total for x,k in totals),
                     'win_tie_loss_to_winner':[sum(x>0 for x in ds),sum(x==0 for x in ds),sum(x<0 for x in ds)],
                     'win_tie_loss_to_incumbent':[sum(x>0 for x in vs),sum(x==0 for x in vs),sum(x<0 for x in vs)],
                     'd':{str(k):sum(ss[i] for i,x in enumerate(official) if int(x['d'])==k) for k in range(1,5)},
                     'sum_second':round(sum(tt),6),'median_second':median(tt),'maximum_second':max(tt)}
    assert report['closed']['score']==1100483250,report['closed']
    names=['file','seed','d','crop_area','winner','official_case_max','input_sha256']+list(arms)+['frozen_wall_s']
    width=160
    for i in range(0,2000,width):
        with (a.out/f'cases-{i//width:02}.csv').open('w',newline='') as f:
            wr=csv.DictWriter(f,fieldnames=names,lineterminator='\n');wr.writeheader()
            if 'in' in {q.name for q in a.runs.iterdir()}:
                assert (a.runs/'in').is_dir()
            for j in range(i,min(i+width,2000)):
                x=official[j]
                hs={vals[j,k]['input_sha256'] for k in arms}
                assert len(hs)==1
                generated=(a.runs/'in'/f'{j:04}.txt').read_bytes()
                c=generated.split()
                h=int(c[1])
                raw=list(map(int,c[3+2*h:]))
                assert len(raw)==2*int(raw[0])+1
                area=sum(d-s+1 for s,d in zip(raw[1::2],raw[2::2],strict=True))
                assert str(area)==x['L'] and hs=={hashlib.sha256(generated).hexdigest()}
                wr.writerow(dict(file=x['file'],seed=x['seed'],d=x['d'],crop_area=area,
                                 winner=leader[j],official_case_max=maximum[j],input_sha256=hs.pop(),
                                 frozen_wall_s=vals[j,'frozen']['seconds'],
                                 **{k:vals[j,k]['score'] for k in arms}))
    (a.out/'summary.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
    print(json.dumps(report,ensure_ascii=False,indent=2))
if __name__=='__main__':main()
