#!/usr/bin/env python3
"""Summarize the existing-cohort repeat without silently skipping cases."""
import argparse,collections,hashlib,json,random,statistics
from pathlib import Path
A=('base','base2','strong','joint_shadow','joint')
sha=lambda b:hashlib.sha256(b).hexdigest()
def pct(delta,base):return 100*delta/base
def quantile(x,p):return sorted(x)[max(0,min(len(x)-1,round(p*(len(x)-1))))]
def summarize(rows):
    if not rows:return {'cases':0}
    n=len(rows)
    base={a:[x['arms'][a]['score'] for _,x in rows] for a in A}
    base['per_case_strongest']=[min(a,b) for a,b in zip(base['strong'],base['joint_shadow'])]
    overall={k:sum(v) for k,v in base.items()}
    wr={a:{'n':n,'score':overall[a],
           'max_wall':max(x['arms'][a]['wall'] for _,x in rows),
           'median_wall':statistics.median(x['arms'][a]['wall'] for _,x in rows),
           'max_cpu':max(x['arms'][a]['cpu'] for _,x in rows),
           'min_internal_headroom_us':min(x['arms'][a]['model_headroom_us'] for _,x in rows),
           'Q':sum(x['arms'][a]['queries'] for _,x in rows),
           'before_minimum_headroom_100ms':sum(x['arms'][a]['model_headroom_us']<100000 for _,x in rows),
           'late_core_queries':sum(x['arms'][a]['qflow'][23] for _,x in rows),
           'late_core_moves':sum(x['arms'][a]['qflow'][24] for _,x in rows),
           'late_core_fired':sum(x['arms'][a]['qflow'][24]>0 for _,x in rows),
           } for a in A}
    reference=['strong','joint_shadow','per_case_strongest','base']
    delta={k:[i-j for i,j in zip(base['joint'],base[k])] for k in reference}
    aa=[b-a for a,b in zip(base['base'],base['base2'])]
    bootstrap={k:[] for k in reference};aa_sim=[]
    rng=random.Random(20261218111145)
    for _ in range(16000):
        j=rng.choices(range(n),k=n)
        aa_sim.append(abs(pct(sum(aa[i] for i in j),sum(base['base'][i] for i in j))))
        for k in reference:
            bootstrap[k].append(-pct(sum(delta[k][i] for i in j),sum(base[k][i] for i in j)))
    noise=max(abs(pct(sum(aa),overall['base'])),quantile(aa_sim,.95))
    diag={'signed_total':sum(aa),'signed_pct':pct(sum(aa),overall['base']),
          'casewise_mean_abs_pct':statistics.mean(abs(pct(a,b)) for a,b in zip(aa,base['base'])),
          'bootstrapped_absolute_pct_95':quantile(aa_sim,.95),'effective_noise_ceiling_pct':noise,
          'identical_pre_adaptive_query_prefix_count':sum(x['match']['base2'] for _,x in rows)}
    comp={}
    for k in reference:
        ds=delta[k]
        worst=max(range(n),key=lambda j:ds[j]/base[k][j])
        best=min(range(n),key=lambda j:ds[j])
        lower=quantile(bootstrap[k],.05);change=pct(sum(ds),overall[k])
        comp[k]={'delta':sum(ds),'candidate_pct':change,'improvement_rate_lower_one_sided_95':lower,
          'exceeds_AA95_noise':lower>noise,'W':sum(z<0 for z in ds),'T':ds.count(0),'L':sum(z>0 for z in ds),
          'one_case_best_omitted':sum(ds)-min(ds),'largest_gain_case':rows[best][0]['split']+'/'+rows[best][0]['file'],
          'worst_case':rows[worst][0]['split']+'/'+rows[worst][0]['file'],
          'worst_pct':pct(ds[worst],base[k][worst])}
    return dict(cases=n,arms=wr,AA=diag,vs=comp)

def main():
    p=argparse.ArgumentParser()
    for k in ('manifest','running','out'):p.add_argument(k,type=Path)
    p.add_argument('--partial',action='store_true',help='status only; cannot pass repeat gate')
    a=p.parse_args();meta=json.loads(a.manifest.read_text());rows=[]
    for j in meta:
        f=a.running/(j['split']+'-'+j['file']+'.json')
        if a.partial and not f.is_file():continue
        z=json.loads(f.read_text())
        assert z['sha256']==j['sha256'] and set(z['arms'])==set(A)
        rows.append((j,z))
    if not a.partial:assert len(rows)==len(meta)==48
    cohort={'all':rows,'natural':[z for z in rows if not z[0]['flags']],
            'stress':[z for z in rows if z[0]['flags']],
            'focus':[z for z in rows if z[0]['large_road_share']>=.6 and int(z[0]['L'])<=6],
            'natural_focus':[z for z in rows if not z[0]['flags'] and z[0]['large_road_share']>=.6 and int(z[0]['L'])<=6],
            'natural_large_L':[z for z in rows if not z[0]['flags'] and int(z[0]['L'])>6]}
    s={k:summarize(v) for k,v in cohort.items()}
    gate={'complete':not a.partial and len(rows)==48}
    for cohort_name in ('natural','focus'):
        o=s[cohort_name]
        for k in ('strong','joint_shadow'):
            cond=o.get('vs',{}).get(k,None)
            gate[f'{cohort_name}_vs_{k}']=None if not cond else (
                 cond['candidate_pct'] < -0.6 and cond['one_case_best_omitted']<0
                 and cond['W']*2>=o['cases'] and cond['worst_pct']<=4 and cond['exceeds_AA95_noise'])
    if rows:
        z=s['all']['arms']['joint']
        gate['headroom']=z['min_internal_headroom_us']>=100000 and z['max_wall']<1.9
    guard=all(gate.values()) and all(gate[k] is not None for k in gate)
    result={'expected':len(meta),'cases':len(rows),'manifest':sha(a.manifest.read_bytes()),
           'variant_hashes':json.loads((a.running/'meta.json').read_text())['arms'],
           'strict_repeat_gate_candidate':guard,'gate_conditions':gate,'summaries':s}
    a.out.write_text(json.dumps(result,indent=2)+'\n')
    for k,v in s.items():
        if v['cases']: print(k,v['cases'],{a:z['score'] for a,z in v['arms'].items()},
             {a:(round(z['candidate_pct'],3),round(z['improvement_rate_lower_one_sided_95'],3),z['W'],z['T'],z['L'])
                  for a,z in v['vs'].items()},'A/A width',round(v['AA']['effective_noise_ceiling_pct'],3))
    print('REPEAT_GATE',guard,gate)
if __name__=='__main__':main()
