#!/usr/bin/env python3
"""AHC016 official tester, independent integral score and channel digest replay."""
import argparse
import csv
from hashlib import sha256
import os
from pathlib import Path
import re
import resource
import signal
import statistics
import subprocess
import tempfile
import time


def cpu_time():
    r=resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime+r.ru_stime


def score(n,err):
    numerator=10**9*9**err
    denom=n*10**err
    return (2*numerator+denom)//(2*denom)


def model_case(tester,binary,data):
    t0=time.perf_counter();c0=cpu_time()
    proc=subprocess.Popen([tester,binary],stdin=subprocess.PIPE,stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE,start_new_session=True)
    try:
        out,stderr=proc.communicate(data,timeout=5.05)
    except subprocess.TimeoutExpired:
        os.killpg(proc.pid,signal.SIGKILL);proc.communicate()
        raise
    wall=time.perf_counter()-t0;cpu=cpu_time()-c0
    if proc.returncode or wall>=5:
        raise ValueError(f'not AC ({proc.returncode}, {wall:.6f}s): {stderr[:300]!r}')
    return out,stderr,wall,cpu


def read_results(data,out,stderr):
    m,eps,*rest=data.split()
    m=int(m)
    assert len(rest)==101
    truth=list(map(int,rest[:100]))
    tokens=out.splitlines()
    n=int(tokens[0])
    assert 4<=n<=100 and len(tokens)==1+m+100
    books=tuple(tokens[1:1+m])
    size=n*(n-1)//2
    for w in books:
        assert len(w)==size and set(w)<={48,49}
    predictions=list(map(int,tokens[1+m:]))
    assert len(predictions)==100 and all(0<=x<m for x in predictions)
    bits=''.join('o' if a==b else 'x' for a,b in zip(predictions,truth))
    mistakes=bits.count('x')
    abs_score=score(n,mistakes)
    computed=re.search(rb'^N = ([0-9]+)\s*\nE = ([0-9]+)\s*\n([ox]{100})\s*\nScore = ([0-9]+)',stderr,re.M)
    assert computed and (int(computed[1]),int(computed[2]),computed[3].decode(),int(computed[4]))==(n,mistakes,bits,abs_score),stderr
    details=dict(n=n,errors=mistakes,score=abs_score,unique=len(set(books)),
                 book_sha=sha256(b'\n'.join(books)).hexdigest())
    original_shadow=predictions
    fit=re.search(rb'^FIT ([^\n]*)$',stderr,re.M)
    if fit:
        details.update({k.decode():int(x) for k,x in re.findall(rb'([a-z]+)=(-?[0-9]+)',fit[1])})
        for key,vals in re.findall(rb'^SHADOW ([012]) ([0-9 ]+)$',stderr,re.M):
            i=int(key);pred=list(map(int,vals.split()))
            assert len(pred)==100 and all(0<=x<m for x in pred)
            err=sum(x!=y for x,y in zip(truth,pred))
            details.update({f'shadow{i}_errors':err,f'shadow{i}_score':score(n,err)})
            if i==0:
                original_shadow=pred
            if i==details['mode']:
                assert pred==predictions
    return books,details,predictions,original_shadow


def execute(args):
    if args.cpu is not None:os.sched_setaffinity(0,{args.cpu})
    tester=args.tester.resolve()
    replay=args.replay.resolve() if args.replay else None
    cases=list(csv.DictReader(args.cases.open()))
    arms=dict((k,Path(v).resolve()) for k,v in (item.split('=',1) for item in args.arm))
    observations=[]
    with tempfile.TemporaryDirectory(prefix='graphorean-check-') as d:
        work=Path(d)
        for i,case in enumerate(cases):
            path=(args.inputs/f'{i:04}.txt').resolve()
            data=path.read_bytes()
            assert int(data.split()[0])==int(case['m']) and round(100*float(data.split()[1]))==int(case['eps100'])
            order=list(arms);order=order[i%len(arms):]+order[:i%len(arms)]
            records={}
            for arm in order:
                out,err,wall,cpu=model_case(tester,arms[arm],data)
                _,fields,answers,base_answers=read_results(data,out,err)
                if replay is not None:
                    output=work/'out.txt';output.write_bytes(out)
                    digest=int(subprocess.run([replay,path,output],check=True,capture_output=True,text=True).stdout)
                    if 'query' in fields and fields['query']!=digest:
                        raise ValueError((case['seed'],arm,'query channel differs',fields['query'],digest))
                    fields['replayed_query']=digest
                if args.save:
                    base=args.save/arm;base.mkdir(parents=True,exist_ok=True)
                    (base/f'{i:04}.txt').write_bytes(out);(base/f'{i:04}.log').write_bytes(err)
                row=dict(**case,arm=arm,wall=f'{wall:.6f}',cpu=f'{cpu:.6f}',**fields)
                observations.append(row);records[arm]=(row,answers,base_answers)
                print(case['seed'],arm,fields['n'],fields['errors'],fields['score'],row['wall'],
                      fields.get('mode',''),fields.get('complete',''),flush=True)
            if args.paired:
                first,first_answers,_=records[next(iter(arms))]
                for a,(b,_,shadow) in records.items():
                    if b['n']!=first['n'] or b['book_sha']!=first['book_sha'] or b.get('replayed_query')!=first.get('replayed_query'):
                        raise ValueError((case['seed'],a,'N/codebook/received words must match',first['n'],b['n']))
                    if 'shadow0_errors' in b and shadow!=first_answers:
                        raise ValueError((case['seed'],a,'shadow incumbent disagrees'))
    order={r['seed']:i for i,r in enumerate(cases)}
    observations.sort(key=lambda x:(order[x['seed']],list(arms).index(x['arm'])))
    headers=list(dict.fromkeys(key for r in observations for key in r))
    with args.out.open('w',newline='') as file:
        w=csv.DictWriter(file,fieldnames=headers);w.writeheader();w.writerows(observations)
    for arm in arms:
        rows=[r for r in observations if r['arm']==arm]
        print('summary',arm,'errors',sum(r['errors'] for r in rows),'scores',sum(r['score'] for r in rows),
              'max_wall',max(r['wall'] for r in rows),'median_cpu',statistics.median(float(r['cpu']) for r in rows),flush=True)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for x in ('tester','cases','inputs','out','replay','save'):
        p.add_argument('--'+x,type=Path,required=x not in ('replay','save'))
    p.add_argument('--cpu',type=int)
    p.add_argument('--arm',action='append',required=True)
    p.add_argument('--paired',action='store_true')
    execute(p.parse_args())

