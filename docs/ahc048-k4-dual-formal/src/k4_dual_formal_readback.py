#!/usr/bin/env python3
"""Independent raw / numerator readback after the frozen 2,000-worker job, not a solver."""
import argparse,csv,hashlib,json,re
from pathlib import Path
M=10**9
def qscore(a,b):
    if a<=0:return 0
    q,r=divmod(M*b,a)
    return q+(2*r>=a)
def tab(p):return list(csv.DictReader(p.open()))
def total(x,b):return sum(qscore(a,c) for a,c in zip(x,b,strict=True))
def sha(x):return hashlib.sha256(x).hexdigest()
def main():
    p=argparse.ArgumentParser()
    p.add_argument('archive',type=Path)
    p.add_argument('baseline',type=Path)
    p.add_argument('batch',type=Path)
    a=p.parse_args()
    d=a.batch; r=json.loads((d/'audit.json').read_text())
    cases=tab(d/'audit-cases.csv');old=tab(a.baseline)
    assert len(cases)==len(old)==2000
    assert [x['file'] for x in cases]==[f'{i:04d}' for i in range(2000)]
    jobs={}
    workers=sorted(d.glob('worker-*/results.csv'))
    assert len(workers)==7
    for i,f in enumerate(workers):
        rows=tab(f);assert [x['file'] for x in rows]==[f'{j:04d}' for j in range(i,2000,7)]
        for x in rows:
            assert x['file'] not in jobs and int(x['worker'])==i
            jobs[x['file']]=x
    assert len(jobs)==2000
    with (a.archive/'scores').open() as f:
        rd=csv.reader(f); header=next(rd);assert header[:2]==['min',str(M)]
        h={name:[int(x) for x in s] for name,*s in rd}
    assert len(h)==1205 and all(len(s)==2000 for s in h.values())
    mn=[min(x for x in vals if x>0) for vals in zip(*h.values(),strict=True)]
    o=[];n=[];nmin=[];oout=[];out=[];gates=[]
    bad=[]
    for i,(x,b) in enumerate(zip(cases,old,strict=True)):
        k=x['file'];j=jobs[k]
        assert all(x[t]==b[t] for t in ('file','seed','input_sha','old114_abs','old114_out_sha'))
        assert all(x[t]==j[t] for t in ('file','seed','input_sha','status','worker','official','independent_bits','independent_bfs','pours','ops','wall','out_sha','err_sha','judge_sha'))
        f=d/f"worker-{x['worker']}"
        xs={t:(f/(k+'.'+t)).read_bytes() for t in ('out','err','judge')}
        assert all(sha(data)==j[t+'_sha'] for t,data in xs.items())
        hot=int(b['K'])==4 and int(b['T'])>=12004;gates.append(hot)
        val=int(b['old114_abs']);assert int(b['archive_min'])==mn[i] and val>0
        if x['status']=='ok':
            sc=int(re.fullmatch(rb'Score = (\d+)\s*',xs['judge'])[1])
            assert sc==int(j['cost'])==int(x['new_abs_valid'])==int(j['official'])==int(j['independent_bits'])==int(j['independent_bfs'])
            assert int(j['applicable'])==int(hot) and (hot or int(j['chosen'])==int(j['build_us'])==0)
            body=xs['out'].splitlines()[39:]
            assert sum(line.startswith(b'2 ') for line in body)==1000
            assert len(body)==int(j['ops'])<=int(b['T']) and sum(line.startswith(b'1 ') for line in body)==int(j['pours'])
            assert 0<float(j['wall'])<3.0
        else:
            bad.append([k,x['status']]);sc=0;assert int(x['new_abs_valid'])==0
        m=min(x for x in (mn[i],val,sc) if x>0)
        assert m==int(x['joint_min'])
        o.append(val);n.append(sc);nmin.append(m)
        oout.append(qscore(val,m));out.append(qscore(sc,m))
        assert oout[-1]==int(x['old114_joint_relative']) and out[-1]==int(x['new_joint_relative'])
    original={who:total(v,mn) for who,v in h.items()}
    result={who:total(v,nmin) for who,v in h.items()}
    rr=tab(d/'history-recalc.csv')
    assert len(rr)==1205
    assert {z['user']:(int(z['old_archive_relative']),int(z['new_joint_relative'])) for z in rr}=={u:(original[u],result[u]) for u in h}
    oldrel=sum(oout);newrel=sum(out)
    assert oldrel==r['old114_on_joint'] and newrel==r['new_relative']
    assert total(o,mn)==r['old114_relative']==235398547610
    assert 1+sum(z>newrel for z in result.values())==r['rank_equivalent_new']
    assert 1+sum(z>oldrel for z in result.values())==r['rank_equivalent_old_on_joint']
    assert len(bad)==2000-r['valid']
    for field,cond in [('eligible',lambda hot:hot),('off',lambda hot:not hot)]:
        assert sum(x-y for hot,x,y in zip(gates,out,oout,strict=True) if cond(hot))==r['slices'][field]['relative_gain']
    z=dict(raw_each_sha_and_judge_checked=2000,all_public_rows_reversed=1205,rounded_integer_way='divmod+half-up',
           old_archive_relative=total(o,mn),old_on_joint=oldrel,new_on_joint=newrel,
           valid=2000-len(bad),eligible=sum(gates),ineligible=2000-sum(gates),invalid=bad)
    print(json.dumps(z,sort_keys=True,indent=2))
if __name__=='__main__':main()
