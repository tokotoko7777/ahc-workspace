#!/usr/bin/env python3
"""Frozen AHC048 K6 formal preflight and reproducible ranking (no solver rerun)."""
import argparse, collections, csv, hashlib, json, math, os
from pathlib import Path
HERE=Path(__file__).resolve().parents[1]
N=2000; PEOPLE=1205; UNIT=10**9
OLD_ABS=320787935; OLD_REL=240084604196; OLD_RANK=109
WINNER='montplusa'; WIN_REL=1129730769846
OLD_LEDGER='890aba4f8f102e8fc87fab196e165de45302ee0ddf0e717fef3cd29cd58cd6b1'
OLD_SUMMARY='a634e79691457c0256669c78e21afed9264d42e5a10c25283c50602b19a5a0f8'
META={
 'inputs':'c4064cc9e3d27cf176f1b3d14ab610a9c4834b51d0998b76858738c479c8447d',
 'seeds':'e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04',
 'scores':'94707ef0dc8cdf6d2fac510234b75854a6f5b1aff78687d4210d00d9a23ab715',
 'ranks':'f508689778e04cca6609c574c666ef7087a53449580666b782b72afe030a81ac',
 'ordered_inputs':'3d91fa81c7754e84a9be15f1eadae75f1d60ee32d28bc4d9ac50bf1a3dc97408',
}
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def table(p):
    with p.open(newline='') as f:return list(csv.DictReader(f))
def write_table(p,rows):
    with p.open('x',newline='') as f:
        w=csv.DictWriter(f,list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
def write_json(p,value):
    with p.open('x') as f:json.dump(value,f,sort_keys=True,indent=2);f.write('\n')
def relative(c,m):
    if c<=0:return 0
    x=(2*UNIT*m+c)//(2*c)
    q,r=divmod(UNIT*m,c)
    assert x==q+(2*r>=c) and 0<=x<=UNIT
    return x
def totals(v,m):return sum(relative(c,mi) for c,mi in zip(v,m,strict=True))
def k6(a):return int(a['K'])==6 and int(a['T'])>=16006
def k5(a):return int(a['K'])==5 and int(a['T'])>=14005
def k4(a):return int(a['K'])==4 and int(a['T'])>=12004
def verify(old,render):
    a=render/'archive';oc=old/'audit-cases.csv';oj=old/'audit.json'
    assert sha(oc)==OLD_LEDGER and sha(oj)==OLD_SUMMARY
    for name in ('inputs','seeds','scores','ranks'):assert sha(a/name)==META[name]
    v=table(oc);m=table(a/'inputs');s=(a/'seeds').read_text().splitlines()
    assert len(v)==len(m)==len(s)==len(set(s))==N
    with (a/'scores').open(newline='') as f:
        rd=csv.reader(f);h=next(rd);p={name:list(map(int,row)) for name,*row in rd}
    assert h[:2]==['min',str(UNIT)] and len(p)==PEOPLE and all(len(x)==N for x in p.values())
    mn=[min(x for x in b if x>0) for b in zip(*p.values(),strict=True)]
    if len(h)==N+2:assert list(map(int,h[2:]))==mn
    hh={name:totals(r,mn) for name,r in p.items()}
    assert [u for u,z in hh.items() if z==max(hh.values())]==[WINNER] and hh[WINNER]==WIN_REL
    rnk=json.loads((a/'ranks').read_bytes())
    assert [x['UserScreenName'] for x in rnk if x['Place']==1]==[WINNER]
    md=hashlib.sha256();rr=[]
    for i,(x,y,seed) in enumerate(zip(m,v,s,strict=True)):
        assert all(x[k]==y[k] for k in ('file','seed','K','T','D'))
        assert x['file']==f'{i:04d}' and seed==x['seed'] and y['status']=='ok'
        f=render/'cases'/(x['file']+'.txt');data=f.read_bytes();md.update(data)
        sh=hashlib.sha256(data).hexdigest();assert sh==y['input_sha']
        n,K,H,T,D=map(int,data.splitlines()[0].split());assert (n,H,K,T,D)==(20,1000,int(x['K']),int(x['T']),int(x['D']))
        c=int(y['new_valid_cost']);assert c>=mn[i] and int(y['planned_min'])==mn[i]
        assert relative(c,mn[i])==int(y['new_joint'])
        rr.append(dict(file=x['file'],seed=seed,input_sha=sh,input_path=str(f),K=K,T=T,D=D,
            old109_cost=c,old109_wall=y['wall'],old109_cpu=y['cpu'],old109_worker=int(y['worker']),
            old109_out_sha=y['out_sha'],old109_ops=int(y['ops']),old109_pours=int(y['pours']),
            history_min=mn[i],original_champion_cost=p[WINNER][i]))
    assert md.hexdigest()==META['ordered_inputs']
    assert len({r['input_sha'] for r in rr})==N
    assert sum(k6(r) for r in rr)==74 and sum(r['K']==6 for r in rr)==132
    assert sum(k4(r) for r in rr)==76 and sum(k5(r) for r in rr)==56
    av=[r['old109_cost'] for r in rr];assert sum(av)==OLD_ABS and totals(av,mn)==OLD_REL
    assert 1+sum(n>OLD_REL for n in hh.values())==OLD_RANK
    meta=dict(n=N,historic_entrants=PEOPLE,original_champion=WINNER,original_champion_relative=WIN_REL,
              old109_absolute=OLD_ABS,old109_relative=OLD_REL,rank=OLD_RANK,eligible=74,
              old109_ledger_sha=OLD_LEDGER,old109_summary_sha=OLD_SUMMARY,
              old109_column='new_valid_cost',historical_evidence_sha=META,formal_no_rerun=True)
    return rr,p,mn,hh,meta
def qtile(z,p):
    return z[max(0,math.ceil(len(z)*p)-1)]
def distribution(z):
    z=sorted(z)
    return (dict(n=len(z),min=z[0],p50=qtile(z,.50),p90=qtile(z,.90),p95=qtile(z,.95),
        p99=qtile(z,.99),max=z[-1],mean=sum(z)/len(z)) if z else dict(n=0))
def audit(manifest,p,mn,hh,meta,batch):
    rows={}
    cores=json.loads((batch/'run.json').read_bytes())
    for i in range(7):
        wd=batch/f'worker-{i}'
        for x in table(wd/'results.csv'):
            f=x['file'];assert f not in rows and int(f)%7==i==int(x['worker'])
            for kind in ('out','err','judge'):
                assert sha(wd/(f+'.'+kind))==x[kind+'_sha']
            rows[f]=x
    assert set(rows)=={a['file'] for a in manifest} and cores['worker_exit']==[0]*7
    m=[];a=[];s=[]
    for x in manifest:
        y=rows[x['file']]
        assert all(str(x[k])==y[k] for k in ('file','seed','input_sha','K','T','D'))
        e,old=y['status']=='ok',x['old109_cost'];c=int(y['cost'])
        assert bool(c)==e and k6(x)==bool(int(y['k6_eligible']))
        if e:
            assert c==int(y['official'])==int(y['independent_bits'])==int(y['independent_bfs'])>0
            assert 0<float(y['wall'])<3.0 and 0<int(y['ops'])<=x['T']
        assert k6(x) or not any(int(y[k]) for k in ('k6_ready','k6_done','k6_choice'))
        z=dict(x);z.update({k:v for k,v in y.items() if k not in ('file','seed','input_sha','K','T','D')})
        z.update(new_valid_cost=c, k6_scope=int(k6(x)), identical_out=int(x['old109_out_sha']==y['out_sha']),
            same_worker=int(x['old109_worker']==int(y['worker'])),
            wall_delta=float(y['wall'])-float(x['old109_wall']),wall_ratio=float(y['wall'])/float(x['old109_wall']),
            cpu_delta=float(y['cpu'])-float(x['old109_cpu']),abs_delta=c-old if e else '')
        m.append(z);a.append(old);s.append(c)
    mini=[min(t for t in b if t>0) for b in zip(mn,a,s,strict=True)]
    best={name:totals(v,mini) for name,v in p.items()}
    final=sorted(best.items(),key=lambda pair:(-pair[1],pair[0]))
    rk=lambda q:1+sum(z>q for z in best.values())
    new_score=totals(s,mini);old_score=totals(a,mini)
    for r,ci in zip(m,mini,strict=True):
        x=relative(r['old109_cost'],ci);y=relative(r['new_valid_cost'],ci)
        r.update(common_min=ci,old_relative=x,new_relative=y,relative_delta=y-x,
                 original_champion_common=relative(r['original_champion_cost'],ci))
    def stats(predicate):
        t=[r for r in m if predicate(r)];v=[r for r in t if r['new_valid_cost']>0]
        return dict(n=len(t),valid=len(v),same_worker=sum(r['same_worker'] for r in t),
          equivalent_output=sum(r['identical_out'] for r in t),
          abs_sum_old=sum(r['old109_cost'] for r in t),abs_sum_new_valid=sum(r['new_valid_cost'] for r in v),
          abs_wtl=[sum(r['abs_delta']<0 for r in v),sum(r['abs_delta']==0 for r in v),
                   len(t)-len(v)+sum(r['abs_delta']>0 for r in v)],
          relative_wtl=[sum(r['relative_delta']>0 for r in t),sum(r['relative_delta']==0 for r in t),
                        sum(r['relative_delta']<0 for r in t)],
          max_abs_worse=max((r['abs_delta'] for r in v),default=0),worst_relative=min((r['relative_delta'] for r in t),default=0),
          relative_delta=sum(r['relative_delta'] for r in t),q30_chosen=sum(r['k6_choice']=='30' for r in t),
          q30_complete=sum(r['k6_ready']=='1' and r['k6_done']=='1000' for r in t),
          k4_both=sum(r['k4_done19']==r['k4_done38']=='1000' for r in t),
          k5_both=sum(r['k5_done19']==r['k5_done38']=='1000' for r in t),
          old_wall=distribution([float(r['old109_wall']) for r in t]),
          new_wall=distribution([float(r['wall']) for r in t]),
          wall_delta=distribution([r['wall_delta'] for r in t]),
          wall_ratio=distribution([r['wall_ratio'] for r in t]),
          cpu_delta=distribution([r['cpu_delta'] for r in t]))
    slices={key:stats(pred) for key,pred in (
      ('all',lambda r:True),('k6_eligible',k6),('off',lambda r:not k6(r)),
      ('k6_exact_boundary',lambda r:k6(r) and r['T']==16006),('k6_highD',lambda r:k6(r) and r['D']>=2000),
      ('k6_ordinaryD',lambda r:k6(r) and r['D']<2000),
      ('existing_k4',k4),('existing_k5',k5),('short_k6',lambda r:r['K']==6 and r['T']<16006),
      ('all_off_K7plus',lambda r:r['K']>=7),('all_off_K4short',lambda r:r['K']==4 and not k4(r)),
      ('all_off_K5short',lambda r:r['K']==5 and not k5(r)),('all_off_K2K3',lambda r:r['K']<=3),
      ('shortT_any',lambda r:r['T']<=6000))}
    statuses=collections.Counter(r['status'] for r in m)
    peak={i:json.loads((batch/f'worker-{i}'/'resource.json').read_bytes()) for i in range(7)}
    summary=dict(**meta, statuses=statuses,formal_valid=sum(q>0 for q in s),
      old109_relative_on_common_min=old_score,new_relative_on_common_min=new_score,gain_on_common_min=new_score-old_score,
      old109_rank_on_common_min=rk(old_score),new_rank_equivalent=rk(new_score),ties_with_candidate=sum(v==new_score for v in best.values()),
      common_leader=final[0],original_champion_on_common=best[WINNER],gap_to_leader=final[0][1]-new_score,
      minima_changed=sum(x!=y for x,y in zip(mn,mini,strict=True)),strict_win=new_score>final[0][1],
      clock='own wall monotonic, identical pinned per-worker mapping; old historical timing was a separate run',
      off_wall_as_paired_descriptive_not_causal=True,historical_plus_s=PEOPLE+1,external_submission=False,slices=slices,
      peak_rss_kib_per_worker={str(i):z['peak_child_kib_including_judge'] for i,z in peak.items()},
      full_run_binary=cores['binary_sha'],full_run_source=cores['source_sha'])
    write_table(batch/'audit-cases.csv',m)
    write_table(batch/'off-time-all.csv',[{k:r[k] for k in ('file','seed','K','T','D','status','old109_worker','worker','same_worker',
       'old109_wall','wall','wall_delta','wall_ratio','old109_cpu','cpu','cpu_delta','identical_out','old109_cost',
       'new_valid_cost','relative_delta')} for r in m if not k6(r)])
    write_table(batch/'history-recalc.csv',[dict(name=u,original=hh[u],common=v,rank=rk(v)) for u,v in final])
    write_table(batch/'worst-relative.csv',sorted(m,key=lambda r:r['relative_delta'])[:25])
    write_table(batch/'worst-off-wall.csv',sorted([r for r in m if not k6(r)],key=lambda r:-r['wall_delta'])[:25])
    write_json(batch/'audit.json',summary)
    print(json.dumps(summary,sort_keys=True),flush=True)
def main():
    p=argparse.ArgumentParser();p.add_argument('mode', choices=('preflight','audit'));p.add_argument('data',type=Path)
    p.add_argument('baseline',type=Path);p.add_argument('verified',type=Path);p.add_argument('--batch',type=Path)
    z=p.parse_args();assert (os.environ.get('K6_FORMAL_APPROVAL'),os.environ.get('K6_FORMAL_LOCK'))==('approved','held')
    r,his,m,base,metadata=verify(z.baseline.resolve(),z.data.resolve())
    if z.mode=='preflight':
        z.verified.mkdir(exist_ok=False)
        write_table(z.verified/'formal.csv',r);write_json(z.verified/'preflight.json',metadata)
        u=table(HERE/'run/preregistered/solo9-planned.csv')
        assert not set(q['seed'] for q in u)&set(q['seed'] for q in r)
        print('formal preflight metadata verified',sha(z.verified/'formal.csv'),flush=True)
    else:
        assert [{k:str(v) for k,v in z.items()} for z in r]==table(z.verified/'formal.csv')
        assert json.loads((z.verified/'preflight.json').read_bytes())==metadata
        audit(r,his,m,base,metadata,z.batch)
if __name__=='__main__':main()
