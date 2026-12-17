#!/usr/bin/env python3
"""Development decisions, not a contest score or a holdout."""
import argparse,csv,json,math
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('round',choices=['d2','d3'])
p.add_argument('--out',type=Path,required=True)
args=p.parse_args()
home=Path(__file__).resolve().parent.parent
a=args.round
active='mix' if a=='d2' else 'deferred'
expected={'incumbent','receipt','mix','mix_shadow'} if a=='d2' else {'incumbent','deferred','deferred_control'}
count=12+(15 if a=='d2' else 5)
by={}
for f in sorted((home/'results').glob(a+'-*.csv')):
 for x in csv.DictReader(f.open()):
  key=f.stem,x['file']
  r=by.setdefault(key,{})
  assert x['arm'] not in r
  r[x['arm']]=x
assert len(by)==count and all(set(v)==expected for v in by.values())
assert all(all(len({z[k] for z in v.values()})==1 for k in ('seed','input_sha','l','m')) for v in by.values())
def z(row,key):return int(row[key])
def table(data,arm):
    s=[r[arm] for r in data]
    res=dict(n=len(s),cost=sum(z(x,'score') for x in s))
    for x in ('queries','anchor_passive','anchor_members','anchor_core_core','anchor_bulk','active_probes',
              'active_moved','anchor_paid','anchor_paid_apply','anchor_gain','anchor_strict','three_gain',
              'deferred_slots','fill_mixed','fill_original','fill_exact_repair','fill_original_gain'):
      if x in s[0]:res[x]=sum(z(r,x) for r in s)
    res.update(maxwall=max(float(x['wall']) for x in s),max_cpu=max(float(x['solver_cpu']) for x in s),
               strict_cases=sum(z(x,'anchor_strict')>0 for x in s),
               members_changed_cases=sum(z(x,'anchor_members')>0 for x in s),
               using_candidate=sum(z(x,'active_probes')>0 or 'fill_mixed' in x and z(x,'fill_mixed')>0 for x in s),
               no_timeout=all(float(x['wall'])<2 for x in s))
    return res
def cmp(rows,b,c):
    old=[x[b] for x in rows];new=[x[c] for x in rows]
    f=[z(y,'score')-z(x,'score') for x,y in zip(old,new,strict=True)]
    base=sum(z(x,'score') for x in old)
    same=[d for d,x,y in zip(f,old,new,strict=True) if x['queries']==y['queries']]
    tape=[d for d,x,y in zip(f,old,new,strict=True) if x['query_hash']==y['query_hash']]
    return dict(n=len(f),delta=sum(f),pct=100*sum(f)/base,without_largest=sum(f)-min(f),
        win=sum(x<0 for x in f),tie=sum(x==0 for x in f),loss=sum(x>0 for x in f),
        worst=max(100*d/z(x,'score') for d,x in zip(f,old,strict=True)),
        same_q=len(same),same_q_delta=sum(same),same_tape=len(tape),same_tape_delta=sum(tape))
datas={}
for k,rs in [('natural',[v for (name,_),v in by.items() if 'natural' in name]),('stress',[v for (name,_),v in by.items() if 'natural' not in name]),
             ('all',list(by.values()))]:
 datas[k]=dict(arms={x:table(rs,x) for x in sorted(expected)},
               compared={x:cmp(rs,x,active) for x in sorted(expected-{active})})
for z0 in ('natural','stress'):
    assert datas[z0]['arms'][active]['n'] in (12,15,5)
allok=all(r['no_timeout'] for r in datas['all']['arms'].values())
N=datas['natural'];S=datas['stress']
checks={'natural_at_least_0_20_against_each':all(t['pct']<=-.20 for t in N['compared'].values()),
        'natural_same_count_improves':all(t['same_q']>0 and t['same_q_delta']<0 for t in N['compared'].values()),
        'natural_without_largest_improves':all(t['without_largest']<0 for t in N['compared'].values()),
        'natural_max_worst_under_3':all(t['worst']<3 for t in N['compared'].values()),
        'stress_aggregate_worst_at_most_0_25':all(t['pct']<=.25 for t in S['compared'].values()),
        'natural_same_dialogue_certified_strict':N['arms'][active]['strict_cases']>=1,
        'all_completed_legal_wall_lt2':allok}
o=dict(stage=a,stats=datas,tests=checks,promote_to_independent_holdout=all(checks.values()))
args.out.write_text(json.dumps(o,indent=2)+'\n')
for k,s in datas.items():
    print(k)
    for an,r in s['arms'].items():print('  ',an,r)
    for an,r in s['compared'].items():print('   compare:',an,r)
print(checks)
