#!/usr/bin/env python3
"""Paired estimates on untouched generated games, not independent turns."""
import argparse,csv,collections,json,random
from pathlib import Path
from statistics import median

def load(paths):
    records=collections.defaultdict(dict)
    for p in paths:
        for r in csv.DictReader(p.open()):
            k=r['seed'];a=r['arm']
            assert k not in records[a]
            records[a][k]=r
    return records

def cohort(p,stem):
    records=load(sorted(p.glob(stem+'-[0-9].csv')))
    ref=records['incumbent']
    result={}
    for a,g in records.items():
        n=len(g);assert len(ref)==n and set(ref)==set(g)
        def compare(b):
            if b not in records:return {}
            d=[int(x['score'])-int(records[b][i]['score']) for i,x in g.items()]
            return dict(delta=sum(d),wins=sum(j>0 for j in d),ties=sum(j==0 for j in d),
                      losses=sum(j<0 for j in d),median=median(d),pessimistic=min(d),optimistic=max(d))
        t=[float(x['wall']) for x in g.values()]
        result[a]=dict(cases=n,total=sum(int(x['score']) for x in g.values()),median_wall=median(t),max_wall=max(t),
                       old=compare('incumbent'),extra=compare('control'))
        result[a]['environments']={}
        for property in ('M','U'):
            values=sorted({int(x[property]) for x in g.values()})
            result[a]['environments'][property]={}
            for v in values:
                zz=[(k,r) for k,r in g.items() if int(r[property])==v]
                ds=[int(r['score'])-int(ref[k]['score']) for k,r in zz]
                result[a]['environments'][property][v]=dict(n=len(zz),delta=sum(ds),wins=sum(x>0 for x in ds))
    return result

def calibration(f):
    arms=collections.defaultdict(lambda:collections.defaultdict(dict))
    for r in csv.DictReader(f.open()):
        arms[r['arm']][r['seed']][int(r['period'])]={
            k:float(r[k]) for k in ('observations','nll','brier','top_hits')}
    keys=list(sorted(arms['old']));n=len(keys)
    aa={name:{i:[sum(d[i][x] for d in games.values()) for x in ('observations','nll','brier','top_hits')]
          for i in range(3)} for name,games in arms.items()}
    def estimates(key):
        seq=[(sum(arms['old'][k][j][key]-arms['adaptive'][k][j][key] for j in range(3)),
              sum(arms['old'][k][j]['observations'] for j in range(3))) for k in keys]
        actual=sum(x for x,_ in seq)/sum(y for _,y in seq)
        rng=random.Random(611061)
        boot=[]
        for _ in range(10000):
            q=rng.choices(seq,k=n)
            boot.append(sum(a for a,_ in q)/sum(b for _,b in q))
        boot.sort()
        return {'old_minus_adaptive':actual,'by_game_95pct_bootstrap':[boot[250],boot[9749]]}
    return {'games':n,'phase':aa,'log_loss':estimates('nll'),'brier':estimates('brier')}

def main():
    q=argparse.ArgumentParser();q.add_argument('directory',type=Path);a=q.parse_args();p=a.directory
    outputs={stem:cohort(p,stem) for stem in ('held','extra','strata1','strata4','strata5')
             if list(p.glob(stem+'-[0-9].csv'))}
    outputs['calibration']={s:calibration(p/(s+'-calibration.csv')) for s in ('pilot','held')}
    (p/'local-summary.json').write_text(json.dumps(outputs,indent=2)+'\n')
    for k,x in outputs.items():
        if k=='calibration':print(k, x)
        else: print(k,{a:(v['cases'],v['total'],v['old']['wins']) for a,v in x.items()})
if __name__=='__main__':main()
