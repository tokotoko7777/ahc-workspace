#!/usr/bin/env python3
"""Prepared data-only AHC048 audit: official original and shared minima, old111 versus S."""
import argparse,collections,csv,hashlib,json
from pathlib import Path
N=2000;PERSONS=1205;SCALE=10**9
TOP='montplusa';ORIGINAL=1129730769846
A_REL=238689615455;A_ABS=331257692;A_RANK=111
META={
    'inputs':'c4064cc9e3d27cf176f1b3d14ab610a9c4834b51d0998b76858738c479c8447d',
    'seeds':'e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04',
    'scores':'94707ef0dc8cdf6d2fac510234b75854a6f5b1aff78687d4210d00d9a23ab715',
    'ranks':'f508689778e04cca6609c574c666ef7087a53449580666b782b72afe030a81ac',
    'ordered_inputs':'3d91fa81c7754e84a9be15f1eadae75f1d60ee32d28bc4d9ac50bf1a3dc97408',
}
A_PAST_LEDGER='422ce2d9d8a188fb0edbf9d17185a417a426f9df1948c133e817da230272e816'
A_PAST_JSON='323b7bd3b8e3f696f3cf581fca482a2394317b5101e1bb1aa9543f7f731da0d0'
def sha(b):return hashlib.sha256(b).hexdigest()
def load(f):return list(csv.DictReader(f.open()))
def jsondump(p,x):p.write_text(json.dumps(x,sort_keys=True,indent=2)+'\n')
def rows(p,x):
    assert x
    with p.open('w') as f:
        w=csv.DictWriter(f,fieldnames=x[0].keys());w.writeheader();w.writerows(x)
def round1(cost,m):
    return 0 if cost<=0 else (2*SCALE*m+cost)//(2*cost)
def round2(cost,m):
    if cost<=0:return 0
    q,r=divmod(SCALE*m,cost)
    return q+int(2*r>=cost)
def relatives(a,m):
    v=sum(round1(x,y) for x,y in zip(a,m,strict=True))
    assert v==sum(round2(x,y) for x,y in zip(a,m,strict=True))
    return v
def verify_previous(official,old):
    r0=old/'audit.json';r1=old/'audit-cases.csv'
    assert sha(r0.read_bytes())==A_PAST_JSON and sha(r1.read_bytes())==A_PAST_LEDGER
    z=json.loads(r0.read_text())
    assert z['n']==z['valid']==N and z['new_relative']==A_REL and z['rank_equivalent_new']==A_RANK
    assert z['minima_changed']==0 and z['slices']['all']['new_abs_valid_sum']==A_ABS
    archive=official/'archive'
    for k in ('inputs','seeds','scores','ranks'):assert sha((archive/k).read_bytes())==META[k]
    mapping=load(archive/'inputs')
    seeds=(archive/'seeds').read_text().splitlines()
    legacy=load(r1)
    assert len(mapping)==len(seeds)==len(legacy)==len(set(seeds))==N
    with (archive/'scores').open() as f:
        reader=csv.reader(f);header=next(reader);assert header[:2]==['min',str(SCALE)]
        public={who:list(map(int,cost)) for who,*cost in reader}
    assert len(public)==PERSONS and all(len(s)==N for s in public.values())
    baseline=[min(x for x in y if x>0) for y in zip(*public.values(),strict=True)]
    if len(header)==N+2:assert list(map(int,header[2:]))==baseline
    old_hist={who:relatives(t,baseline) for who,t in public.items()}
    assert max(old_hist,key=old_hist.get)==TOP and old_hist[TOP]==ORIGINAL
    rnk=json.loads((archive/'ranks').read_text())
    assert [r['UserScreenName'] for r in rnk if r['Place']==1]==[TOP]
    m=[]
    all_b=hashlib.sha256()
    for j,(a,b,seed) in enumerate(zip(mapping,legacy,seeds,strict=True)):
        assert all(a[k]==b[k] for k in ('file','seed','K','T','D'))
        f=a['file'];assert f==f'{j:04}' and seed==a['seed'] and b['status']=='ok'
        p=official/'cases'/(f+'.txt');x=p.read_bytes();all_b.update(x)
        d=sha(x);assert d==b['input_sha']
        nn,kk,hh,tt,dd=map(int,x.splitlines()[0].split())
        assert (nn,kk,hh,tt,dd)==(20,int(a['K']),1000,int(a['T']),int(a['D']))
        v=int(b['new_abs_valid'])
        assert v>0 and v==int(b['cost']) and v>=baseline[j]
        assert int(b['joint_min'])==baseline[j] and round1(v,baseline[j])==int(b['new_joint_relative'])
        m.append(dict(file=f,seed=seed,input_sha=d,input_path=str(p),K=kk,T=tt,D=dd,old111=v,old111_out_sha=b['out_sha'],
                      old111_ops=int(b['ops']),old111_pours=int(b['pours']),old111_wall=float(b['wall']),
                      base_min=baseline[j],public_leader_abs=public[TOP][j]))
    assert all_b.hexdigest()==META['ordered_inputs']
    a0=[r['old111'] for r in m]
    assert sum(a0)==A_ABS and relatives(a0,baseline)==A_REL and 1+sum(x>A_REL for x in old_hist.values())==A_RANK
    assert sum(x['K']==5 and x['T']>=14005 for x in m)==56
    pre=dict(cases=N,public_rows=PERSONS,original_winner=TOP,original_winner_rel=ORIGINAL,
             old111_abs=A_ABS,old111_rel=A_REL,old111_rank=A_RANK,eligible=56,
             pinned_old_column='new_abs_valid in the 111-rank campaign',numeric_sha=META,
             prior_ledger_sha=A_PAST_LEDGER)
    return m,public,baseline,old_hist,pre
def formal(m,public,baseline,old_history,pre,batch):
    table={}
    for f in sorted(batch.glob('worker-*/results.csv')):
        for z in load(f):
            assert z['file'] not in table;table[z['file']]=z
    assert set(table)=={r['file'] for r in m}
    a=[];s=[]
    for r in m:
        t=table[r['file']]
        assert all(t[k]==str(r[k]) for k in ('file','seed','input_sha','K','T','D'))
        r.update({k:v for k,v in t.items() if k not in ('file','seed','input_sha','K','T','D')})
        r['eligible']=int(r['K']==5 and r['T']>=14005)
        assert r['eligible']==int(t['guard_k5'])
        if t['status']=='ok':
            sc=int(t['cost'])
            assert sc>0 and sc==int(t['official'])==int(t['independent_bits'])==int(t['independent_bfs'])
            assert int(t['ops'])<=r['T'] and 0<float(t['wall'])<3
            if not r['eligible']:assert int(t['k5_trace'])==int(t['k5_chosen'])==int(t['k5_build_us'])==0
        else:sc=0
        r['new_valid_cost']=sc;a.append(r['old111']);s.append(sc)
    b=[min(x for x in (i,j,k) if x>0) for i,j,k in zip(baseline,a,s,strict=True)]
    hist={who:relatives(sc,b) for who,sc in public.items()}
    prior=relatives(a,b);new=relatives(s,b)
    rk=lambda v:1+sum(x>v for x in hist.values())
    for z,aa,ss,witness in zip(m,a,s,b,strict=True):
        z.update(planned_min=witness,old_joint=round1(aa,witness),new_joint=round1(ss,witness),
                 delta_relative=round1(ss,witness)-round1(aa,witness),
                 delta_cost=(ss-aa if ss>0 else ''),public_leader_joint=round1(z['public_leader_abs'],witness))
    def group(f):
        x=[r for r in m if f(r)]
        return dict(n=len(x),valid=sum(r['new_valid_cost']>0 for r in x),old_abs=sum(r['old111'] for r in x),
                    new_abs=sum(r['new_valid_cost'] for r in x),
                    absolute_wtl=[sum(0<r['new_valid_cost']<r['old111'] for r in x),
                                  sum(r['new_valid_cost']==r['old111'] for r in x),
                                  sum(r['new_valid_cost']>r['old111'] or r['new_valid_cost']==0 for r in x)],
                    old_rel=sum(r['old_joint'] for r in x),new_rel=sum(r['new_joint'] for r in x),
                    delta=sum(r['delta_relative'] for r in x),maxwall=max((float(r['wall']) for r in x),default=0.0),
                    identical_bytes=sum(r['old111_out_sha']==r['out_sha'] for r in x),
                    q19_new=sum(r['k5_chosen']=='19' for r in x),q38_new=sum(r['k5_chosen']=='38' for r in x),
                    both_q_ready=sum(int(r['k5_done19'])==int(r['k5_done38'])==1000 for r in x),
                    worst_relative=min((r['delta_relative'] for r in x),default=0))
    groups={k:group(f) for k,f in [
      ('all',lambda r:True),('K5eligible',lambda r:r['eligible']),('off',lambda r:not r['eligible']),
      ('offK5',lambda r:r['K']==5 and not r['eligible']),('K4Dual',lambda r:r['K']==4 and r['T']>=12004),
      ('K4Other',lambda r:r['K']==4 and r['T']<12004),('KOther',lambda r:r['K'] not in (4,5)),
      ('shortT',lambda r:r['T']<=6000),
      ('K5eligibleLowD',lambda r:r['eligible'] and r['D']<100),
      ('K5eligibleMidD',lambda r:r['eligible'] and 100<=r['D']<1000),
      ('K5eligibleHighD',lambda r:r['eligible'] and r['D']>=1000),
      ('K5eligibleVeryHighD',lambda r:r['eligible'] and r['D']>=3000)]}
    top=sorted(hist.items(),key=lambda a:(-a[1],a[0]))
    status=collections.Counter(r['status'] for r in m)
    z=dict(**pre,status=status,valid=sum(i>0 for i in s),old111_on_joint=prior,old111_rank_on_joint=rk(prior),
           candidate_on_joint=new,candidate_rank_equivalent=rk(new),gain_joint=new-prior,
           known_leader_on_joint=[TOP,hist[TOP]],leader_on_joint=top[0],delta_to_leader=top[0][1]-new,
           mins_updated=sum(i!=j for i,j in zip(baseline,b,strict=True)),
           tie_count=sum(x==new for x in hist.values()),groups=groups,external_submission=False)
    rows(batch/'audit-cases.csv',m)
    rows(batch/'history-recalc.csv',[dict(user=u,prior_basis=old_history[u],joint_basis=x,rank=rk(x)) for u,x in top])
    rows(batch/'worst-relative.csv',sorted(m,key=lambda r:r['delta_relative'])[:25])
    good=[r for r in m if r['new_valid_cost']>0]
    if good:rows(batch/'worst-absolute.csv',sorted(good,key=lambda r:-r['delta_cost'])[:25])
    jsondump(batch/'audit.json',z)
    print(json.dumps(z,sort_keys=True,indent=2))
def main():
    p=argparse.ArgumentParser()
    p.add_argument('official',type=Path);p.add_argument('old111',type=Path);p.add_argument('verified',type=Path)
    p.add_argument('--batch',type=Path);p.add_argument('--approved-only',action='store_true')
    opts=p.parse_args()
    assert opts.approved_only,'Data preflight waits for parent-approved formal plan'
    m,public,baseline,oldhist,pre=verify_previous(opts.official.resolve(),opts.old111.resolve())
    if opts.batch is None:
        opts.verified.mkdir(exist_ok=False)
        rows(opts.verified/'baseline111.csv',m);jsondump(opts.verified/'preflight.json',pre)
        print(json.dumps(pre,sort_keys=True,indent=2))
        return
    assert load(opts.verified/'baseline111.csv')==[{k:str(v) for k,v in x.items()} for x in m]
    assert json.loads((opts.verified/'preflight.json').read_text())==pre
    formal(m,public,baseline,oldhist,pre,opts.batch)
if __name__=='__main__':main()
