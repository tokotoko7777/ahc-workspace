"""Explanatory report after the exact full replay, not a selection metric."""
import argparse,re,collections,csv,json,statistics
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('audit',type=Path);p.add_argument('old',type=Path);p.add_argument('raw',type=Path)
a=p.parse_args()
def table(d,glob):
    out={}
    for f in sorted(d.glob(glob)):
        for r in csv.DictReader(f.open()):
            k=r['file'];assert k not in out
            out[k]=r
    assert len(out)==3000
    return out
R=table(a.audit,'cases-*.csv')
O=table(a.old,'cases-*.csv')
T=table(a.raw,'formal-*.csv')
all_rows=[]
for i,z in R.items():
    old=O[i];raw=T[i]
    assert z['input_sha']==old['input_sha']==raw['input_sha']
    assert int(z['incumbent'])==int(old['candidate']) and z['candidate']==raw['score']
    diag=raw['diag'];M=re.search(r'IRSCOPE ([0-9]+) ([01]);',diag)
    E=re.search(r'IREARLY ([0-9 ]+);',diag)
    if M:
        cover,sw=map(int,M.groups())
        assert bool(sw)==(2*cover>=int(raw['n']))
    else:
        cover=sw=0
    I=re.search(r'IRGROUP ([^;]+);',diag)
    actual_q=int(z['queries']);prior_q=int(old['queries'])
    actual=int(z['candidate']);prior=int(z['incumbent'])
    common=int(z['mutual_basis'])
    def point(v):return (2*10**9*common+v)//(2*v)
    all_rows.append(dict(file=i,m=int(z['m']),l=int(z['l']),w=int(z['w']),a=actual,b=prior,d=actual-prior,
                        group_coverage=cover,switched=sw,early_q=int(E[1].split()[0]) if E else 0,
                        q=actual_q,old_q=prior_q,
                        points=point(actual)-point(prior),
                        group_commits=int(I[1].split()[7]) if I else 0,
                        group_moves=int(I[1].split()[10]) if I else 0,
                        region_tries=int(I[1].split()[4]) if I else 0,
                        reuse_actions=int(z['reuse_actions']),reuse_exact_saving=int(z['cut_gain']),
                        wall=float(z['wall']),cpu=float(z['cpu'])))
def reduce(rs):
    if not rs:return dict(n=0)
    a=sum(x['a'] for x in rs);b=sum(x['b'] for x in rs)
    worst=max(rs,key=lambda x:x['d']/x['b'])
    wins=sum(x['d']<0 for x in rs);losses=sum(x['d']>0 for x in rs)
    return dict(n=len(rs),raw_new=a,raw_old=b,delta=a-b,pct=100*(a-b)/b,
              w=wins,t=len(rs)-wins-losses,l=losses,
              rel_delta=sum(x['points'] for x in rs),new_queries=sum(x['q'] for x in rs),
              old_queries=sum(x['old_q'] for x in rs),early_queries=sum(x['early_q'] for x in rs),
              early_case_count=sum(x['early_q']>0 for x in rs),
              group_commits=sum(x['group_commits'] for x in rs),
              membership_changes_with_repetition=sum(x['group_moves'] for x in rs),
              region_tries=sum(x['region_tries'] for x in rs),reuse_actions=sum(x['reuse_actions'] for x in rs),
              certified_tail_saving=sum(x['reuse_exact_saving'] for x in rs),
              max_wall=max(x['wall'] for x in rs),mean_cpu=statistics.mean(x['cpu'] for x in rs),
              worst=worst,over_three_pct=sum(100*x['d']>3*x['b'] for x in rs))
keys={
'all':lambda x:True,'scope_on':lambda x:x['switched'],'scope_off':lambda x:not x['switched'],
'm_lt50':lambda x:x['m']<50,'m50_149':lambda x:50<=x['m']<150,
'm150_299':lambda x:150<=x['m']<300,'m300_plus':lambda x:x['m']>=300,
'l3':lambda x:x['l']==3,'l4_plus':lambda x:x['l']>=4}
print(json.dumps({k:reduce([x for x in all_rows if sel(x)]) for k,sel in keys.items()},indent=2))
