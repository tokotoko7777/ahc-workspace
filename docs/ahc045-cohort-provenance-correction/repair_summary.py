import sys,json,gzip
from pathlib import Path
from collections import defaultdict
from classification import known
here=Path(__file__).resolve().parent
D=Path(sys.argv[1])
spec=json.loads((here/'ORIGINAL_GENERATION_SPEC.json').read_bytes())
X=known(D,spec)
def data(name,k=None):
    path=D/name
    a=path.read_bytes()
    z=json.loads(gzip.decompress(a) if name.endswith('.gz')else a)
    return z[k] if k is not None else z
def info(z):
    h=z.get('input_sha256',z.get('sha',z.get('entry',{}).get('sha256')))
    if h not in X:raise ValueError((h,z.keys()))
    return h,X[h]['class']
def was(z):
    if 'natural'in z:return 'natural'if z['natural']else'stress'
    p=z.get('tag',z.get('cohort'))
    if not p or p=='protected_lowL':return 'guard'
    return 'stress'if 'stress'in p else'natural'
def summary(r,extractor):
    if not r:return dict(cases=0,totals={})
    p=[extractor(x)for x in r]
    return dict(cases=len(r),totals={k:sum(t[k]for t in p)for k in p[0]})
def report(name,k,pick,extra=None):
    old=data(name,k)
    if extra:old=[t for t in old if extra(t)]
    records=[(t,info(t)[1],was(t))for t in old]
    u={c:{cl:summary([t for t,new,before in records if (new if c=='corrected'else before)==cl],pick)
                       for cl in ('natural','stress','unknown')}for c in ('old','corrected')}
    diff=[dict(case=t.get('case',t.get('name')),sha=info(t)[0],from_class=old,to_class=new)
             for t,new,old in records if old not in (new,'guard')]
    return dict(source=name,records=len(records),scores_unchanged=summary(old,pick),regroup=u,
                changed_class_only=diff)
def subtree(z):
    return dict(legacy=z['baseline'],**{f'local_{a}':x['bound']for a,x in enumerate(z['arms'])})
def leaf(z):
    return dict(legacy=z['original_bound'],**{f'transport_{a}':x['true_bound']for a,x in enumerate(z['arms'])})
def active(z):return {k:x['score']for k,x in z['results'].items()}
def passive(z):return dict(legacy=z['old_roads'],**{f'safe_{a}':x['roads']for a,x in enumerate(z['mode'])})
def headroom(z):
    return {k:z[k]for k in ('observed','exact_road','oracle_feasible','metric_forest_lower')}
def summarylegs(z):return {m:p['true_mst']for m,p in z['arms'].items()}
tag=['canonical_order_replay/subtree_crossover/FIXED_THIN.json',
     'canonical_order_replay/leaf_core_transport/LEAF43_THIN.json',
     'publish_passive_large_leaf_certificate/CERTIFIED43.json.gz',
     'publish_active_large_leaf_negative/ACTIVE12_FULL.json.gz',
     'multisite_transport/ASSESS.json','headroom_decomposition/HEADROOM.json','low_l_relay_tree/RESULT.json']
ALL={}
for name,k,fn in zip(tag,['rows','cases','data','result','rows','cases','rows'],
                 [subtree,leaf,passive,active,summarylegs,headroom,lambda r:r['outputs']],strict=True):
    ALL[name]=report(name,k,fn)
ALL['headroom_lowL_big_fixed_after_relabel']=report(tag[5],'cases',headroom,lambda t:'L3-4/big/'in t['cohort'])
ALL['headroom_L5_8_mixed_natural_unchanged']=report(tag[5],'cases',headroom,lambda t:t['cohort']=='L5-8/mixed/natural')
(here/'COHORT_CORRECTIONS.json').write_text(json.dumps(ALL,indent=2)+'\n')
for source,z in ALL.items():print(source,z['records'],z['regroup']['corrected']['natural'],z['regroup']['corrected']['stress'],z['scores_unchanged'],len(z['changed_class_only']))
