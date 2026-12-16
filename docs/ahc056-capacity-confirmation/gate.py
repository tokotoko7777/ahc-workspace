import csv,json,re,sys
from pathlib import Path
from collections import Counter
p=Path(sys.argv[1]) if len(sys.argv)>1 else Path('results')
summary={};grps={'natural':60,'long':32};controls=('more','more255','shadow','base')
win=lose=0;passes=[]
max_runtime_candidate=0.;max_runtime_all=0.;all_unique=set()
def summary_arm(g,d,k):
 r=d[k];return dict(score=sum(int(x['score'])for x in r.values()),C=sum(int(x['C'])for x in r.values()),
 Q=sum(int(x['Q'])for x in r.values()),M=sum(int(x['M'])for x in r.values()),
 cpu_sum=sum(float(x['cpu'])for x in r.values()),wall_max=max(float(x['seconds'])for x in r.values()))
for g,n in grps.items():
 z=list(csv.DictReader((p/g/'scores.csv').open()))
 assert len(z)==n*5
 v={k:{}for k in (*controls,'chooseCap')}
 virtual=[]
 for x in z:
    assert x['file'] not in v[x['arm']] and x['steps']==x['X'] and float(x['seconds'])<2.
    v[x['arm']][x['file']]=x
    if x['arm']=='shadow':
       m=re.search(r'CAP_SHADOW (\d+) (\d+)',x['diag'])
       assert m and int(m[1])==int(x['score']) and int(m[2])<=int(m[1])
       virtual.append(int(m[2]))
 ids=[{r['seed']for r in v[k].values()}for k in v]
 assert all(len(i)==n and i==ids[0] for i in ids) and not all_unique&ids[0]
 all_unique|=ids[0]
 for k in v:
    for i in v[k]:assert v[k][i]['seed']==v['base'][i]['seed'] and v[k][i]['input_sha256']==v['base'][i]['input_sha256']
    assert len(v[k])==n
 info={k:summary_arm(g,v,k)for k in v}
 strong=min(controls,key=lambda k:info[k]['score'])
 c={i:int(x['score'])for i,x in v['chooseCap'].items()}
 comparisons={}
 for q in controls+('virtual-strong',):
    old={i:(min(int(v[k][i]['score'])for k in controls)if q=='virtual-strong' else int(v[q][i]['score']))for i in c}
    d={i:c[i]-old[i]for i in c}
    s=sum(d.values());ww=sum(x<0 for x in d.values());ll=sum(x>0 for x in d.values());tt=n-ww-ll
    positive=max(0,max(d.values()));fraction=max(0,max(x/old[i]for i,x in d.items()))
    comparisons[q]=dict(old_score=sum(old.values()),delta=s,win=ww,tie=tt,loss=ll,
     trim_largest_gain=s-min(0,min(d.values())),max_regress=positive,max_relative_regress=fraction,
     largest_gain=min(d.values()))
 a=comparisons[strong];win+=a['win'];lose+=a['loss']
 p_sum=a['delta']<=0
 p_trim=(g!='natural' or a['trim_largest_gain']<0)
 p_worst=(a['max_regress']<3 and a['max_relative_regress']<=0.15)
 passes.append(p_sum and p_trim and p_worst)
 max_runtime_candidate=max(max_runtime_candidate,info['chooseCap']['wall_max'])
 max_runtime_all=max(max_runtime_all,max(k['wall_max']for k in info.values()))
 summary[g]=dict(cases=n,strong=strong,arms=info,paired=comparisons,shadow_virtual_sum=sum(virtual),
      shadow_virtual_improves=sum(y<int(x['score']) for y,x in zip(virtual,[x for x in z if x['arm']=='shadow'])),
      group_pass=p_sum and p_trim and p_worst)
assert len(all_unique)==92
summary['gate_pass']=all(passes) and win>lose and max_runtime_candidate<=1.85
summary['total_win']=win;summary['total_loss']=lose
summary['candidate_max_wall']=max_runtime_candidate;summary['all_max_wall']=max_runtime_all
summary['official_ranking_evaluated']=False
print(json.dumps(summary,ensure_ascii=False,indent=2))
