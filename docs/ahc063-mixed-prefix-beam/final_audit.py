#!/usr/bin/env python3
"""Archived rank distribution and the exact distribution after adding the candidate."""
import argparse,csv,json,statistics,re,subprocess,time,os
from array import array
from bisect import bisect_left,bisect_right
from contextlib import ExitStack
from multiprocessing import current_process,Pool
from tempfile import TemporaryDirectory
from pathlib import Path
from benchmark import replay,sha
from audit_official import N,P,SCALE,FIRST,HASHES,points,add_column,describe
WORK=None
def boot(cpus):
    global WORK
    idx=current_process()._identity[0]-1 if current_process()._identity else 0
    if cpus:os.sched_setaffinity(0,{cpus[idx%len(cpus)]})
    WORK=TemporaryDirectory()
def run(spec):
    i,path,vis,old,new=spec
    wd=Path(WORK.name)
    data=path.read_bytes()
    def test(binary):
        t=time.monotonic_ns()
        p=subprocess.run([binary],input=data,cwd=wd,check=True,capture_output=True,timeout=2)
        elapsed=(time.monotonic_ns()-t)//1000;assert elapsed<2000000
        val=replay(data,p.stdout)
        assert val['cost']==int(re.fullmatch(rb'Cost = (\d+)\s*',p.stderr)[1])
        q=wd/'answer.txt';q.write_bytes(p.stdout)
        o=subprocess.run([vis,path,q],cwd=wd,capture_output=True,check=True,timeout=10)
        assert o.stdout.strip()==f"Score = {val['cost']}".encode(),(path,o.stdout)
        return {**val,'us':elapsed}
    return i,test(old),test(new),sha(path)
def main():
    a=argparse.ArgumentParser()
    for k in ('seeds','metadata','historical','cases','vis','old','new','output'):
        a.add_argument(k,type=lambda x:Path(x).resolve())
    a.add_argument('--cpus',default='')
    a.add_argument('--jobs',default=1,type=int);a=a.parse_args()
    for k,h in HASHES.items():assert sha(getattr(a,k))==h,k
    seeds=[int(x) for x in a.seeds.read_text().split()]
    rs=list(csv.DictReader(a.metadata.open()))
    assert [int(r['seed']) for r in rs]==seeds and len(rs)==N
    files=sorted(a.cases.glob('*.txt'))
    assert [f.stem for f in files]==[r['file'] for r in rs]==[f'{i:04d}'for i in range(N)]
    for p,r in zip(files,rs):
        n,m,c=map(int,p.read_text().splitlines()[0].split())
        assert (n,m,c)==tuple(int(r[k]) for k in ('N','M','C'))
    with a.historical.open() as f:
        rd=csv.reader(f)
        assert next(rd)[:2]==['rank_min',str(SCALE)]
        data=[(u,array('i',map(int,v))) for u,*v in rd]
    assert len(data)==P and all(len(v)==N for _,v in data)
    labels=[u for u,_ in data]
    cols=[sorted((v,i) for i,v in enumerate(a) if v>=0) for a in zip(*(v for _,v in data))]
    fixed=[0]*P
    for c in cols:add_column(c,fixed,P)
    historical=sorted(zip(labels,fixed),key=lambda p:-p[1])
    assert historical[0]==FIRST, historical[0]
    a.output.mkdir()
    cpu=[int(x) for x in a.cpus.split(',') if x]
    good=[];prev=[];o_rank=0;n_rank=0;new_min=0;common=[0]*(P+1)
    start=time.monotonic()
    with ExitStack() as stack:
        query=((i,p,a.vis,a.old,a.new) for i,p in enumerate(files))
        if a.jobs!=1:
            pool=stack.enter_context(Pool(a.jobs,initializer=boot,initargs=(cpu,)))
            results=pool.imap(run,query,chunksize=4)
        else:
            boot(cpu);results=map(run,query)
        for i,old,new,ih in results:
            assert i==len(good)
            prev.append(old);good.append(new)
            col=cols[i];val=new['cost']
            o=points(bisect_left(col,(old['cost'],-1))+bisect_right(col,(old['cost'],P)),P)
            l=bisect_left(col,(val,-1));r=bisect_right(col,(val,P))
            n=points(l+r,P);o_rank+=o;n_rank+=n
            new_min+=val<col[0][0]
            col.insert(r,(val,P));add_column(col,common,P+1)
            n_shared=points(l+r,P+1)
            if i%200==0:
                f=stack.enter_context((a.output/f'official-{i:04d}.csv').open('w'))
                writer=csv.writer(f,lineterminator='\n')
                writer.writerow('case N M C old_cost new_cost old_relative new_relative new_shared old_ms new_ms old_missing new_missing old_errors new_errors old_bites new_bites input_sha256'.split())
            row=rs[i]
            writer.writerow([row['file'],row['N'],row['M'],row['C'],old['cost'],val,o,n,n_shared,
                             old['us']/1000,new['us']/1000,old['missing'],new['missing'],
                             old['errors'],new['errors'],old['bites'],new['bites'],ih])
            if (i+1)%200==0:
                f.flush();print(f'{i+1}/{N} official + independent + C++',flush=True)
    assert len(good)==N
    hist=describe(labels,fixed,n_rank);before=describe(labels,fixed,o_rank);hyp=describe(labels,common[:-1],common[P])
    ag=lambda rows,k:sum(x[k] for x in rows)
    delta=[x['cost']-y['cost'] for x,y in zip(prev,good)]
    summary=dict(cases=len(good),historical_top3=historical[:3],old_fixed=before,new_fixed=hist,new_shared=hyp,new_case_minimums=new_min,
                 old_raw=ag(prev,'cost'),new_raw=ag(good,'cost'),old_perfect=ag(prev,'perfect'),new_perfect=ag(good,'perfect'),
                 old_missing=ag(prev,'missing'),new_missing=ag(good,'missing'),old_errors=ag(prev,'errors'),new_errors=ag(good,'errors'),
                 wins=sum(x>0 for x in delta),ties=delta.count(0),losses=sum(x<0 for x in delta),
                 median_saving=statistics.median(delta),worst_saving=min(delta),best_saving=max(delta),new_max_us=max(x['us'] for x in good),old_max_us=max(x['us'] for x in prev),
                 manifest={k:sha(getattr(a,k))for k in ('old','new','vis','seeds','metadata','historical')},cores=cpu,wall_s=time.monotonic()-start)
    (a.output/'final-summary.json').write_text(json.dumps(summary,indent=2)+'\n')
    print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
