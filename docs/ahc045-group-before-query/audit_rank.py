#!/usr/bin/env python3
"""Reconstruct the archive and all comparison scores under explicit common bases."""
from array import array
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
    p.add_argument('official',type=Path);p.add_argument('runs',type=Path);p.add_argument('output',type=Path)
    p.add_argument('--arms',nargs='+',default=['old','incumbent','frozen'])
    q=p.parse_args()
    A=q.arms
    table,contestants=official(q.official)
    meta=list(csv.DictReader((q.runs/'meta.csv').open()))
    assert meta==table
    index={}
    for pathname in sorted(q.runs.glob('base-*.csv'))+sorted(q.runs.glob('cand-*.csv')):
        for r in csv.DictReader(pathname.open()):
            if r['arm'] not in A:continue
            i=int(r['file']);a=r['arm']
            assert (i,a) not in index
            assert r['seed']==table[i]['seed'] and float(r['wall'])<2 and int(r['score'])>0
            index[i,a]=r
    assert len(index)==COUNT*len(A),(len(index),A)
    absolute={a:[int(index[i,a]['score']) for i in range(COUNT)] for a in A}
    fixed=[min(s for s in col if s>0) for col in zip(*contestants.values())]
    base=rank(contestants,fixed,absolute)
    assert base['historical_leaders'][0]==(2988855588054,'nikaj')
    assert sum(absolute['old'])==764179938 and base['arm_scores']['old']==1809922568865
    if (q.official/'ranks').is_file():
        ranks=sorted(json.loads((q.official/'ranks').read_text()),key=lambda r:r['Place'])
        assert [u for _,u in base['historical_leaders']]==[r['UserScreenName'] for r in ranks[:3]]
    common=[min(z) for z in zip(fixed,*absolute.values(),strict=True)]
    updated=base if common==fixed else rank(contestants,common,absolute)
    report={'cases':COUNT,'archive_count':len(contestants),'fixed_archive':base,'common':updated,
            'changed_case_minima':sum(p<o for p,o in zip(common,fixed)),
            'arm_new_best':{a:sum(x<y for x,y in zip(v,fixed)) for a,v in absolute.items()}}
    for a in A:
        v=absolute[a];inc=absolute['incumbent']
        wall=[float(index[i,a]['wall']) for i in range(COUNT)]
        qs=[int(index[i,a]['queries']) for i in range(COUNT)]
        report[a]=dict(raw_total=sum(v),wall_median=median(wall),wall_max=max(wall),queries=sum(qs),query_max=max(qs),
            win_tie_loss_vs_incumbent=[sum(s<t for s,t in zip(v,inc)),sum(s==t for s,t in zip(v,inc)),sum(s>t for s,t in zip(v,inc))],
            unchanged_groups_and_queries=sum(index[i,a]['decision_hash']==index[i,'incumbent']['decision_hash'] for i in range(COUNT)),
            win_tie_loss_vs_nikaj=[sum(s<t for s,t in zip(v,contestants['nikaj'])),sum(s==t for s,t in zip(v,contestants['nikaj'])),sum(s>t for s,t in zip(v,contestants['nikaj']))])
    q.output.mkdir(parents=True,exist_ok=True)
    keys=['file','seed','m','q','l','w','input_sha','archive_best','common_best','nikaj_raw']+A+['final_wall']
    for i in range(0,COUNT,160):
        with (q.output/f'cases-{i//160:02}.csv').open('w',newline='') as f:
            wr=csv.DictWriter(f,fieldnames=keys,lineterminator='\n');wr.writeheader()
            for j in range(i,min(COUNT,i+160)):
                r=index[j,A[-1]];row={k:r[k] for k in keys[:7]}
                assert all(index[j,a]['input_sha']==r['input_sha'] for a in A)
                wr.writerow(dict(**row,archive_best=fixed[j],common_best=common[j],nikaj_raw=contestants['nikaj'][j],
                                 **{a:absolute[a][j] for a in A},final_wall=r['wall']))
    (q.output/'summary.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))

if __name__=='__main__':main()
