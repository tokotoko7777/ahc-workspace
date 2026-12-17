#!/usr/bin/env python3
"""Independent readback for an authorized, all-complete formal run; never runs a solver."""
import argparse,csv,hashlib,json,re
from pathlib import Path
def read(p):return list(csv.DictReader(p.open()))
def sha(s):return hashlib.sha256(s).hexdigest()
def point(cost,m):
    if cost<=0:return 0
    q,r=divmod(1000000000*m,cost)
    return q+int(2*r>=cost)
def main():
    p=argparse.ArgumentParser()
    p.add_argument('official',type=Path);p.add_argument('previous',type=Path);p.add_argument('measured',type=Path)
    p.add_argument('--after-approved-formal',action='store_true')
    o=p.parse_args();assert o.after_approved_formal
    root=o.measured;cert=json.loads((root/'audit.json').read_text())
    a=read(o.previous/'audit-cases.csv');b=read(root/'audit-cases.csv')
    assert len(a)==len(b)==2000
    ledger={}
    for i,w in enumerate(sorted(root.glob('worker-*/results.csv'))):
        group=read(w)
        assert [r['file'] for r in group]==[f'{k:04}' for k in range(i,2000,7)]
        for r in group:
            assert r['file'] not in ledger and int(r['worker'])==i
            ledger[r['file']]=r
    assert len(ledger)==2000
    table={}
    with (o.official/'archive'/'scores').open() as f:
        g=csv.reader(f);head=next(g);assert head[:2]==['min','1000000000']
        table={who:[int(x) for x in r] for who,*r in g}
    assert len(table)==1205 and all(len(v)==2000 for v in table.values())
    existing=[min(t for t in s if t>0) for s in zip(*table.values(),strict=True)]
    common=[];m0=m1=0;v0=v1=0;chosen=[];problems=[];app=0
    for i,(u,v) in enumerate(zip(a,b,strict=True)):
        k=f'{i:04}';r=ledger[k]
        assert all(z['file']==k for z in (u,v,r))
        for name in ('seed','K','T','D','input_sha'):
            assert all(x[name]==u[name] for x in (v,r))
        p=o.official/'cases'/(k+'.txt')
        assert sha(p.read_bytes())==r['input_sha']
        w=root/('worker-'+v['worker'])
        out,err,j=( (w/(k+'.'+n)).read_bytes() for n in ('out','err','judge') )
        assert (sha(out),sha(err),sha(j))==tuple(r[n] for n in ('out_sha','err_sha','judge_sha'))
        assert all(r[name]==v[name] for name in ('status','out_sha','err_sha','judge_sha','cost','wall','pours','ops'))
        base=int(u['new_abs_valid']);assert base==int(v['old111'])>0
        eligible=int(u['K'])==5 and int(u['T'])>=14005;app+=int(eligible)
        assert v['eligible']==str(int(eligible)) and r['k5_trace'] in ('0','1')
        if r['status']=='ok':
            sc=int(re.fullmatch(rb'Score = (\d+)\s*',j)[1])
            assert all(sc==int(r[name]) for name in ('cost','official','independent_bfs','independent_bits'))
            assert sc==int(v['new_valid_cost']) and len(out.splitlines()[39:])==int(r['ops'])<=int(r['T'])
            assert sum(x.startswith(b'2 ') for x in out.splitlines()[39:])==1000
            q5=int(r['k5_chosen']);assert (r['k5_trace']=='1')==eligible
            if q5:assert eligible and q5 in (19,38);chosen.append(q5)
        else:
            sc=0;problems.append([k,r['status']]);assert int(v['new_valid_cost'])==0
        t=min(x for x in (existing[i],base,sc) if x>0)
        assert t==int(v['planned_min'])
        old,new=point(base,t),point(sc,t)
        assert old==int(v['old_joint']) and new==int(v['new_joint'])
        common.append(t);m0+=old;m1+=new;v0+=base;v1+=sc
    rel={u:sum(point(x,y) for x,y in zip(q,common,strict=True)) for u,q in table.items()}
    before={u:sum(point(x,y) for x,y in zip(q,existing,strict=True)) for u,q in table.items()}
    history=read(root/'history-recalc.csv')
    assert len(history)==1205
    assert {z['user']:(int(z['prior_basis']),int(z['joint_basis'])) for z in history}=={k:(before[k],rel[k]) for k in rel}
    rank=lambda x:1+sum(s>x for s in rel.values())
    best=max(rel.items(),key=lambda a:a[1])
    assert best==tuple(cert['leader_on_joint'])
    assert m0==cert['old111_on_joint'] and m1==cert['candidate_on_joint']
    assert rank(m0)==cert['old111_rank_on_joint'] and rank(m1)==cert['candidate_rank_equivalent']
    assert v0==cert['groups']['all']['old_abs'] and v1==cert['groups']['all']['new_abs']
    assert len(problems)==2000-cert['valid'] and app==cert['groups']['K5eligible']['n']==56
    z=dict(archived_judges_checked=2000,historical_rows_recomputed=1205,official_input_sha_checked=2000,
           candidate_joint=m1,old111_joint=m0,candidate_rank_equivalent=rank(m1),old111_rank_equivalent=rank(m0),
           candidate_abs=v1,old111_abs=v0,leader_joint=best,mins_updated=sum(a!=b for a,b in zip(existing,common,strict=True)),
           applicable_K5=app,chosen19=chosen.count(19),chosen38=chosen.count(38),
           failures=problems,rounding='divmod integer half-up',no_actual_submission=True)
    print(json.dumps(z,indent=2,sort_keys=True))
if __name__=='__main__':main()
