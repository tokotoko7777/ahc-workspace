"""Descriptive subgroups after full scoring: never a selection mechanism."""
from pathlib import Path
import argparse,csv,json,re,statistics as st
p=argparse.ArgumentParser();p.add_argument('current',type=Path);p.add_argument('prior',type=Path);p.add_argument('raw',type=Path)
a=p.parse_args()
def read(d,pat):
    rows={}
    for f in sorted(d.glob(pat)):
        for r in csv.DictReader(f.open()):
            k=r['file'];assert k not in rows
            rows[k]=r
    assert len(rows)==3000
    return rows
c=read(a.current,'cases-*.csv');p=read(a.prior,'cases-*.csv');t=read(a.raw,'formal-*.csv')
records=[]
for i in range(3000):
    z=f'{i:04}';r=c[z];b=p[z];v=t[z]
    assert r['input_sha']==b['input_sha']==v['input_sha'] and r['candidate']==v['score'] and r['incumbent']==b['candidate']
    def d(tag,default=()):
        a=[s.split()[1:] for s in v['diag'].split('; ') if s.startswith(tag+' ')]
        return tuple(map(int,a[0])) if a else default
    cover,scope=d('IRSCOPE');early,panel,covered,ineq,etime=d('IREARLY',(0,)*5)
    cap,centers,bank,first,last,prep,select,io=d('IQPLAN',(0,)*8)
    l=int(r['l']);m=int(r['m']);assert bool(scope)==(cover>=400)
    assert 0<=early<=cap and (not cap or scope or l>=7)
    u=int(r['incumbent']);w=int(r['candidate']);den=int(r['mutual_basis'])
    def pts(x):return (2*10**9*den+x)//(2*x)
    records.append(dict(file=z,m=m,l=l,cover=cover,scope=scope,old=u,new=w,delta=w-u,points=pts(w)-pts(u),early=early,cap=cap,panel=panel,active=covered,ineq=ineq,first_us=first,last_us=last,prep_us=prep,select_us=select,io_us=io,early_us=etime,queries=int(r['queries']),old_q=int(b['queries']),wall=float(r['wall']),cpu=float(r['cpu'])))
def block(g):
    if not g:return dict(n=0)
    def total(k):return sum(x[k] for x in g)
    best=min(g,key=lambda x:x['delta'])
    lose=max(g,key=lambda x:x['delta']/x['old'])
    return dict(n=len(g),old=total("old"),candidate=total('new'),delta=total('delta'),pct=100*total('delta')/total('old'),W=sum(x['delta']<0 for x in g),T=sum(x['delta']==0 for x in g),L=sum(x['delta']>0 for x in g),drop_win=total('delta')-best['delta'],worst_pct=100*lose['delta']/lose['old'],worst_file=lose['file'],points_delta=total('points'),early=total('early'),issued=sum(x['early']>0 for x in g),cap_met=sum(0<x['cap']==x['early'] for x in g),max_wall=max(x['wall'] for x in g),max_cpu=max(x['cpu'] for x in g),queries=total('queries'),old_queries=total('old_q'),loss_gt3pct=sum(100*x['delta']>3*x['old'] for x in g),loss_gt5pct=sum(100*x['delta']>5*x['old'] for x in g))
reports={'all':block(records)}
for field,bounds in [('m',[(1,49),(50,149),(150,299),(300,400)]),('l',[(3,6),(7,10),(11,15)])]:
    for lo,hi in bounds:reports[f'{field}{lo}-{hi}']=block([x for x in records if lo<=x[field]<=hi])
for name,f in {'eligible':lambda x:x['scope'],'extended':lambda x:not x['scope'] and x['l']>=7,'inactive':lambda x:not x['scope'] and x['l']<=6}.items():
    reports[name]=block([x for x in records if f(x)])
s=json.loads((a.current/'summary.json').read_text())
assert reports['all']['points_delta']==s['common_candidate']['score']-s['common_incumbent']['score']
for i in range(0,len(records),300):
    with (a.current/f'diag-{i//300:02}.csv').open('w') as f:
        w=csv.DictWriter(f,fieldnames=list(records[0]),lineterminator='\n');w.writeheader();w.writerows(records[i:i+300])
(a.current/'subgroups.json').write_text(json.dumps(reports,indent=2)+'\n')
print(reports['all'])
