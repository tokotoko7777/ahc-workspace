#!/usr/bin/env python3
"""Original-case joint audit: public archive and all frozen arms share a max."""
import argparse,csv,json,hashlib
from array import array
from pathlib import Path
from statistics import median
N=3000
K=10**9
SHA={
'metadata':'4d0ae86fb6a35f0ec06d94ba2d6126a19958ac85e4a44d752eac15a91cf89efa',
'historical':'aeb7fcde7cfd8ec5437fd4290ab3ed7e33c584e8a207281936b84ecbfeed41cf',
'rank':'f4a9a7e01e9cfeee90551a337562497159486ca5fc6fff5cb9a08f589ce5d9d9',
'seeds':'24432b101519407fc0e5c2f92f3b939089115b79fd2e71ab3ee737ebc53e0601',
}
def rel(x,m):
    return sum((2*K*a+q)//(2*q) for a,q in zip(x,m,strict=True))
def board(hist,logs,m):
    h=sorted([(rel(s,m),k) for k,s in hist.items()],reverse=True)
    z={k:rel(s,m) for k,s in logs.items()}
    return dict(history_top=h[:3],cuthbert=next(s for s,k in h if k=='cuthbert'),
         arms=z,relative_rank={k:1+sum(s>x for s,_ in h) for k,x in z.items()},
         ties={k:sum(s==x for s,_ in h) for k,x in z.items()})
def main():
    p=argparse.ArgumentParser()
    for k in ('official','cases','runs','out','new'):p.add_argument(k,type=Path)
    a=p.parse_args()
    for k,v in SHA.items():assert hashlib.sha256((a.official/k).read_bytes()).hexdigest()==v,k
    official=list(csv.DictReader((a.official/'metadata').open()))
    seeds=(a.official/'seeds').read_text().splitlines()
    assert len(seeds)==len(set(seeds))==len(official)==N
    assert seeds==[x['seed'] for x in official]
    hist={}
    with (a.official/'historical').open() as f:
        q=csv.reader(f)
        assert next(q)[:2]==['max',str(K)]
        for k,*scores in q:
            assert k not in hist and len(scores)==N
            hist[k]=array('i',(max(0,int(x)) for x in scores))
    assert len(hist)==1171
    arm=('incumbent','control','prefix','adaptive')+(
        ('static',) if list(a.runs.glob('stat-*.csv')) else ()) + ('candidate_revisit',)
    actual={}
    for file in sorted(a.runs.glob('inc-*.csv'))+sorted(a.runs.glob('fin-*.csv'))+sorted(a.runs.glob('stat-*.csv'))+sorted(a.new.glob('new-*.csv')):
        for r in csv.DictReader(file.open()):
            k=int(r['case']),r['arm']
            assert k not in actual and k[1] in arm
            actual[k]=r
    assert len(actual)==N*len(arm),(len(actual),N)
    maxs=[max(a) for a in zip(*hist.values())]
    ours={k:[int(actual[i,k]['score']) for i in range(N)] for k in arm}
    common=[max(c) for c in zip(maxs,*ours.values(),strict=True)]
    fixed=board(hist,ours,maxs)
    rank=json.loads((a.official/'rank').read_text())
    order=[r['UserScreenName'] for r in sorted(rank,key=lambda r:r['Place'])[:3]]
    assert fixed['history_top'][0]==(2424667397941,'cuthbert')
    assert order==[n for _,n in fixed['history_top']]
    prev={k:v for k,v in ours.items() if k!='candidate_revisit'}
    prevmax=[max(c) for c in zip(maxs,*prev.values(),strict=True)]
    assert rel(prev['adaptive'],prevmax)==1670568819760 and rel(hist['cuthbert'],prevmax)==2424374355286
    shared=board(hist,ours,common)
    def verify(x,m):
        pair=[divmod(K*a,q) for a,q in zip(x,m,strict=True)]
        return sum(v+(2*r>=m[i]) for i,(v,r) in enumerate(pair))
    assert verify(hist['cuthbert'],common)==shared['cuthbert']
    assert verify(ours['candidate_revisit'],common)==shared['arms']['candidate_revisit']
    result={'cases':N,'historical_rows':len(hist),'fixed':fixed,'common':shared,
            'cases_updating_maximum':sum(u>v for u,v in zip(common,maxs))}
    win=lambda x,y:[sum(a>b for a,b in zip(x,y)),sum(a==b for a,b in zip(x,y)),sum(a<b for a,b in zip(x,y))]
    for k,x in ours.items():
        r=[actual[i,k] for i in range(N)];tm=[float(y['wall']) for y in r]
        assert all(0<z<2 for z in tm)
        sub=[max(u,v) for u,v in zip(maxs,x,strict=True)]
        solo=board(hist,{k:x},sub)
        result[k]=dict(raw=sum(x),wall_median=median(tm),wall_max=max(tm),
                       versus_incumbent=win(x,ours['incumbent']),versus_control=win(x,ours['control']),
                       versus_cuthbert=win(x,hist['cuthbert']),
                       cases_alone_updating_maximum=sum(u>v for u,v in zip(sub,maxs)),
                       individual_relative=solo['arms'][k],individual_rank=solo['relative_rank'][k],
                       individual_winner=solo['cuthbert'])
    a.out.mkdir(parents=True,exist_ok=True)
    names='case seed M U input_sha archived_best common_best cuthbert'.split()+list(arm)+[k+'_s' for k in arm]+[k+'_trace_sha' for k in arm]
    for start in range(0,N,160):
        with (a.out/f'cases-{start//160:02}.csv').open('w',newline='') as f:
            w=csv.DictWriter(f,fieldnames=names,lineterminator='\n');w.writeheader()
            for i in range(start,min(start+160,N)):
                q=official[i]
                assert q['file']==f'{i:04d}'
                h=hashlib.sha256((a.cases/(q['file']+'.txt')).read_bytes()).hexdigest()
                assert all(actual[i,k]['input_sha']==h and actual[i,k]['seed']==q['seed']
                    and actual[i,k]['M']==q['M'] and actual[i,k]['U']==q['U'] for k in arm)
                w.writerow(dict(case=q['file'],seed=q['seed'],M=q['M'],U=q['U'],input_sha=h,
                   archived_best=maxs[i],common_best=common[i],cuthbert=hist['cuthbert'][i],
                   **{k:ours[k][i] for k in arm}, **{k+'_s':actual[i,k]['wall'] for k in arm},
                   **{k+'_trace_sha':actual[i,k]['moves'] for k in arm}))
    for label in ['M','U']:
        result[label]={}
        for k in sorted(set(int(x[label]) for x in official)):
            j=[i for i,y in enumerate(official) if int(y[label])==k]
            result[label][k]={v:{'cases':len(j),'raw':sum(x[i] for i in j),
              'relative':rel([x[i] for i in j],[common[i] for i in j]),
              'win_tie_loss_vs_incumbent':win([x[i] for i in j],[ours['incumbent'][i] for i in j])}
              for v,x in ours.items()}
    (a.out/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({k:v for k,v in result.items() if k not in ('M','U')},indent=2))
if __name__=='__main__':main()
