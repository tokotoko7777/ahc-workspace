#!/usr/bin/env python3
"""Exact final replay, with shared historical and updated normalization."""
import csv, argparse, math, os, json, statistics, time
from multiprocessing import Pool,current_process
from pathlib import Path
from array import array
from benchmark import evaluate,sha
from audit_official import HASHES,COUNT,N,FIRST,SCALE,relative,comparison
from contextlib import ExitStack

def child(e):
    p,tester,solver,baseline,cores,i=e
    if cores:os.sched_setaffinity(0,{cores[(current_process()._identity[0]-1)%len(cores) if current_process()._identity else 0]})
    a=evaluate(p,tester,solver)
    b=evaluate(p,tester,baseline) if baseline else None
    return i,a,b,sha(p)

def main():
    a=argparse.ArgumentParser()
    for k in ('seeds','metadata','historical','cases','tester','solver','baseline','output'):
        a.add_argument(k,type=lambda x:Path(x).resolve())
    a.add_argument('--cpus',default='')
    a.add_argument('--pool',type=int,default=1)
    a=a.parse_args();n=0
    for k,d in HASHES.items():assert sha(getattr(a,k))==d,k
    seeds=[int(x) for x in a.seeds.read_text().split()]
    rows=list(csv.DictReader(a.metadata.open()))
    assert len(rows)==len(seeds)==N and seeds==[int(x['seed']) for x in rows]
    files=sorted(a.cases.glob('*.txt'))
    assert [p.stem for p in files]==[row['file'] for row in rows]==[f'{i:04d}' for i in range(N)]
    for p,r in zip(files,rows):
        with p.open() as f:n,m,t,u=map(int,f.readline().split())
        assert (n,m,t,u)==(10,int(r['M']),100,int(r['U']))
    with a.historical.open() as f:
        r=csv.reader(f);header=next(r)
        assert header[:2]==['max',str(SCALE)]
        participants=[(u,array('i',(max(0,int(x)) for x in v))) for u,*v in r]
    assert len(participants)==COUNT and all(len(v)==N for _,v in participants)
    high=[max(x) for x in zip(*(v for _,v in participants))]
    history=sorted(((u,relative(v,high)) for u,v in participants),key=lambda x:-x[1])
    assert history[0]==FIRST
    first=next(v for u,v in participants if u==FIRST[0])
    cores=[int(x) for x in a.cpus.split(',') if x]
    begin=time.monotonic()
    a.output.mkdir(parents=True,exist_ok=False)
    rowsfile=(a.output/'official-summary.json')
    manifest={k:sha(getattr(a,k)) for k in ('tester','solver','baseline','metadata','historical','seeds')}
    values=[];base=[];stats=[];base_stats=[];filesha=set()
    items=((p,a.tester,a.solver,a.baseline,cores,i) for i,p in enumerate(files))
    with ExitStack() as stack:
        pool=None
        if a.pool>1:
            pool=stack.enter_context(Pool(a.pool))
            stream=pool.imap(child,items,chunksize=4)
        else:stream=map(child,items)
        writer=None
        for i,x,b,h in stream:
            assert i==len(values) and h not in filesha
            filesha.add(h);new=x['score'];old=b['score'];values.append(new);base.append(old)
            stats.append(x['wall']);base_stats.append(b['wall'])
            d=max(new,high[i]);r=rows[i]
            if i%250==0:
                f=stack.enter_context((a.output/f'official-{i:04}.csv').open('w'))
                w=csv.writer(f,lineterminator='\n');w.writerow('case M U baseline_absolute new_absolute fixed_relative updated_relative historic_max winner_absolute baseline_ms new_ms input_sha256'.split())
            assert d>0
            w.writerow([r['file'],r['M'],r['U'],old,new,(2*SCALE*new+high[i])//(2*high[i]),(2*SCALE*new+d)//(2*d),high[i],first[i],f"{1000*b['wall']:.4f}",f"{1000*x['wall']:.4f}",h])
            if (i+1)%250==0:
                f.flush();print(f'{i+1}: official and independent replay match',flush=True)
    updated=[max(a,b) for a,b in zip(high,values)]
    hist=comparison(participants,values,high);hyp=comparison(participants,values,updated)
    between=[b-a for a,b in zip(base,values)]
    out=dict(verified=len(values),horizon_data_first=history[:3],raw=sum(values),baseline_raw=sum(base),
        baseline_fixed=relative(base,high),max_on_host=max(stats),baseline_max_on_host=max(base_stats),
        relative_fixed=hist,relative_with_new_maxima=hyp,updated_maxima=sum(a!=b for a,b in zip(high,updated)),
        paired=dict(wins=sum(x>0 for x in between),ties=sum(x==0 for x in between),losses=sum(x<0 for x in between),
                    median=statistics.median(between),worst=min(between),best=max(between)),
        manifest=manifest,cores=cores,job_wall_s=time.monotonic()-begin)
    rowsfile.write_text(json.dumps(out,indent=2)+'\n')
    print(json.dumps(out,indent=2))
if __name__=='__main__':main()
