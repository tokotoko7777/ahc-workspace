#!/usr/bin/env python3
"""Independent ledger replay, scale identity, exact fee/operation calculation."""
import csv, hashlib, json, sys, math
from decimal import Decimal, localcontext
from pathlib import Path
A=Path(sys.argv[1]);source={x.name:x for x in map(Path,sys.argv[2:])}
def read(p):return list(csv.DictReader(p.open(),delimiter='\t'))
def sh(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def rvec(body,tube,pure,targ,Q):
    plan=body if pure is None else [Q if c==pure else 0 for c in range(4)]
    assert sum(plan)==Q
    return [sum(k*x[d] for k,x in zip(plan,tube))-Q*targ[d] for d in range(3)]
def sq(x):return sum(y*y for y in x)
def whole(w,Q,tube,pure,target,H,D,T):
    draw=[0]*4;positive=[0]*4
    error=0.;paint=0;mixed=0
    for i,body in enumerate(w):
        if pure[i] is not None:
            assert body==[0]*4
            paint+=1
        else:
            mixed+=1
            for c,k in enumerate(body):
                assert 0<=k<=Q-draw[c]%Q
                draw[c]+=k;positive[c]+=k>0
        error+=math.sqrt(sq(rvec(body,tube,pure[i],target[i],Q)))/(100000*Q)
    wall=0;remainder=0;fills=0;complete=0
    for n,u in zip(positive,draw):
        if not n:
            assert u==0
            continue
        a,e=(u+Q-1)//Q,u//Q
        paint+=a;fills+=a;complete+=e
        wall+=n+(n-e)+(a-1)
        remainder+=a*Q-u
    ops=H+paint+wall
    assert ops<=T and remainder==Q*(paint-H)
    return {'draw':draw,'positive':positive,'error':error,'paint':paint,'ops':ops,'left':remainder,'fills':fills,'complete':complete,'mixed':mixed,'absolute':1+D*(paint-H)+math.floor(10000*error+.5),'materials':D*(paint-H)}
base_rows={x['case']:x for x in read(A/'base.tsv')}
stat_rows=read(A/'stats.tsv');plans=read(A/'plans.tsv')
shapes={}
for rr in plans:
    case=rr['case'];group,id=case.split('.');base=base_rows[case]
    f=source[group]/'in'/f'{id}.txt'
    assert sh(f)==base['sha256']
    raw=f.read_text().splitlines()
    n,k,h,T,D=map(int,raw[0].split());assert n==20 and k==4 and h==1000
    c=[list(map(lambda t:int(Decimal(t)*100000),x.split())) for x in raw[1:]]
    tube=c[:4];tar=c[4:];Q=95;assert len(tar)==h
    p=A/'raw'/f'{case}.base.tsv';assert sh(p)==rr['base_sha256']
    b=read(p);ws=[[int(row[f'w{j}']) for j in range(4)] for row in b]
    pure=[None if row['type']=='0' else int(row['pure']) for row in b]
    old=whole(ws,19,tube,pure,tar,h,D,T)
    for i,row in enumerate(b):
        assert int(row['i'])==i
        e=sq(rvec(ws[i],tube,pure[i],tar[i],19))
        assert e==int(row['cost2'])
    assert old['ops']==int(base['ops']) and old['paint']==int(base['pours']) and old['absolute']==int(base['cost'])
    scaled=[[5*k for k in x] for x in ws]
    new=whole(scaled,Q,tube,pure,tar,h,D,T)
    assert abs(new['error']-old['error'])<1e-10
    assert all(new[x]==old[x] for x in ('ops','paint','absolute','fills','complete','positive','mixed'))
    assert new['draw']==[5*k for k in old['draw']] and new['left']==5*old['left']
    arm=rr['arm']
    for m in ('verify','tree','scan'):
        path=A/'raw'/f'{case}.{arm}.{m}.tsv'
        tr=A/'raw'/f'{case}.{arm}.{m}.trace'
        assert sh(path)==rr['plan_sha256'] and sh(tr)==rr['trace_sha256']
    out=read(path)
    final=[[int(row[f'w{j}']) for j in range(4)] for row in out]
    for i,(s,row) in enumerate(zip(final,out,strict=True)):
        assert int(row['i'])==i and row['type']==b[i]['type'] and row['pure']==b[i]['pure']
        assert [v>0 for v in s]==[v>0 for v in scaled[i]]
        assert [int(row[f'r{j}']) for j in range(3)]==rvec(s,tube,pure[i],tar[i],Q)
    # Replay the accepted tape without Fenwick or masks.
    current=[x.copy() for x in scaled];trace=read(tr)
    with localcontext() as cx:
        cx.prec=39
        for row in trace:
            i,j,a,z,d=map(int,(row[key] for key in ('i','j','A','B','delta')))
            assert 0<=i<j<h and 0<=a<z<4 and 1<=abs(d)<=4 and pure[i] is None and pure[j] is None
            assert (j-i==1 if arm=='adj' else j-i>=2)
            initial=[sum(current[t][c] for t in range(i))%Q for c in (a,z)]
            ev=lambda tt:Decimal(sq(rvec(current[tt],tube,pure[tt],tar[tt],Q))).sqrt()
            prior=ev(i)+ev(j)
            for c,sign in ((a,1),(z,-1)):
                assert current[i][c]>0 and current[j][c]>0
                current[i][c]+=sign*d;current[j][c]-=sign*d
                assert current[i][c]>0 and current[j][c]>0
            assert ev(i)+ev(j)<prior
            for c,res in zip((a,z),initial):
                for t in range(i,j+1):
                    q=current[t][c];assert q<=Q-res
                    res=(res+q)%Q
    assert current==final
    res=whole(final,Q,tube,pure,tar,h,D,T)
    assert all(res[x]==new[x] for x in ('draw','positive','ops','paint','left','fills','complete','mixed','materials'))
    per=[]
    for mode in ('verify','tree','scan'):
        rows=[r for r in stat_rows if r['case']==case and r['arm']==arm and r['mode']==mode]
        assert sum(int(x['proposed']) for x in rows)==6000 and sum(int(x['accepted']) for x in rows)==len(trace)
        t=rows[0]
        for k in ('ops','pours','remaining95','cost0','cost1','cmye0','cmye1','setup_cpu_s','loop_cpu_s'):
            assert all(r[k]==t[k] for r in rows)
        assert abs(float(t['cmye0'])-new['error'])<1e-10 and abs(float(t['cmye1'])-res['error'])<1e-10
        assert (int(t['cost0']),int(t['cost1']))==(new['absolute'],res['absolute'])
        assert (int(t['ops']),int(t['pours']),int(t['remaining95']))==(res['ops'],res['paint'],res['left'])
        per.append(t)
    assert len(shapes.setdefault(arm,[]))<len(base_rows)
    shapes[arm].append(dict(case=case,group=group,base_cmye=new['error'],final_cmye=res['error'],base_cost=new['absolute'],final_cost=res['absolute'],materials=res['materials'],ops=res['ops'],pours=res['paint'],accept=len(trace),delta_cmye=new['error']-res['error'],setup_tree=float(per[1]['setup_cpu_s']),setup_scan=float(per[2]['setup_cpu_s']),tree_s=float(per[1]['loop_cpu_s']),scan_s=float(per[2]['loop_cpu_s'])))
summary={}
for arm,x in shapes.items():
    rows=[z for z in stat_rows if z['arm']==arm and z['mode']=='verify']
    base=sum(r['base_cmye'] for r in x);new=sum(r['final_cmye'] for r in x)
    gains=[r['delta_cmye'] for r in x];n=len(gains);wins=sum(g>1e-11 for g in gains)
    assert n==9
    groups={}
    for g in sorted({y['grp'] for y in rows}):
        ds=[a for a in rows if a['grp']==g]
        d={k:sum(int(r[k]) for r in ds) for k in ('proposed','both_mix','eligible','deltas','valid_deltas','good_pairs','accepted','total_span')}
        d.update(gain=sum(float(r['group_gain']) for r in ds),mean_span=d['total_span']/d['proposed'])
        groups[g]=d
    bycohort={}
    for g in sorted({y['group'] for y in x}):
        ds=[a for a in x if a['group']==g]
        bycohort[g]=dict(n=len(ds),improve=sum(r['delta_cmye']>1e-11 for r in ds),absolute_before=sum(r['base_cost'] for r in ds),absolute_after=sum(r['final_cost'] for r in ds),cmye_before=sum(r['base_cmye'] for r in ds),cmye_after=sum(r['final_cmye'] for r in ds))
    summary[arm]=dict(n=n,wins=wins,ties=n-wins,base_cmye=base,final_cmye=new,
        gain_percent=100*(base-new)/base,max_excluded_cmye=sum(gains)-max(gains),base_absolute=sum(z['base_cost'] for z in x),
        final_absolute=sum(z['final_cost'] for z in x),materials=sum(z['materials'] for z in x),
        total_pours=sum(z['pours'] for z in x),total_ops=sum(z['ops'] for z in x),pools=groups,by_cohort=bycohort,
        tree_cpu=sum(z['tree_s'] for z in x),scan_cpu=sum(z['scan_s'] for z in x),
        tree_init_cpu=sum(z['setup_tree'] for z in x),scan_init_cpu=sum(z['setup_scan'] for z in x),
        promising=(wins>=7 and (base-new)/base>=.003 and sum(gains)-max(gains)>1e-11))
with (A/'verified.tsv').open('w') as f:
    l=[dict(arm=a,**z) for a,x in shapes.items() for z in x]
    cw=csv.DictWriter(f,l[0].keys(),delimiter='\t');cw.writeheader();cw.writerows(l)
(A/'summary.json').write_text(json.dumps(summary,indent=2,sort_keys=True)+'\n')
print(json.dumps(summary,indent=2,sort_keys=True))
