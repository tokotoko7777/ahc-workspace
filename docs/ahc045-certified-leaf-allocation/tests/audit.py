#!/usr/bin/env python3
"""Reconstruct the archive and all comparison scores under explicit common bases."""
from array import array
from decimal import Decimal, ROUND_HALF_UP
import argparse, csv, hashlib,json,collections
from pathlib import Path
from statistics import median

COUNT=3000
COEF=10**9
HASHES={
 "seeds":"e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618",
 "input":"aa651d583fb5c8ade1fee0bbf1a9715fee97ec3c4711c8c10c89502556f3bdf2",
 "result":"126880ede7e13358d79d5217c5c0fbcbd0d069bed868af1df62a3a93c38dcaaf",
}

def pts(best,s):
    return (2*COEF*best+s)//(2*s) if s>0 else 0

def official(data):
    for f,key in HASHES.items():assert hashlib.sha256((data/f).read_bytes()).hexdigest()==key,f
    table=list(csv.DictReader((data/'input').open()))
    seeds=(data/'seeds').read_text().splitlines()
    assert len(seeds)==len(set(seeds))==len(table)==COUNT
    assert all(r['file']==f'{i:04}' and r['seed']==s for i,(r,s) in enumerate(zip(table,seeds)))
    with (data/'result').open() as f:
        inp=csv.reader(f);assert next(inp)[:2]==['min',str(COEF)]
        contestants={}
        for name,*rr in inp:
            assert len(rr)==COUNT and name not in contestants
            contestants[name]=array('q',map(int,rr))
    assert len(contestants)==1299
    return table,contestants

def rank(contestants,all_mins,arms):
    hist=sorted([(sum(pts(q,s) for q,s in zip(all_mins,v,strict=True)),u) for u,v in contestants.items()],reverse=True)
    scores={arm:sum(pts(q,s) for q,s in zip(all_mins,x,strict=True)) for arm,x in arms.items()}
    return {'historical_leaders':hist[:3],'historical_winner_nikaj':next(s for s,name in hist if name=='nikaj'),
            'arm_scores':scores,
            'ranks_among_historical':{a:1+sum(s>x for s,_ in hist) for a,x in scores.items()},
            'ties_among_historical':{a:sum(s==x for s,_ in hist) for a,x in scores.items()}}

def main():
    p=argparse.ArgumentParser()
    for k in ('official','inputs','records','prior','out'):p.add_argument(k,type=Path)
    a=p.parse_args()
    table,contestants=official(a.official)
    archive=[min(x for x in z if x>0) for z in zip(*contestants.values(),strict=True)]
    previous={}
    for f in sorted(a.prior.glob('cases-*.csv')):
        for r in csv.DictReader(f.open()):
            i=int(r['file']);assert i not in previous
            previous[i]=r
    assert len(previous)==COUNT
    trial={}
    for f in sorted(a.records.glob('formal-*.csv')):
        for r in csv.DictReader(f.open()):
            i=int(r['file']);assert i not in trial and r['arm']=='candidate'
            trial[i]=r
    assert len(trial)==COUNT
    for i,r in enumerate(table):
        case=(a.inputs/(r['file']+'.txt')).read_bytes()
        assert previous[i]['seed']==r['seed']==trial[i]['seed']
        assert hashlib.sha256(case).hexdigest()==previous[i]['input_sha']==trial[i]['input_sha']
        assert tuple(map(int,case.split(maxsplit=5)[:5]))==tuple(int(r[q]) for q in ('N','M','Q','L','W'))
        assert archive[i]==int(previous[i]['archive_best']) and contestants['nikaj'][i]==int(previous[i]['nikaj_raw'])
        assert trial[i]['exact_small']==trial[i]['eligible_small']
        assert 0<int(trial[i]['score']) and 0<=int(trial[i]['queries'])<=int(r['Q']) and float(trial[i]['wall'])<2
    vals={name:[int(previous[i][k]) for i in range(COUNT)] for name,k in
          [('old','old'),('certificate','certificate'),('group_before_query','group_before_query'),('refresh','strongest_prior'),('boundary','candidate')]}
    vals['candidate']=[int(trial[i]['score']) for i in range(COUNT)]
    fixed=rank(contestants,archive,vals)
    assert fixed['historical_leaders'][0]==(2988855588054,'nikaj')
    assert fixed['arm_scores']['boundary']==2047149121330
    if (a.official/'ranks').exists():
        assert hashlib.sha256((a.official/'ranks').read_bytes()).hexdigest()=='9d54ba41a47e2b7eddf950fa120841038021ecd5fbe455f5c47728213e98a2c6'
        old=sorted(json.loads((a.official/'ranks').read_text()),key=lambda r:r['Place'])
        assert [k for _,k in fixed['historical_leaders']]==[r['UserScreenName'] for r in old[:3]]
    shared=[min(z) for z in zip(archive,*vals.values(),strict=True)]
    common=fixed if archive==shared else rank(contestants,shared,vals)
    # Separately calculate each compared one's 3,000 rounded values using decimal.
    for name,scores in {k:vals[k] for k in ("boundary","candidate")}.items():
        point=[int((Decimal(q)*COEF/Decimal(v)).quantize(Decimal(1),rounding=ROUND_HALF_UP))
               for q,v in zip(shared,scores,strict=True)]
        assert all(p==pts(q,v) for p,q,v in zip(point,shared,scores,strict=True))
        assert sum(point)==common['arm_scores'][name]
    leader=list(contestants["nikaj"])
    check=[int((Decimal(q)*COEF/Decimal(v)).quantize(Decimal(1),rounding=ROUND_HALF_UP)) if v>0 else 0
           for q,v in zip(shared,leader,strict=True)]
    assert sum(check)==common['historical_winner_nikaj']
    info_gap=common['historical_winner_nikaj']-common['arm_scores']['candidate']
    def wtl(a,b):return [sum(x<y for x,y in zip(a,b)),sum(x==y for x,y in zip(a,b)),sum(x>y for x,y in zip(a,b))]
    info={'cases':COUNT,'archive_count':len(contestants),'fixed_archive':fixed,'common':common,
          'changed_case_minima':sum(x<y for x,y in zip(shared,archive)),'gap_to_winner':info_gap,
          'candidate_vs_prior':wtl(vals['candidate'],vals['boundary']),
          'candidate_vs_nikaj_comparable':wtl(
              [x for x,y in zip(vals['candidate'],leader,strict=True) if y>0],
              [y for y in leader if y>0]),
          'nikaj_nonpositive_archive_rows':sum(y<=0 for y in leader),
          'candidate_vs_nikaj_points_wtl':wtl(check,[pts(b,x) for b,x in zip(shared,vals['candidate'],strict=True)]),
          'absolute_totals':{k:sum(v) for k,v in vals.items()},
           'exact_small_total':sum(int(r['exact_small']) for r in trial.values()),
          'eligible_small_total':sum(int(r['eligible_small']) for r in trial.values()),
          'median_seconds':median(float(r['wall']) for r in trial.values()),
          'maximum_seconds':max(float(r['wall']) for r in trial.values()),
          'total_queries':sum(int(r['queries']) for r in trial.values()),
          'late_gain':sum(int(r['late_gain']) for r in trial.values()),
          'late_cases':sum(int(r['late_actions'])>0 for r in trial.values()),
          'late_actions':sum(int(r['late_actions']) for r in trial.values()),
          'late_ties':sum(int(r['late_ties']) for r in trial.values()),
          'late_larger':sum(int(r['late_larger']) for r in trial.values()),
          'max_raw_regression_pct':100*max((x-y)/y for x,y in zip(vals['candidate'],vals['boundary'],strict=True)),
          'max_raw_improvement_pct':100*max((y-x)/y for x,y in zip(vals['candidate'],vals['boundary'],strict=True))}
    def bins(key,cuts):
        result=[]
        for lo,hi in cuts:
            ids=[i for i,r in enumerate(table) if lo<=int(r[key])<=hi]
            p=[vals['boundary'][i] for i in ids];q=[vals['candidate'][i] for i in ids]
            result.append({'lo':lo,'hi':hi,'cases':len(ids),'prior':sum(p),'candidate':sum(q),
                           'wtl':wtl(q,p)})
        return result
    info['by_group_count']=bins('M',[(1,20),(21,100),(101,800)])
    info['by_query_size']=bins('L',[(3,6),(7,10),(11,15)])
    a.out.mkdir(parents=True,exist_ok=True)
    keys='file seed m q l w input_sha archive_best common_best nikaj_raw old certificate group_before_query refresh boundary candidate final_wall queries exact_small eligible_small late_gain late_actions late_ties late_larger output_sha'.split()
    for j in range(0,COUNT,160):
        with (a.out/f'cases-{j//160:02}.csv').open('w',newline='') as f:
            wr=csv.DictWriter(f,fieldnames=keys,lineterminator='\n');wr.writeheader()
            for i in range(j,min(COUNT,j+160)):
                r=trial[i]
                wr.writerow(dict(**{k:r[k] for k in keys[:7]},archive_best=archive[i],common_best=shared[i],nikaj_raw=contestants['nikaj'][i],
                                 **{k:v[i] for k,v in vals.items()},final_wall=r['wall'],queries=r['queries'],exact_small=r['exact_small'],eligible_small=r['eligible_small'],late_gain=r['late_gain'],late_actions=r['late_actions'],late_ties=r['late_ties'],late_larger=r['late_larger'],output_sha=r['output_sha']))
    (a.out/'summary.json').write_text(json.dumps(info,indent=2)+'\n')
    print(json.dumps(info,indent=2))
if __name__=='__main__':main()
