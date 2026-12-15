#!/usr/bin/env python3
"""Evaluate explicit common relative-score bases on the original 2,000 cases."""
import argparse,csv,glob,hashlib,json
from array import array
from pathlib import Path
from statistics import median

COUNT=2000
COEF=10**9
EXPECTED={
 "official-seeds.txt":"c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130",
 "official-inputs.csv":"b28ae9fe0cc4042e2c8ab6de33107e238d956fd58f803c979d49f526604886c1",
 "official-scores.csv":"1d27cbb3f26e08ec3ec8f81c2c63dae7bc7ff0a2b66945d3412591a3185c0116",
 "official-ranks.json":"0c0727689eba2e4ee5b033ff4bc37bfe5ce5e5729f3aa0a9d838b7a2f313058a",
}
ORDERED="c9c9e337c35eccace0698af900acb9aedd89959462c2665a6e32d5cce9002427"

def rel(scores,best):
    return sum((2*COEF*m+s)//(2*s) for s,m in zip(scores,best,strict=True) if s>0)

def check(official,inputs):
    for name,h in EXPECTED.items():assert hashlib.sha256((official/name).read_bytes()).hexdigest()==h
    table=list(csv.DictReader((official/'official-inputs.csv').open()))
    seeds=(official/'official-seeds.txt').read_text().splitlines()
    assert len(table)==len(seeds)==len(set(seeds))==COUNT
    hh=hashlib.sha256()
    for j,row in enumerate(table):
        assert row['file']==f'{j:04}' and row['seed']==seeds[j]
        p=inputs/(row['file']+'.txt')
        raw=p.read_bytes();hh.update(raw)
        assert list(map(int,raw.splitlines()[0].split()))==[int(row[x]) for x in ['N','K','T']]
    assert hh.hexdigest()==ORDERED
    archive={}
    with (official/'official-scores.csv').open() as f:
        c=csv.reader(f)
        assert next(c)==['min','1000000000','https://img.atcoder.jp/ahc056/zUbWUSnS.html']
        for name,*raw in c:
            assert len(raw)==COUNT and name not in archive
            archive[name]=array('q',map(int,raw))
    assert len(archive)==1105
    ranks=json.loads((official/'official-ranks.json').read_text())
    assert next(r['UserScreenName'] for r in ranks if r['Place']==1)=='saharan'
    return table,archive

def board(archive,experiments,base):
    hist=sorted(((rel(v,base),k) for k,v in archive.items()),reverse=True)
    ours={k:rel(v,base) for k,v in experiments.items()}
    return {'hist_top_three':hist[:3],'saharan_score':next(s for s,k in hist if k=='saharan'),
            'our_scores':ours,'ranks_among_history':{k:1+sum(q>s for q,_ in hist) for k,s in ours.items()},
            'ties_among_history':{k:sum(q==s for q,_ in hist) for k,s in ours.items()}}

def main():
    p=argparse.ArgumentParser()
    for k in ('official','inputs','records','out'):p.add_argument(k,type=Path)
    a=p.parse_args()
    table,archive=check(a.official,a.inputs)
    ref=[min(x for x in c if x>0) for c in zip(*archive.values(),strict=True)]
    index={}
    for path in sorted(a.records.glob('*.csv')):
        if not(path.name.startswith('inc-') or path.name.startswith('fin-')):continue
        with path.open() as f:
            for r in csv.DictReader(f):
                j=int(r['case']);k=r['arm']
                assert (j,k) not in index
                assert r['seed']==table[j]['seed'] and r['moves']==table[j]['X'] and float(r['wall'])<2
                assert int(r['score'])==int(r['c'])+int(r['q'])
                index[j,k]=r
    arms=['incumbent','control','frozen']
    assert len(index)==COUNT*len(arms),len(index)
    ours={a:[int(index[j,a]['score']) for j in range(COUNT)] for a in arms}
    fixed=board(archive,ours,ref)
    assert fixed['hist_top_three'][0]==(1899994171242,'saharan')
    shared=[min(z) for z in zip(ref,*ours.values(),strict=True)]
    common=board(archive,ours,shared) if ref!=shared else fixed
    report={'cases':COUNT,'archive_rows':len(archive),'ordered_input_sha256':ORDERED,
            'archive_min_fixed':fixed,'common_min':common,
            'cases_changing_minimum':sum(i<j for i,j in zip(shared,ref))}
    def wtl(a,b):return [sum(x<y for x,y in zip(a,b)),sum(x==y for x,y in zip(a,b)),sum(x>y for x,y in zip(a,b))]
    for k,v in ours.items():
        rs=[index[j,k] for j in range(COUNT)];w=[float(r['wall']) for r in rs]
        report[k]=dict(raw_total=sum(v),raw_mean=sum(v)/COUNT,median_wall=median(w),max_wall=max(w),
                       colors=sum(int(r['c']) for r in rs),states=sum(int(r['q']) for r in rs),rules=sum(int(r['rules']) for r in rs),
                       win_tie_loss_vs_incumbent=wtl(v,ours['incumbent']),
                       win_tie_loss_vs_control=wtl(v,ours['control']),
                       win_tie_loss_vs_saharan=wtl(v,archive['saharan']),
                       min_changes_individually=sum(x<y for x,y in zip(v,ref)))
    a.out.mkdir(parents=True,exist_ok=True)
    fields='case seed n k t x input_sha archive_best common_best saharan incumbent control frozen final_wall'.split()
    for i in range(0,COUNT,160):
        with (a.out/f'cases-{i//160:02}.csv').open('w',newline='') as f:
            wr=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');wr.writeheader()
            for j in range(i,min(i+160,COUNT)):
                r=index[j,'frozen'];assert all(index[j,k]['input_sha']==r['input_sha'] for k in arms)
                wr.writerow(dict(**{k:r[k] for k in fields[:7]},archive_best=ref[j],common_best=shared[j],
                                 saharan=archive['saharan'][j],**{k:ours[k][j] for k in arms},final_wall=r['wall']))
    (a.out/'summary.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))
if __name__=='__main__':main()
