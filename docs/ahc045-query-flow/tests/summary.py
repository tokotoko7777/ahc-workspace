#!/usr/bin/env python3
"""Summaries are derived from rows, including losses and initial group effects."""
import csv,sys,re,statistics,json,random,math
from pathlib import Path
from collections import Counter,defaultdict
def collect(files):
    obs=defaultdict(dict)
    for p in files:
        for r in csv.DictReader(Path(p).open()):
            k=r['seed'];a=r['arm'];assert a not in obs[k]
            obs[k][a]=r
    return obs
def data(obs,a):
    z=[v[a] for v in obs if a in v]
    if not z:return {}
    s=lambda f:sum(int(r[f]) for r in z)
    stats=dict(n=len(z),score=s('score'),initial=s('initial'),final_mst=s('final_mst'),queries=s('queries'),max_queries=max(int(r['queries']) for r in z),early=s('early'),active=sum(int(r['early'])>0 for r in z),zero_scope=sum(int(r['early'])==0 and int(r['scope']) for r in z),cap_hit=sum(int(r['early'])==int(r['cap'])>0 for r in z),cover=s('active'),samples=s('samples'),challenges=s('ineq'),regions=s('regions'),commits=s('commits'),late_gain=s('late_gain'),cut_gain=s('cut_gain'))
    for f in ('wall','solver_cpu','early_us','prep','first_us','last_us','select','io'):
        x=[float(j[f]) for j in z if float(j[f])>0]
        if x:stats[f]=dict(mean=sum(x)/len(x),max=max(x),median=statistics.median(x))
    return stats
def compare(obs,a,b,f='score'):
    z=[v for v in obs if a in v and b in v]
    if not z:return {}
    assert all(d[a]['input_sha']==d[b]['input_sha'] for d in z)
    xs=[int(d[a][f]) for d in z];ys=[int(d[b][f]) for d in z];d=[x-y for x,y in zip(xs,ys)]
    if not all(ys):return dict(n=len(d),a=sum(xs),b=sum(ys),delta=sum(d),p=100*sum(d)/sum(ys) if sum(ys) else None)
    worst=max(range(len(xs)),key=lambda i:xs[i]/ys[i])
    return dict(n=len(d),a=sum(xs),b=sum(ys),delta=sum(d),p=100*sum(d)/sum(ys),unweighted_ratio=100*statistics.mean(x/y-1 for x,y in zip(xs,ys)),W=sum(v<0 for v in d),T=d.count(0),L=sum(v>0 for v in d),drop_win=sum(d)-min(d),worst=100*(xs[worst]/ys[worst]-1),worst_seed=z[worst][a]['seed'],same_early=sum(i[a]['early_hash']==i[b]['early_hash'] for i in z),same_init=sum(i[a]['initial_hash']==i[b]['initial_hash'] for i in z),same_final=sum(i[a]['group_hash']==i[b]['group_hash'] for i in z),same_q=sum(i[a]['queries']==i[b]['queries'] for i in z))
def blocks(raw,primary,ref='old_audit'):
    z=list(raw.values())
    out={'all':z,'eligible':[r for r in z if int(r[ref]['scope'])], 'zero':[r for r in z if int(r[ref]['scope']) and int(r[ref]['early'])==0],'positive':[r for r in z if int(r[ref]['early'])],'outside':[r for r in z if not int(r[ref]['scope'])]}
    return {k:v for k,v in out.items() if v}
def main():
    trial,primary,*ss=sys.argv[1:];groups={}
    full={}
    for path in ss:
        y=collect([path]);full.update(y);groups[Path(path).stem]=list(y.values())
    groups.update(blocks(full,primary,'old_audit' if 'old_audit' in next(iter(full.values())) else 'fused'))
    arms=list(dict.fromkeys(a for v in full.values() for a in v))
    res={}
    for k,z in groups.items():
        if not z:continue
        stats={a:data(z,a) for a in arms}
        vs={a:{v:compare(z,primary,a,v) for v in ['score','initial','final_mst','init_small']} for a in arms if a!=primary}
        res[k]=dict(stats=stats,vs=vs)
        print(k,len(z),primary,'vs',end=' ')
        for a,v in vs.items():
            d=v['score']
            if not d:continue
            print(a,'%+.2f%%'%d['p'],f"{d['W']}:{d['T']}:{d['L']}",end='; ')
        print()
    for a,u in res['all']['stats'].items():
        print(a,u['n'],u['score'],u['initial'],u['early'],u['active'],u['cap_hit'],u['queries'],u['samples'],u['regions'],f"{u['wall']['max']:.4f}")
    (Path('results')/(trial+'-summary.json')).write_text(json.dumps(res,indent=1)+'\n')
if __name__=='__main__':main()
