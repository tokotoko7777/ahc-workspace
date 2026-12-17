import argparse,csv,json,math,statistics
from pathlib import Path
import numpy as np

def load(p):
    rows={}
    for l in p.read_text().splitlines():
        r=json.loads(l);a=r['arm'];case=r['case']
        d=rows.setdefault(case,{})
        assert a not in d;d[a]=r
    assert len(rows)==18 and all(len(x)==4 for x in rows.values())
    return rows

def aggregate(R,which):
    work=[]
    for name,d in R.items():
        if not name.startswith(which):continue
        Q=dict()
        for tag,z in d.items():
            assert len(z['metrics'])==24 and z['reps']==24 and z['legal']
            q=dict(avg=np.array(z['metrics']).mean(axis=0),actual=np.array(z['metrics'])[0],
                   pre_cost=z['cost'],absolute=z['score'],joint=z['joint_info_ub'],marginal=z['marginal_info_lb'],
                   ceiling=z['noiseless_phase_info'],alias=z['ceil_unique_positions'])
            Q[tag]=q
        budget=Q['periodic']['pre_cost']
        assert budget==Q['other']['pre_cost'] and 0<budget<=1
        Q['matched_dig']={k:(1-budget)*Q['off'][k]+budget*Q['dig'][k] for k in Q['off']}
        work.append((name,Q))
    return work

def counts(x,eps=1e-10):
    return [int(sum(t>eps for t in x)),int(sum(abs(t)<=eps for t in x)),int(sum(t< -eps for t in x))]

def summary(rows):
    keys=('off','dig','matched_dig','other','periodic')
    data={}
    for a in keys:
        r=[d[a] for _,d in rows]
        C=sum(z['pre_cost'] for z in r)
        joint=sum(z['joint'] for z in r);marg=sum(z['marginal'] for z in r)
        data[a]=dict(n=len(r),c=C,joint=joint,marg=marg,joint_per_cost=joint/C if C else 0.,
            marg_lb_per_cost=marg/C if C else 0.,loss=np.stack([z['avg'] for z in r]).mean(axis=0).tolist(),
            actual_loss=np.stack([z['actual'] for z in r]).mean(axis=0).tolist(),
            absolute_sum=sum(z['absolute'] for z in r),
            mean_distinct_ratio=statistics.mean(z['alias'] for z in r),noiseless_individual_bits=statistics.mean(z['ceiling'] for z in r))
    comparisons={}
    for b in ('off','dig','matched_dig','other'):
        g=np.stack([d[b]['avg']-d['periodic']['avg'] for _,d in rows])
        a=np.stack([d[b]['actual']-d['periodic']['actual'] for _,d in rows])
        names=[h for h,_ in rows]
        i=int(np.argmax(g[:,0]));j=int(np.argmin(g[:,0]))
        comparisons[b]=dict(gains=g.mean(axis=0).tolist(),wins_ties_losses=counts(g[:,0]),
           nll_excluding_max=float(g[:,0].sum()-g[i,0]),nll_largest=float(g[i,0]),largest_case=names[i],
           nll_worst=float(g[j,0]),worst_case=names[j],actual_only_gains=a.mean(axis=0).tolist(),
           actual_only_wins_ties_losses=counts(a[:,0]))
    return dict(arms=data,periodic_gain=comparisons)
def main():
    p=argparse.ArgumentParser();p.add_argument('detail',type=Path);p.add_argument('out',type=Path);a=p.parse_args()
    src=load(a.detail)
    nat=aggregate(src,'natural');stress=aggregate(src,'stress')
    assert len(nat)==12 and len(stress)==6
    d={k:summary(r) for k,r in [('natural',nat),('stress',stress)]}
    gates={}
    for b in ('other','matched_dig'):
       n=d['natural']['periodic_gain'][b];s=d['stress']['periodic_gain'][b]
       gates[b]=dict(joint_mi=d['natural']['arms']['periodic']['joint_per_cost']>=d['natural']['arms'][b]['joint_per_cost'],
          nll=n['gains'][0]>0.,nll_outlier=n['nll_excluding_max']>0.,brier=n['gains'][1]>0.,
          count=n['wins_ties_losses'][0]>=7,stress_brier=s['gains'][1]>=-.01,stress_nll_max=s['nll_worst']>=-.10)
    gates={k:{u:bool(v) for u,v in z.items()} for k,z in gates.items()}
    d['gate']=gates;d['pass']=all(all(y.values()) for y in gates.values())
    d['verifications']=72
    a.out.mkdir(exist_ok=False)
    (a.out/'summary.json').write_text(json.dumps(d,indent=2,sort_keys=True)+'\n')
    fields=['stratum','case','N','M','eps','arm','prefix_cost','abs_score','drills','surveys','ops','joint_bit',
            'field_mi_lower_bit','nll_actual','brier_actual','nll_24','brier_24','true_prob_24','actions_sha256']
    with (a.out/'cases.csv').open('w') as f:
        w=csv.writer(f,lineterminator='\n');w.writerow(fields)
        for name,x in src.items():
            for arm,y in x.items():
                z=y['meta'];act=y['metrics'][0];avg=np.array(y['metrics']).mean(axis=0)
                w.writerow([y['scope'],name,z['N'],z['M'],z['eps'],arm,y['cost'],y['score'],y['drills'],y['surveys'],y['ops'],
                           y['joint_info_ub'],y['marginal_info_lb'],act[0],act[1],*avg,y['action_sha256']])
    with (a.out/'cost_control.csv').open('w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['case','same_cost','dig_probability','periodic_abs','other_abs','actual_dig_abs','off_abs','mixed_expect_abs'])
        for name,x in nat+stress:
            w.writerow([name,x['periodic']['pre_cost'],x['periodic']['pre_cost'],x['periodic']['absolute'],x['other']['absolute'],
                        x['dig']['absolute'],x['off']['absolute'],x['matched_dig']['absolute']])
    for c in ('natural','stress'):
        print(c)
        for k,x in d[c]['arms'].items():
            print(k,'cost',round(x['c'],6),'joint',round(x['joint'],6),'field_lower',round(x['marg'],6),
                'loss',*[round(v,9) for v in x['loss']],'abs',x['absolute_sum'])
        for k,x in d[c]['periodic_gain'].items():
            print('vs',k,'gain',x['gains'][:2],x['wins_ties_losses'],'exmax',round(x['nll_excluding_max'],7),
                'worst',round(x['nll_worst'],7),x['worst_case'])
    print('GATE',d['pass'],gates)
if __name__=='__main__':main()
