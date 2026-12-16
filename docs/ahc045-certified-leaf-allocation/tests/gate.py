import csv,json,math,sys
from pathlib import Path
p=Path(sys.argv[1])
gate={}
def delta(data,a,b):
    ds=[int(z[a]['score'])-int(z[b]['score']) for z in data]
    absolute=sum(int(z[b]['score']) for z in data)
    return dict(
        ds=sum(ds),percent=100*sum(ds)/absolute, count=len(data),
        wins=sum(x<0 for x in ds),losses=sum(x>0 for x in ds),ties=ds.count(0),
        trimmed=sum(ds)-min(ds),
        worst=max(100*d/int(z[b]['score']) for z,d in zip(data,ds,strict=True)))
sets={}
for s in ('hold_nat','hold_150','hold_300','hold_375'):
    cases={}
    for row in csv.DictReader((p/(s+'.csv')).open()):
        f=cases.setdefault(row['seed'],{})
        assert row['arm'] not in f
        f[row['arm']]=row
        assert row['exact_small']==row['eligible_small'] and int(row['queries'])<=int(row['q'])
    expected=56 if s=='hold_nat' else 12
    assert len(cases)==expected and all(set(z)=={'candidate','old','more','shadow','greedy'} for z in cases.values())
    sets[s]=list(cases.values())
C='candidate'
d=sets['hold_nat']
all_data=sum(sets.values(),[])
assert len(set(z[C]['seed'] for z in all_data))==92
controls=['old','more','shadow']
natural={j:delta(d,C,j) for j in controls+['greedy']}
for j in ('old','shadow'):
    x=natural[j]
    gate['natural_'+j]=x['percent']<=-.15 and x['trimmed']<0 and x['wins']>x['losses']
gate['natural_more']=natural['more']['ds']<0
stress=sum((sets[s] for s in ('hold_150','hold_300','hold_375')),[])
cohorts={s:{j:delta(sets[s],C,j) for j in controls+['greedy']} for s in sets if s!='hold_nat'}
gate['stress_totals']=all(delta(stress,C,j)['ds']<0 for j in controls)
gate['stress_no_gross_group_reversal']=all(x['shadow']['percent']<=.20 for x in cohorts.values())
adverse={j:delta(all_data,C,j)['worst'] for j in controls}
gate['no_gross_single_regression']=max(adverse.values())<3.0
wall=max(float(z[C]['wall']) for z in all_data)
gate['max_wall']=wall<=1.85
late={k:sum(int(z[C][k]) for z in all_data) for k in ('late_gain','late_actions','late_ties','late_larger')}
gate['certification']=late['late_actions']>0 and late['late_gain']>0
print(json.dumps(dict(check=gate,pass_gate=all(gate.values()),natural=natural,stress=cohorts,wall=wall,
    adverse=adverse,late=late),indent=2))
