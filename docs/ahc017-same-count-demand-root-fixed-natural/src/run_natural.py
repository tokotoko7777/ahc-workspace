#!/usr/bin/env python3
"""Single authorized natural fixed run. No authentic case paths are accepted."""
from fractions import Fraction
import hashlib,json,os,resource,subprocess,sys
from pathlib import Path
from stages import sha,get,put,freeze_roots,fixed_tape,snapshot,load_graph
from pipeline import assert_chain,table,KEYS,BANDS
from metrics import evaluate,jsonable
BASE=Path(__file__).resolve().parents[1]
U=BASE/'bin'
PH=BASE/'protocol'
LIMITS=dict(gen=(10,20),observer=(10,20),predict=(15,30),truth=(15,25),control=(15,25))
MAX_ARCS=882_000_000
AS=256*1024**2
def run_command(label,args,d,level):
    cpu,wall=LIMITS[level]
    def child():
        resource.setrlimit(resource.RLIMIT_CPU,(cpu,cpu))
        resource.setrlimit(resource.RLIMIT_AS,(AS,AS))
    f=d/(label+'.out');e=d/(label+'.err')
    assert not f.exists() and not e.exists()
    try:
        with f.open('xb') as out,e.open('xb') as err:
            z=subprocess.run([str(a) for a in args],stdout=out,stderr=err,check=False,
                  timeout=wall,preexec_fn=child,env={**os.environ,'OPENBLAS_NUM_THREADS':'1',
                  'OMP_NUM_THREADS':'1','MKL_NUM_THREADS':'1'})
    except subprocess.TimeoutExpired:
        put(d/(label+'.receipt.json'),dict(phase=label,stop='wall bound (not a performance observation)',
          cpu_limit=cpu,wall_limit=wall,stdout_sha=sha(f),stderr_sha=sha(e)))
        raise
    put(d/(label+'.receipt.json'),dict(phase=label,returncode=z.returncode,
       cpu_limit=cpu,wall_limit=wall,stdout_sha=sha(f),stderr_sha=sha(e)))
    if z.returncode:raise RuntimeError(f'{label} exit status {z.returncode}, preserve and stop')
    return f
def observed(fn,case,inp):
    cpu,wall=LIMITS['observer']
    def child():
        resource.setrlimit(resource.RLIMIT_CPU,(cpu,cpu))
        resource.setrlimit(resource.RLIMIT_AS,(AS,AS))
    z=case/'snapshot.txt';e=case/'observer.log'
    try:
        with z.open('xb') as out,e.open('xb') as err,inp.open('rb') as fi:
            t=subprocess.run([str(fn)],stdin=fi,stdout=out,stderr=err,timeout=wall,preexec_fn=child)
    except subprocess.TimeoutExpired:
        put(case/'observer.receipt.json',dict(stop='wall bound',cpu_limit=cpu,wall_limit=wall,
                                             stdout_sha=sha(z),stderr_sha=sha(e)))
        raise
    put(case/'observer.receipt.json',dict(returncode=t.returncode,cpu_limit=cpu,wall_limit=wall,
                                         stdout_sha=sha(z),stderr_sha=sha(e)))
    if t.returncode:raise RuntimeError(f'observer nonzero {t.returncode}; no replacement')
    return z

def meta_input(v,seed,i):
    with v.open('rb') as f: x=tuple(map(int,f.readline().split()))
    n,m,d,k=x
    assert 500<=n<=1000 and 500<=m<=3000 and 5<=d<=30 and ((m+d-1)//d)<k<=2*((m+d-1)//d)
    return dict(index=i,seed=seed,N=n,M=m,D=d,K=k,capacity_surplus=d*k-m,input_sha=sha(v),
                role='natural' if i<2 else 'capacity_candidate')

def upper(inp,snap,d,rows):
    g=load_graph(inp);tags,*_=snapshot(snap,g)
    t=rows['candidates'];assert len(t)==12
    load=[tags.count(day) for day in range(g.D)]
    live=[2*(g.m-c) for c in load]
    touched={a for j in t for a in j['old_days']}
    journeys=sum(live[a] for p in t for a in p['old_days'])+sum(live[a] for a in touched)
    c=(g.n-1)*journeys
    return dict(name=d.name,full_open_once_upper=(g.n-1)*2*g.m,radix_truth_upper=c+(g.n-1)*2*g.m,
      binary_heap_control_upper=c,both_upper=2*c+(g.n-1)*2*g.m,touched_days=sorted(touched),
      prediction_upper=4*80*12*2*g.m)

def phase1(w,z):
    seeds=[*z['fresh_natural_ids'],*z['metadata_only_capacity_pool_ids']]
    assert len(seeds)==len(set(seeds))==10
    sf=w/'seeds.txt';sf.write_text(''.join(f'{x}\n' for x in seeds))
    assert sha(sf)==get(PH/'LATEST_SEEDS.json')['registered_seed_file_sha']
    run_command('generator',[U/'gen',sf,'--dir',w/'generated'],w,'gen')
    pops=[w/'generated'/f'{i:04d}.txt' for i in range(10)]
    assert sorted(pops)==sorted((w/'generated').glob('*.txt'))
    meta=[meta_input(v,s,i) for i,(s,v) in enumerate(zip(seeds,pops,strict=True))]
    pick=min(meta[2:],key=lambda a:(Fraction(a['capacity_surplus'],a['M']),a['index']))
    chosen=[*meta[:2],pick]
    put(w/'population.json',meta)
    put(w/'SELECTION.json',dict(chosen=chosen,same_pool_no_replenish=True,
        only_public_input_metadata=True,after_scoring=False,gen_binary_sha=sha(U/'gen')))
    cases=[]
    for p in chosen:
        c=w/f"case-{p['index']:04d}";c.mkdir();t=c/'stages';t.mkdir()
        f=pops[p['index']]
        assert sha(f)==p['input_sha']
        s=observed(U/'observer',c,f)
        freeze_roots(f,s,t)
        fixed_tape(f,s,t/'ROOT_RECEIPT.json',t)
        assert_chain(f,s,t)
        cases.append((p,c,t,f,s))
    budget=[upper(f,s,c,get(t/'tape.json')) for p,c,t,f,s in cases]
    tot=sum(v['both_upper'] for v in budget)
    put(w/'ARC_GUARD.json',dict(cases=budget,combined_limit=MAX_ARCS,combined_proved_upper=tot,
           pretruth=True,includes_full_independent=True,ok=tot<=MAX_ARCS))
    if tot>MAX_ARCS:raise RuntimeError(f'declared arc bound exceeded: {tot}>{MAX_ARCS}')
    return cases
def phase2(w,cases):
    all_pred=[]
    for p,c,t,f,s in cases:
        assert_chain(f,s,t);assert not (t/'truth.csv').exists()
        pred=run_command('predict_native',[U/'probe','predict',f,s,t/'tape.txt',t/'roots.txt'],c,'predict')
        pred.rename(t/'predict.csv')
        (c/'predict_native.err').rename(t/'predict.work.txt')
        assert len(table(t/'predict.csv'))==12
        put(t/'PREDICTION_RECEIPT.json',dict(prediction_sha=sha(t/'predict.csv'),prediction_work_sha=sha(t/'predict.work.txt'),
            root_receipt_sha=sha(t/'ROOT_RECEIPT.json'),tape_receipt_sha=sha(t/'TAPE_RECEIPT.json'),
            probe_binary_sha=sha(U/'probe'),truth_executed=False))
        assert_chain(f,s,t,True)
        all_pred.append(dict(index=p['index'],phase_sha=sha(t/'PREDICTION_RECEIPT.json')))
    put(w/'ALL_PREDICTIONS_FROZEN.json',dict(data=all_pred,truth_started=False))
def phase3(w,cases):
    rr=get(w/'ALL_PREDICTIONS_FROZEN.json')
    assert not rr['truth_started'] and len(rr['data'])==3
    rows=[]
    for proof,(p,c,t,f,s) in zip(rr['data'],cases,strict=True):
        assert proof['index']==p['index'] and proof['phase_sha']==sha(t/'PREDICTION_RECEIPT.json')
        assert_chain(f,s,t,True)
        truth=run_command('truth_native',[U/'probe','truth',f,s,t/'tape.txt'],c,'truth')
        truth.rename(t/'truth.csv')
        (c/'truth_native.err').rename(t/'truth.work.txt')
        ctrl=run_command('truth_independent',[U/'control',f,s,t/'tape.txt'],c,'control')
        a,b,d=table(t/'predict.csv'),table(t/'truth.csv'),table(ctrl)
        assert len(a)==len(b)==len(d)==12
        for qa,qb,qc in zip(a,b,d,strict=True):
            assert all(qa[k]==qb[k]==qc[k] for k in KEYS) and qb['truth']==qc['truth']
            if qb['legal']=='1':assert sum(int(qb[k]) for k in BANDS)==int(qb['truth'])
            else:assert not qb['truth'] and not qa['C']
        put(t/'TRUTH_RECEIPT.json',dict(prediction_receipt_sha=sha(t/'PREDICTION_RECEIPT.json'),
            truth_sha=sha(t/'truth.csv'),truth_work_sha=sha(t/'truth.work.txt'),
            independent_truth_sha=sha(ctrl),independent_work_sha=sha(c/'truth_independent.err'),
            global_pretruth_receipt=sha(w/'ALL_PREDICTIONS_FROZEN.json'),same_legal_and_integer_12=True))
        rows.append((p,c,t))
    return rows

def main():
    assert os.environ.get('AHC017_ROOT_STUDY_APPROVED_NATURAL')=='reserved-root-study'
    assert os.sched_getaffinity(0)=={8}
    assert len(sys.argv)==2
    w=Path(sys.argv[1]).resolve();w.mkdir(exist_ok=False)
    z=get(PH/'DESIGN.json');recent=get(PH/'LATEST_SEEDS.json')
    assert recent['intersection']==[] and recent['phase']=='metadata only'
    assert sha(U/'gen')==z['official_generator_sha256']
    try:
        cs=phase1(w,z);phase2(w,cs);rs=phase3(w,cs)
        metrics=evaluate([(f"{p['index']:04d}",'natural' if p['role']=='natural' else 'capacity',p['N'],p['D'],t) for p,c,t in rs])
        passed=metrics.pop('would_advance_if_natural');metrics.pop('synthetic_qa_only')
        put(w/'RESULTS.json',dict(three_independent_development_cases=True,gen_inputs=10,exact_delta_and_legal_matches=36,
           pass_predeclared_fixed_gate=passed,metrics=jsonable(metrics),no_formal_no_rank_no_adoption=True))
        print('fixed natural complete, 36 identical independent legal/integers; gate=',passed,flush=True)
    except Exception as e:
        put(w/'STOP_NO_RETRY.json',dict(reason=repr(e),preserve_all_artifacts=True,rerun=False,
             rule='No partial gate, no case replacement, no retune'))
        raise
if __name__=='__main__':main()
