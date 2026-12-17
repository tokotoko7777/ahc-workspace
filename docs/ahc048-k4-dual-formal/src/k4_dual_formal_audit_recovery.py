#!/usr/bin/env python3
"""One A=rank-equivalent 114 archived ledger. Official files never alter algorithm selection."""
import argparse,csv,hashlib,json,statistics,collections
from pathlib import Path
N=2000;ENTRANTS=1205;M=10**9;LEAD='montplusa';TOP=1129730769846
REF_ABS=345698375;REF_REL=235398547610;REF_RANK=114
SNAPSHOTS={
    'seeds':'e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04',
    'inputs':'c4064cc9e3d27cf176f1b3d14ab610a9c4834b51d0998b76858738c479c8447d',
    'scores':'94707ef0dc8cdf6d2fac510234b75854a6f5b1aff78687d4210d00d9a23ab715',
    'ranks':'f508689778e04cca6609c574c666ef7087a53449580666b782b72afe030a81ac',
    'ordered_inputs':'3d91fa81c7754e84a9be15f1eadae75f1d60ee32d28bc4d9ac50bf1a3dc97408',
}
def sha(x):return hashlib.sha256(x).hexdigest()
def read(p):return list(csv.DictReader(p.open()))
def output(p,rows):
    assert rows
    with p.open('w') as f:
        w=csv.DictWriter(f,rows[0].keys());w.writeheader();w.writerows(rows)
def write(p,v):p.write_text(json.dumps(v,sort_keys=True,indent=2)+'\n')
def R(x,b):return 0 if x<=0 else (2*M*b+x)//(2*x)
def R2(x,b):
    if x<=0:return 0
    q,r=divmod(M*b,x);return q+int(2*r>=x)
def all_rel(x,b,strict=True):
    s=sum(R(y,m) for y,m in zip(x,b,strict=True))
    if strict:assert s==sum(R2(y,m) for y,m in zip(x,b,strict=True))
    return s
def canonical_dir(x):return Path(x).resolve()
def load_reference(reference):
    archive=reference/'archive'
    s0=json.loads((reference/'scored'/'audit.json').read_text())
    assert s0['sha']==SNAPSHOTS and s0['n']==N and s0['valid']==N
    assert s0['new_joint_rank']==REF_RANK and s0['new_joint_relative']==REF_REL
    assert s0['slices']['all']['new_abs']==REF_ABS and s0['changed_minima']==0
    for k in ('seeds','inputs','scores','ranks'):assert sha((archive/k).read_bytes())==SNAPSHOTS[k],k
    records=read(archive/'inputs');seeds=(archive/'seeds').read_text().splitlines()
    assert len(records)==len(seeds)==len(set(seeds))==N
    assert [r['seed'] for r in records]==seeds
    ids=[f'{i:04d}' for i in range(N)]
    assert [r['file'] for r in records]==ids
    manifest=read(reference/'verified-cases.csv')
    regenerator=read(reference/'gen-current.csv')
    assert len(manifest)==len(regenerator)==N
    with (archive/'scores').open() as f:
        Rdr=csv.reader(f);header=next(Rdr);assert header[:2]==['min',str(M)]
        raw={who:list(map(int,s)) for who,*s in Rdr}
    assert len(raw)==ENTRANTS and all(len(s)==N for s in raw.values())
    histmin=[min(x for x in g if x>0) for g in zip(*raw.values(),strict=True)]
    if len(header)==N+2:assert list(map(int,header[2:]))==histmin
    history={who:all_rel(s,histmin) for who,s in raw.items()}
    assert max(history,key=history.get)==LEAD and history[LEAD]==TOP
    ranks=json.loads((archive/'ranks').read_text())
    assert [x['UserScreenName'] for x in ranks if x['Place']==1]==[LEAD]
    good=[]
    for i in range(0,N,100):good.extend(read(reference/'scored'/f'audit-{i:04d}.csv'))
    assert len(good)==N
    combined=hashlib.sha256();results=[]
    dims=('file','seed','K','T','D')
    for i,(r,a,b,c) in enumerate(zip(records,good,manifest,regenerator,strict=True)):
        assert all(r[j]==z[j] for z in (a,b,c) for j in dims)
        assert r['file']==ids[i] and a['status']=='ok'
        f=reference/'cases'/f"{r['file']}.txt";blob=f.read_bytes();combined.update(blob)
        h=sha(blob);assert h==a['input_sha']==b['input_sha']
        n,k,h0,T,D=map(int,blob.splitlines()[0].split())
        assert (n,h0,k,T,D)==(20,1000,int(r['K']),int(r['T']),int(r['D']))
        v=int(a['new_abs_valid'])
        assert v>0 and v==int(a['cost']) and 0<float(a['wall'])<3
        assert int(a['base_min'])==int(a['joint_min'])==histmin[i]
        assert v>=histmin[i] and R(v,histmin[i])==int(a['new_relative'])
        assert a['output_sha'] and len(a['output_sha'])==64
        results.append(dict(file=r['file'],seed=r['seed'],K=k,T=T,D=D,input_sha=h,input_path=str(f),
                            old114_abs=v,old114_out_sha=a['output_sha'],old114_ops=int(a['ops']),old114_pours=int(a['pours']),
                            old114_wall=float(a['wall']),archive_min=histmin[i],archive_leader_cost=raw[LEAD][i]))
    assert combined.hexdigest()==SNAPSHOTS['ordered_inputs']
    a=[r['old114_abs'] for r in results]
    assert sum(a)==REF_ABS and all_rel(a,histmin)==REF_REL
    assert 1+sum(x>REF_REL for x in history.values())==REF_RANK
    return results,raw,histmin,history
def main():
    p=argparse.ArgumentParser()
    p.add_argument('reference',type=canonical_dir)
    p.add_argument('prep',type=canonical_dir)
    p.add_argument('--batch',type=canonical_dir,default=None)
    a=p.parse_args()
    rows,history,old_minima,old_scores=load_reference(a.reference)
    witness=dict(n=N,public_rows=ENTRANTS,public_original_winner=[LEAD,TOP],old114_abs=REF_ABS,old114_relative=REF_REL,
                 old114_rank=REF_RANK,archive_sha=SNAPSHOTS,eligible=sum(r['K']==4 and r['T']>=12004 for r in rows),
                 one_old_column='new_abs_valid from previous audit blocks')
    if a.batch is None:
        a.prep.mkdir()
        output(a.prep/'baseline114.csv',rows)
        write(a.prep/'preflight.json',witness)
        print(json.dumps(witness,indent=2))
        return
    assert read(a.prep/'baseline114.csv')==[{k:str(v) for k,v in r.items()} for r in rows]
    assert json.loads((a.prep/'preflight.json').read_text())==witness
    z={}
    for f in sorted(a.batch.glob('worker-*/results.csv')):
        for r in read(f):
            assert r['file'] not in z;z[r['file']]=r
    assert set(z)=={r['file'] for r in rows}
    for r in rows:
        b=z[r['file']]
        assert r['input_sha']==b['input_sha'] and r['seed']==b['seed']
        assert all(int(b[x])==r[x] for x in ('K','T','D'))
        r.update({k:v for k,v in b.items() if k not in ('file','seed','input_sha','K','T','D')})
        r['eligible']=int(r['K']==4 and r['T']>=12004)
        if b['status']=='ok':
            assert int(b['official'])==int(b['independent_bits'])==int(b['independent_bfs'])==int(b['cost'])>0
            assert int(b['applicable'])==r['eligible'] and int(b['ops'])<=r['T'] and float(b['wall'])<3
            if not r['eligible']:assert int(b['chosen'])==int(b['build_us'])==0
        r['new_abs_valid']=int(b['cost']) if b['status']=='ok' else 0
    old=[r['old114_abs'] for r in rows];new=[r['new_abs_valid'] for r in rows]
    joint=[min(m,a,b if b>0 else m) for m,a,b in zip(old_minima,old,new,strict=True)]
    scores={k:all_rel(v,joint) for k,v in history.items()}
    leader=max(scores,key=scores.get)
    o=all_rel(old,joint);s=all_rel(new,joint)
    rnk=lambda s:1+sum(x>s for x in scores.values())
    for r,m,cost_old,cost_new in zip(rows,joint,old,new,strict=True):
        r.update(joint_min=m,old114_joint_relative=R(cost_old,m),new_joint_relative=R(cost_new,m),
                 archive_winner_joint_relative=R(r['archive_leader_cost'],m),absolute_gain=cost_old-cost_new if cost_new>0 else '')
    def stats(g):
        dx=[r['old114_abs']-r['new_abs_valid'] for r in g if r['new_abs_valid']>0]
        dr=[r['new_joint_relative']-r['old114_joint_relative'] for r in g]
        return dict(cases=len(g),valid=len(dx),
          relative_gain=sum(dr),old_rel=sum(r['old114_joint_relative'] for r in g),new_rel=sum(r['new_joint_relative'] for r in g),
          worst_relative=min(dr,default=0),old_abs_sum=sum(r['old114_abs'] for r in g),
          new_abs_valid_sum=sum(r['new_abs_valid'] for r in g),abs_gain_valid_pairs=sum(dx),
          wtl_absolute=[sum(d>0 for d in dx),sum(d==0 for d in dx),sum(d<0 for d in dx)+len(g)-len(dx)],
          identical_stdout=sum(r['out_sha']==r['old114_out_sha'] for r in g),
          q19=sum(r['status']=='ok' and int(r['chosen'])==19 for r in g),
          q38=sum(r['status']=='ok' and int(r['chosen'])==38 for r in g),
          max_wall=max((float(r['wall']) for r in g),default=0),max_ops=max((int(r['ops']) for r in g),default=0),max_build_us=max((int(r['build_us']) for r in g),default=0))
    slices={}
    for name,fn in [('all',lambda r:True),('eligible',lambda r:r['eligible']),('off',lambda r:not r['eligible']),
                    ('off_T_K4',lambda r:r['K']==4 and not r['eligible']),('off_K',lambda r:r['K']!=4),
                    ('short_T_6000',lambda r:r['T']<=6000),('low_D',lambda r:r['D']<100),
                    ('mid_D',lambda r:100<=r['D']<1000),('high_D',lambda r:r['D']>=1000),
                    ('eligible_low_D',lambda r:r['eligible'] and r['D']<100),
                    ('eligible_mid_D',lambda r:r['eligible'] and 100<=r['D']<1000),
                    ('eligible_high_D',lambda r:r['eligible'] and r['D']>=1000)]:
        slices[name]=stats([r for r in rows if fn(r)])
    top=sorted(scores.items(),key=lambda x:(-x[1],x[0]))
    err=collections.Counter(r['status'] for r in rows)
    result=dict(**witness,valid=sum(x>0 for x in new),status_counts=err,rank_equivalent_new=rnk(s),rank_equivalent_old_on_joint=rnk(o),
        new_relative=s,old114_on_joint=o,delta_on_joint=s-o,top_joint_public=top[:10],
        public_original_winner_on_joint=[LEAD,scores[LEAD]],gap_to_joint_leader=scores[leader]-s,
        shared_tie_count=sum(x==s for x in scores.values()),minima_changed=sum(a!=b for a,b in zip(old_minima,joint,strict=True)),slices=slices)
    output(a.batch/'audit-cases.csv',rows)
    output(a.batch/'history-recalc.csv',[dict(user=k,rank=rnk(v),old_archive_relative=old_scores[k],new_joint_relative=v) for k,v in top])
    output(a.batch/'worst-relative.csv',sorted(rows,key=lambda r:r['new_joint_relative']-r['old114_joint_relative'])[:25])
    worst_abs=sorted((r for r in rows if r['status']=='ok'),key=lambda r:r['absolute_gain'])[:25]
    if worst_abs:output(a.batch/'worst-absolute.csv',worst_abs)
    write(a.batch/'audit.json',result)
    print(json.dumps(result,sort_keys=True,indent=2))
if __name__=='__main__':main()
