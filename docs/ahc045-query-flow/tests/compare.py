"""Print aligned score, count, timing, exposed shadow and strata. No case-based choice."""
import argparse,csv,json,statistics,sys
from pathlib import Path
from collections import Counter
from summary import collect,compare
p=argparse.ArgumentParser()
p.add_argument('label');p.add_argument('files',nargs='+');p.add_argument('--old',default='base')
p.add_argument('--arms',nargs='+')
a=p.parse_args()
raw={};by={}
for f in a.files:
    f=Path(f)
    z=collect([f])
    assert not (set(z)&set(raw)),f
    raw.update(z);by[f.stem]=list(z.values())
all_arms=a.arms or sorted({x for g in raw.values() for x in g})
def ready(R):return [u for u in R if all(t in u for t in all_arms)]
blocks={'all':ready(raw.values()),'natural':ready([u for k,v in by.items() if 'nat' in k for u in v])}
blocks.update((k,ready(v)) for k,v in by.items())
cond={
    'l_le6':lambda m,l,c:l<=6,
    'l_ge7':lambda m,l,c:l>=7,
    'm_le49':lambda m,l,c:m<=49,
    'm_50_149':lambda m,l,c:50<=m<=149,
    'm_150_299':lambda m,l,c:150<=m<=299,
    'm_ge300':lambda m,l,c:m>=300,
    'eligible':lambda m,l,c:c>=400,
}
for k,fn in cond.items():
    blocks[k]=[u for u in blocks['all'] if fn(*[int(u[a.old][x]) for x in ['m','l','cover']])]
result={}
for name,v in blocks.items():
    if not v:continue
    result[name]={}
    print(name,len(v))
    for arm in all_arms:
        z=[r[arm] for r in v]
        m=lambda k:sum(int(x.get(k,0)) for x in z)
        info=dict(n=len(z),max_wall=max(float(x['wall']) for x in z),mean_wall=statistics.mean(float(x['wall']) for x in z),max_cpu=max(float(x['solver_cpu']) for x in z),late=sum(int(x.get('final',0))-int(x.get('late',0)) for x in z if int(x.get('late',0))>=0),score=m('score'),initial=m('initial'),final_mst=m('final_mst'),questions=m('queries'),early=m('early'),small_q=sum(int(x['small'])-int(x['boundary']) for x in z if int(x['small'])>=0),free=sum(max(0,400-int(x['queries'])) for x in z),shadow=m('shadow_score'),
          exposed=dict((h,m(h)) for h in ('passive','far_solved','far_q','near_solved','near_q','near_gain','near_positive','tree_q','tree_gain','core_q','core_gain','repart_gain','three_gain','three_changes','disconnected_q','disconnected_gain','multi_windows','core_positive')))
        for k in ['score','initial','final_mst']:info[k+'_pair']=compare(v,arm,a.old,k)
        same=[u for u in v if u[arm]['queries']==u[a.old]['queries']]
        atmost=[u for u in v if int(u[arm]['queries'])<=int(u[a.old]['queries'])]
        info['same_actual_q_vs_base']=compare(same,arm,a.old)
        info['atmost_base_actual_q']=compare(atmost,arm,a.old)
        info['eq_early_batch']=compare([u for u in v if u[arm]['early']==u[a.old]['early']],arm,a.old)
        info['same_early_hash']=sum(u[arm]['early_hash']==u[a.old]['early_hash'] for u in v)
        result[name][arm]=info
        r=info['score_pair'];x=info['exposed']
        print(f"{arm:17} {r['p']:+6.3f}% {r['W']:>3}/{r['T']:>2}/{r['L']:>3} worst={r['worst']:.3f}  Q={info['questions']} E={info['early']} sameQ={len(same)} grant={x['tree_gain']}/{x['core_gain']}  maxW={info['max_wall']:.4f}")
Path('results/'+a.label+'-summary.json').write_text(json.dumps(result,indent=1)+'\n')
