#!/usr/bin/env python3
import csv,hashlib,json,math,random,sys,statistics
from pathlib import Path
d=Path(sys.argv[1]);tests=list(csv.DictReader((d/'scores.csv').open()))
for r in tests:
    for k in ('score','done','eligible','position','chosen','ops','pours','T','build_us','q19_done','q38_done','integer','q19','q38'):
        r[k]=int(r[k])
    for k in ('wall_s','cpu_s'):r[k]=float(r[k])
assert len(tests)==216
by_case={}
for p in tests:
  q=by_case.setdefault(p['case'],{})
  assert p['mode'] not in q
  q[p['mode']]=p
assert len(by_case)==56
yes=[x for x in by_case.values() if 'B' in x]
no=[x for x in by_case.values() if 'B' not in x]
assert len(yes)==40 and len(no)==16
assert by_case.keys()
assert set(tuple(sorted(x)) for x in yes)=={('A','B','D')}
assert set(tuple(sorted(x)) for x in no)=={('A1','A2','D1','D2','FA','FD')}
groups_yes={g:[] for g in ('nat','boundary','expensive')}
groups_no={g:[] for g in ('short','edge','kshort','klong')}
for c in yes:
    _,g=c['A']['group'].rsplit('-',1);groups_yes[g].append(c)
for c in no:
    _,g=c['A1']['group'].rsplit('-',1);groups_no[g].append(c)
assert [len(g) for g in groups_yes.values()]==[24,8,8] and [len(g) for g in groups_no.values()]==[4,4,4,4]
cmp_val={}
def compare(b,cases):
    x=[c[b]['score']-c['D']['score'] for c in cases]
    av=sum(c[b]['score'] for c in cases)
    return dict(reference=av,candidate=av-sum(x),gain=sum(x),gain_pct=100*sum(x)/av,
                wins=sum(p>0 for p in x),losses=sum(p<0 for p in x),ties=x.count(0),
                max_excluded=sum(x)-max(x),max_drop=max(0,-min(x)))
pos_ok=True
for b in 'AB':
    population=compare(b,yes)
    detail={g:compare(b,x) for g,x in groups_yes.items()}
    okay=(population['losses']==0 and population['wins']>=32 and population['max_excluded']>0 and
        detail['nat']['gain_pct']>=15 and detail['nat']['max_excluded']>0 and
        detail['boundary']['gain_pct']>=5 and detail['expensive']['gain_pct']>=5)
    cmp_val[b]=dict(pooled=population,groups=detail,ok=okay);pos_ok&=okay
cross=[min(c['D']['q19'],c['D']['integer'])-c['D']['score'] for c in yes]
assert min(cross)>=0
same_run=sum(q>0 for q in cross)>=20
complete=all([all(c[a]['q19_done']==c[a]['q38_done']==1000 and c[a]['q19']<2**63-1 and c[a]['q38']<2**63-1 for a in 'BD') for c in yes])
pos_ops=all([c['D']['pours']<=1003 and c['D']['ops']<=c['D']['T'] for c in yes if c['D']['chosen']])
controls_errors=[];diffs=[];fixed_ok=True;neg_zero=True
for g,samples in groups_no.items():
 for c in samples:
    a1,a2,x1,x2=[c[p]['score'] for p in ('A1','A2','D1','D2')]
    A=[a1,a2];D=[x1,x2]
    cma,cmx=sum(map(math.log,A))*.5,sum(map(math.log,D))*.5
    mean_D_minus_A=cmx-cma
    a_width=abs(math.log(a1)-math.log(a2));d_width=abs(math.log(x1)-math.log(x2))
    tail=math.log(max(D)/min(A))-math.log(max(A)/min(A))
    fixed=(c['FA']['out_sha']==c['FD']['out_sha'] and c['FA']['score']==c['FD']['score']
        and c['FA']['done']==c['FD']['done'] and c['FA']['integer_hash']==c['FD']['integer_hash']
        and c['FA']['candidate_hash']==c['FD']['candidate_hash'])
    zero=all([p['eligible']==p['build_us']==p['chosen']==p['q19_done']==p['q38_done']==0 for p in c.values()])
    fixed_ok&=fixed;neg_zero&=zero
    diffs.append(dict(group=g,case=c['A1']['case'],A1=a1,A2=a2,D1=x1,D2=x2,
                      A2_minus_A1=a2-a1,A_abs_diff=abs(a2-a1),D_abs_diff=abs(x2-x1),
                      live_A_same_hash=c['A1']['out_sha']==c['A2']['out_sha'],
                      live_D_same_hash=c['D1']['out_sha']==c['D2']['out_sha'],
                      A_range_log=a_width,D_range_log=d_width,mean_log_D_minus_A=mean_D_minus_A,
                      DD_minus_AA_log=d_width-a_width,tail_log=tail,fixed=fixed,zero=zero))
for g in groups_no:
    x=[c for c in diffs if c['group']==g]
    controls_errors.append((g,x))
# Equal group weighting; group size is also equal (4). Paired resampling of complete seeds.
def bs(key):
    rng=random.Random(660482019)
    trials=[]
    for _ in range(20000):
        t=0.
        for _,x in controls_errors:
            z=sum(rng.choice(x)[key] for _ in range(len(x)))/len(x)
            t+=z/len(controls_errors)
        trials.append(t)
    trials.sort()
    return dict(mean=sum(statistics.mean(p[key] for p in q) for _,q in controls_errors)/len(controls_errors),
                upper95=trials[math.ceil(.95*len(trials))-1])
mean=bs('mean_log_D_minus_A');disp=bs('DD_minus_AA_log')
tail=max(x['tail_log'] for x in diffs)
local_stats=dict(**{g:dict(A_A_raw=[x['A2_minus_A1'] for x in r],
                            abs_A_A_min=min(x['A_abs_diff'] for x in r),
                            abs_A_A_max=max(x['A_abs_diff'] for x in r),
                            local_tail=max(x['tail_log'] for x in r)) for g,r in controls_errors})
guard=fixed_ok and neg_zero and mean['upper95']<=math.log1p(.002) and disp['upper95']<=math.log1p(.002) and tail<=math.log1p(.02)
max_wall=max(x['wall_s'] for x in tests);max_live=max(x['wall_s'] for x in tests if x['trial']!='fixed')
max_build=max(x['build_us'] for x in tests)
verdict=pos_ok and complete and same_run and pos_ops and guard and max_wall<=2.60 and max_build<=80000
z=dict(eligible=cmp_val,complete=complete,all_applicable_conditions=pos_ok and complete and same_run and pos_ops,
       positive_same_run_wins=sum(p>0 for p in cross),positive_same_run_gain=sum(cross),max_wall=max_wall,max_live_wall=max_live,
       max_build=max_build,guard_fixed_identical=fixed_ok,guard_zero=neg_zero,guard_mean=mean,guard_dispersion=disp,guard_max_tail=tail,
       guard_pass=guard,guard_local=local_stats,independent_pass=verdict,rows=len(tests))
with (d/'guard_diffs.csv').open('w') as f:
    w=csv.DictWriter(f,diffs[0].keys());w.writeheader();w.writerows(diffs)
(d/'summary.json').write_text(json.dumps(z,indent=2,sort_keys=True)+'\n')
print(json.dumps(z,indent=2,sort_keys=True))
