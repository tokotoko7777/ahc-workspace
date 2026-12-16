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

def wtl(a,b):
    return [sum(x<y for x,y in zip(a,b,strict=True)),sum(x==y for x,y in zip(a,b,strict=True)),sum(x>y for x,y in zip(a,b,strict=True))]

def main():
    p=argparse.ArgumentParser()
    for k in ('official','inputs','records','old','out'):p.add_argument(k,type=Path)
    a=p.parse_args()
    table,archive=check(a.official,a.inputs)
    ref=[min(x for x in c if x>0) for c in zip(*archive.values(),strict=True)]
    prev={}
    for f in sorted(a.old.glob('cases-*.csv')):
        for x in csv.DictReader(f.open()):
            i=int(x['case']);assert i not in prev;prev[i]=x
    assert len(prev)==COUNT
    index={}
    inputs=[]
    for j,row in enumerate(table):
        sha=hashlib.sha256((a.inputs/(row['file']+'.txt')).read_bytes()).hexdigest()
        assert prev[j]['input_sha']==sha and prev[j]['seed']==row['seed']
        assert int(prev[j]['archive_best'])==ref[j] and int(prev[j]['saharan'])==archive['saharan'][j]
        inputs.append(sha)
    current=('candidate','control')
    for f in sorted(a.records.glob('formal-*.csv')):
        for r in csv.DictReader(f.open()):
            j=int(r['case']);k=r['arm']
            assert k in current and (j,k) not in index
            assert r['input_sha']==inputs[j] and r['seed']==table[j]['seed'] and r['moves']==table[j]['X']
            assert int(r['score'])==int(r['c'])+int(r['q']) and float(r['wall'])<2
            index[j,k]=r
    assert len(index)==COUNT*len(current),len(index)
    previous={'archived_best':'candidate','archived_control':'control','archived_wild':'wild'}
    ours={**{k:[int(prev[i][v]) for i in range(COUNT)] for k,v in previous.items()},
          **{k:[int(index[i,k]['score']) for i in range(COUNT)] for k in current}}
    fixed=board(archive,ours,ref)
    assert fixed['hist_top_three'][0]==(1899994171242,'saharan')
    assert fixed['our_scores']['archived_best']==1193707938146
    shared=[min(z) for z in zip(ref,*ours.values(),strict=True)]
    common=board(archive,ours,shared) if ref!=shared else fixed
    info={'cases':COUNT,'archive_rows':len(archive),'ordered_input_sha256':ORDERED,
          'archive_min_fixed':fixed,'common_min':common,
          'cases_changing_minimum':sum(i<j for i,j in zip(shared,ref))}
    for k in ours:
        ss=ours[k]
        q={'raw_total':sum(ss),'raw_mean':sum(ss)/COUNT,'wtl_vs_control':wtl(ss,ours['control']),
           'wtl_vs_archived_best':wtl(ss,ours['archived_best']),'wtl_vs_historical_wild':wtl(ss,ours['archived_wild']),
           'wtl_vs_saharan':wtl(ss,archive['saharan'])}
        if k in current:
            rows=[index[j,k] for j in range(COUNT)]
            times=[float(r['wall']) for r in rows]
            q.update(median_wall=median(times),max_wall=max(times),
                     colors=sum(int(r['c']) for r in rows),states=sum(int(r['q']) for r in rows),
                     rules=sum(int(r['rules']) for r in rows))
        info[k]=q
    a.out.mkdir(parents=True,exist_ok=True)
    fields=['case','seed','n','k','t','x','input_sha','archive_best','common_best','saharan']+list(ours)+['candidate_wall','candidate_output_sha']
    for i in range(0,COUNT,160):
        with (a.out/f'cases-{i//160:02}.csv').open('w',newline='') as f:
            wr=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');wr.writeheader()
            for j in range(i,min(i+160,COUNT)):
                r=index[j,'candidate']
                wr.writerow(dict(**{k:r[k] for k in fields[:7]},archive_best=ref[j],common_best=shared[j],saharan=archive['saharan'][j],
                                 candidate_wall=r['wall'],candidate_output_sha=r['output_sha'],
                                 **{k:v[j] for k,v in ours.items()}))
    (a.out/'summary.json').write_text(json.dumps(info,indent=2)+'\n')
    print(json.dumps(info,indent=2))
if __name__=="__main__": main()
