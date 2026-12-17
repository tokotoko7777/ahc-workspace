#!/usr/bin/env python3
"""Read sealed A and once-run D; recompute common official score without any executable replay."""
import argparse,csv,json,math,re,statistics
from collections import Counter
from pathlib import Path
import q16_morton_formal_assets as s

def triples(rows,v,a,b):
    return [sum(c(a(r),b(r)) for r in rows if v(r)) for c in (
        lambda x,y:y>x,lambda x,y:y==x,lambda x,y:y<x)]

def dist(a):
    if not a:return dict(n=0)
    x=sorted(a)
    def p(q):return x[math.ceil(q*len(x))-1]
    return dict(n=len(x),min=x[0],median=statistics.median(x),p90=p(.9),p99=p(.99),max=x[-1])

def readshards(batch,existing):
    z=s.j(batch/'run.json')
    init=s.j(batch/'run-start.json')
    assert all(z[k]==v for k,v in init.items())
    assert z['worker_exit']==[0]*7 and z['n']==2000 and z['cores']==list(range(7)) and z['flags']==list(s.D_FLAGS)
    assert z['source_sha']==s.PINS['D_source'] and z['binary_sha']==s.PINS['D_binary'] and z['A_not_rerun']
    rows={};sh={}
    for cpu in range(7):
        root=batch/f'worker-{cpu}'
        file=root/'rows.jsonl';sh[str(cpu)]=s.sha(file)
        ls=[json.loads(a) for a in file.read_text().splitlines()]
        ids=[r['file'] for r in existing[cpu::7]]
        assert [r['file'] for r in ls]==ids
        for q in ls:
            f=q['file'];assert q['worker']==int(f)%7==cpu and f not in rows
            assert q['mode']=='explicit' and q['flags']==list(s.D_FLAGS)
            for k in ('out','err','judge'):
                assert s.sha(root/(f+'.'+k))==q[k+'_sha']
            if q['status']=='ok':
                judge=(root/(f+'.judge')).read_bytes()
                v=re.fullmatch(rb'Score = (\d+)\s*',judge)
                assert v and int(v[1])==q['official']==q['formal_cost']==q['independent_bits']==q['independent_bfs']>0
                assert q['wall_ns']<3000000000 and q['pours']>=1000 and q['pours']+1000<=q['ops']<=int(q['T'])
                assert bool(q['q16'])==s.active(q) and bool(q['k6'])==s.k6(q) and bool(q['k5'])==s.k5(q)
                assert bool(int(q['k4']['applicable']))==s.k4(q)
                assert q['trace']['fixed']=='0'
            else:assert q['formal_cost']==0
            rows[f]=q
    assert len(rows)==s.N
    return rows,sh,z

def slice_rows(rr):
    q=[r for r in rr if r['D_cost']>0]
    qa=[r for r in q if r['q16_chosen']]
    return dict(n=len(rr),valid=len(q),same_output=sum(x['same_output'] for x in rr),
        A_abs_all=sum(r['A_cost'] for r in rr),A_abs_comparable=sum(r['A_cost'] for r in q),
        D_abs_valid=sum(r['D_cost'] for r in q),
        absolute_WTL=triples(rr,lambda z:z['D_cost']>0,lambda r:-r['A_cost'],lambda r:-r['D_cost']),
        invalid_separate=len(rr)-len(q),
        relative_WTL=triples(rr,lambda z:True,lambda r:r['A_relative'],lambda r:r['D_relative']),
        relative_gain=sum(r['D_relative']-r['A_relative'] for r in rr),
        q16_complete=sum(r['q16_ready'] for r in q),q16_selected=len(qa),
        q16_internal_old_to_chosen=sum(r['D_old_inside']-r['D_cost'] for r in qa),
        A_wall_ns=dist([r['A_wall_ns'] for r in rr]),D_wall_ns=dist([r['D_wall_ns'] for r in rr]),
        Cwall_delta_ns=dist([r['D_wall_ns']-r['A_wall_ns'] for r in rr]),
        cpu_difference_s=dist([r['D_cpu_s']-r['A_cpu_s'] for r in rr]),
        D_q16_stops=dict(Counter(r['q16_stop'] for r in rr if r['active'])),
        A_K4_complete=sum(r['A_k4_full'] for r in rr),D_K4_complete=sum(r['D_k4_full'] for r in rr),
        A_K5_complete=sum(r['A_k5_full'] for r in rr),D_K5_complete=sum(r['D_k5_full'] for r in rr),
        A_K6_complete=sum(r['A_k6_full'] for r in rr),D_K6_complete=sum(r['D_k6_full'] for r in rr),
        A_K4_selected=sum(r['A_k4_choice']>0 for r in rr),D_K4_selected=sum(r['D_k4_choice']>0 for r in rr),
        A_K5_selected=sum(r['A_k5_choice']>0 for r in rr),D_K5_selected=sum(r['D_k5_choice']>0 for r in rr),
        A_K6_selected=sum(r['A_k6_choice']>0 for r in rr),D_K6_selected=sum(r['D_k6_choice']>0 for r in rr))

def audit(a):
    assert a.parent_done
    p,_=s.seal(a,history=True)
    lock=a.prepared/'formal-lock.json';meta=a.prepared/'formal.csv'
    assert s.sha(lock)==a.formal_lock_sha and s.sha(meta)==a.formal_csv_sha
    logged=s.j(lock)
    assert logged['formal_csv_sha']==a.formal_csv_sha and logged['verified_sha']==s.PINS
    old=s.csvr(meta);assert len(old)==s.N and [r['file'] for r in old]==[f'{i:04d}' for i in range(s.N)]
    A=s.csvr(p['A_ledger'])
    assert len(A)==s.N and all(
        all(q[k]==r[k] for k in s.COMMON) and
        q['A_cost']==r['new_valid_cost']==r['official']==r['independent_bfs']==r['independent_bits']
        and q['A_out_sha']==r['out_sha'] and q['A_worker']==r['worker']
        for q,r in zip(old,A,strict=True))
    scored,sh,run=readshards(a.batch,old)
    assert run['formal_csv_sha']==a.formal_csv_sha and run['formal_lock_sha']==a.formal_lock_sha
    assert run['solo_sha']==logged['solo_sha']
    raw,mins,original=s.historic(p)
    av=[int(r['A_cost']) for r in old];dv=[scored[r['file']]['formal_cost'] for r in old]
    assert mins==[int(r['history_min']) for r in old] and sum(av)==s.AABS and s.total(av,mins)==s.AREL
    common=[min(v for v in b if v>0) for b in zip(mins,av,dv,strict=True)]
    his={name:s.total(row,common) for name,row in raw.items()}
    rA=s.total(av,common);rD=s.total(dv,common)
    pos=lambda a:1+sum(v>a for v in his.values())
    hx=sorted(his,key=lambda k:(-his[k],k))
    leader=his[hx[0]];ties=[k for k in hx if his[k]==leader]
    table=[]
    for i,r in enumerate(old):
        q=scored[r['file']]
        assert all(q[k]==r[k] for k in s.COMMON) and int(r['A_worker'])==q['worker']
        o=dict(**{k:r[k] for k in s.COMMON},worker=q['worker'],A_cost=av[i],D_cost=dv[i],
            D_status=q['status'],same_output=r['A_out_sha']==q['out_sha'],
            A_pours=int(r['A_pours']),A_ops=int(r['A_ops']),D_pours=q.get('pours'),D_ops=q.get('ops'),
            A_relative_original=s.relative(av[i],mins[i]),D_relative_original=s.relative(dv[i],mins[i]),
            A_relative=s.relative(av[i],common[i]),D_relative=s.relative(dv[i],common[i]),
            history_minimum=mins[i],shared_minimum=common[i],
            original_champion_common=s.relative(raw[s.WINNER][i],common[i]),
            A_output_sha=r['A_out_sha'],D_output_sha=q['out_sha'],D_error_sha=q['err_sha'],D_judge_sha=q['judge_sha'],
            A_wall_ns=round(float(r['A_wall'])*1e9),D_wall_ns=q['wall_ns'],
            A_cpu_s=float(r['A_cpu']),D_cpu_s=q['cpu_s'],
            active=s.active(r),protected_k4=s.k4(r),protected_k5=s.k5(r),protected_k6=s.k6(r),
            D_old_inside=q.get('old_actual_before_q16',0))
        if o['same_output'] and o['D_cost']>0:assert o['A_cost']==o['D_cost']
        z=q.get('q16') or {}
        o.update(q16_ready=int(z.get('ready',0)),q16_chosen=int(z.get('chosen',0)),
            q16_stop=z.get('stop','missing' if o['active'] else 'out-of-scope'),
            q16_done=int(z.get('done',0)),q16_recipe=z.get('recipe',''),q16_physical=z.get('output',''),
            q16_P=int(z.get('P',0)),q16_V=int(z.get('V',0)),q16_O=int(z.get('O',0)))
        for k in ('k4','k5','k6'):
            v=q.get(k) or {}
            o[f'A_{k}_full']=r[f'A_{k}_full']=='True'
            o[f'A_{k}_choice']=int(r[f'A_{k}_choice'])
            o[f'D_{k}_choice']=int(v.get('chosen',0))
            o[f'D_{k}_full']=(v.get('q19_done')==v.get('q38_done')=='1000' if k=='k4' else
                v.get('n19')==v.get('n38')=='1000' if k=='k5' else v.get('done')=='1000' and v.get('ready')=='1')
        table.append(o)
    assert sum(r['A_relative'] for r in table)==rA and sum(r['D_relative'] for r in table)==rD
    valid=sum(v>0 for v in dv)
    slices={}
    for k,pred in (
        ('all',lambda r:True),('q16_scope',lambda r:r['active']),('q16_not_scope',lambda r:not r['active']),
        ('q16_taken',lambda r:bool(r['q16_chosen'])),('q16_scope_fallback',lambda r:r['active'] and not r['q16_chosen']),
        ('q16_scope_upperT',lambda r:r['active'] and int(r['T'])>=20000),('q16_scope_highK',lambda r:r['active'] and int(r['K'])>=17),
        ('K4_legacy',s.k4),('K5_legacy',s.k5),('K6_q30_legacy',s.k6),('shortT',lambda r:int(r['T'])<=6000),
        ('highK_long_off',lambda r:int(r['K'])>=15 and int(r['T'])>=24000)):
        slices[k]=slice_rows([r for r in table if pred(r)])
    score_strict=rD>leader
    out=dict(valid_D=valid,A_original_score=s.AREL,A_absolute_sum=s.AABS,absolute_D_valid_sum=sum(dv),
        A_rank_original=s.OLD_RANK,history_original_leader=s.WINNER,history_original_score=s.WIN,
        A_shared_relative=rA,D_shared_relative=rD,shared_relative_gain=rD-rA,
        A_rank_on_shared_mins=pos(rA),D_rank_equivalent=pos(rD),ties_with_D=sum(x==rD for x in his.values()),
        history_shared_leaders=ties,history_shared_score=leader,original_champion_on_shared=his[s.WINNER],
        gap_to_shared_leader=leader-rD,strict_numeric_win=score_strict,confirmed_strict_win=valid==s.N and score_strict,
        new_lowest_cost_cases=sum(x!=y for x,y in zip(mins,common,strict=True)),n_cases=s.N,history_rows=s.PEOPLE,
        status=Counter(r['D_status'] for r in table),worker_shard_sha=sh,slices=slices,
        clock_design='exact core/ordinal pairing across separate runs; off scope differences are descriptive, not causal',
        exact_relative_rounds_verified=True,no_solver_rerun=True,external_submission=False,
        D_source=s.PINS['D_source'],D_binary=s.PINS['D_binary'],formal_lock_sha=a.formal_lock_sha)
    a.out.mkdir(exist_ok=False)
    s.mc(a.out/'audit-cases.csv',table)
    s.mc(a.out/'history-recalc.csv',[dict(name=k,original=original[k],shared=his[k],rank=pos(his[k])) for k in hx])
    s.mc(a.out/'worst-relative.csv',sorted(table,key=lambda r:r['D_relative']-r['A_relative'])[:25])
    s.mc(a.out/'off-scope-timing.csv',[{k:r[k] for k in ('file','K','T','D','worker','D_status','same_output','A_cost',
         'D_cost','A_wall_ns','D_wall_ns','A_cpu_s','D_cpu_s','A_relative','D_relative')} for r in table if not r['active']])
    s.mj(a.out/'audit.json',out)
    print(json.dumps(dict(audit_sha=s.sha(a.out/'audit.json'),ledger_sha=s.sha(a.out/'audit-cases.csv'),
                rank=pos(rD),D=rD,A=rA,valid=valid,strict=out['confirmed_strict_win'])),flush=True)
def main():
    a=argparse.ArgumentParser(description=__doc__);s.common_args(a)
    a.add_argument('--parent-done',action='store_true')
    a.add_argument('--prepared',type=Path,required=True);a.add_argument('--batch',type=Path,required=True)
    a.add_argument('--formal-lock-sha',required=True);a.add_argument('--formal-csv-sha',required=True)
    p=a.parse_args();s.resolve(p)
    assert all(getattr(p,k) for k in ('formal','gate','morton','history','out'))
    audit(p)
if __name__=='__main__':main()
