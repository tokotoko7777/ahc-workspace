#!/usr/bin/env python3
"""Independent data-only audit for frozen AHC048 K6. Does not run a solver or scorer."""
import argparse,csv,hashlib,json
from collections import Counter
from pathlib import Path
import numpy as np
CASE_N=2000
PEOPLE_N=1205
SCORE_TABLE='94707ef0dc8cdf6d2fac510234b75854a6f5b1aff78687d4210d00d9a23ab715'
FROZEN_SRC='c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def rows(p):
    with p.open() as f:return list(csv.DictReader(f))
def as_int(z,c):return np.array([int(x[c]) for x in z],dtype=np.int64)
def rounded(cost,minima):
    # Independent vectorized quotient/remainder, including invalid masks.
    valid=cost>0
    den=np.where(valid,cost,1);m=minima*1000000000
    assert int(np.max(minima))<np.iinfo(np.int64).max//1000000000
    q,r=np.divmod(m,den)
    return np.where(valid,q+(2*r>=den),0)
def main():
    p=argparse.ArgumentParser();p.add_argument('scorecsv',type=Path);p.add_argument('results',type=Path)
    p.add_argument('--raw',type=Path,help='finished formal-2000 checkout; optional SHA check of all raw solver files')
    p.add_argument('--input-dir',type=Path,help='authentic cases/ directory; optional SHA and ordered whole check')
    a=p.parse_args();d=a.results.resolve();src=sha(a.scorecsv);assert src==SCORE_TABLE
    z=rows(d/'audit-cases.csv');s=json.loads((d/'audit.json').read_bytes());assert len(z)==CASE_N
    o=rows(d/'off-time-all.csv');h=rows(d/'history-recalc.csv');assert len(o)==1926 and len(h)==PEOPLE_N
    assert [q['file'] for q in z]==[f'{i:04d}' for i in range(CASE_N)]
    cases=[]
    with a.scorecsv.open() as f:
        r=csv.reader(f);head=next(r);assert head[:2]==['min','1000000000']
        for u,*cost in r:cases.append((u,cost))
    assert len(cases)==len({u for u,_ in cases})==PEOPLE_N
    historical=np.asarray([x for _,x in cases],dtype=np.int64)
    assert historical.shape==(PEOPLE_N,CASE_N)
    top_min=np.where(historical>0,historical,np.iinfo(np.int64).max).min(axis=0)
    if len(head)==CASE_N+2:assert np.array_equal(top_min,np.array(head[2:],dtype=np.int64))
    old=as_int(z,'old109_cost');new=as_int(z,'new_valid_cost')
    assert sum(old)==320787935 and np.all(old>=top_min)
    assert np.array_equal(as_int(z,'history_min'),top_min)
    pre=rounded(historical,top_min).sum(axis=1)
    assert int(pre.max())==1129730769846 and [cases[i][0] for i,x in enumerate(pre) if x==pre.max()]==['montplusa']
    assert int(rounded(old,top_min).sum())==240084604196
    assert 1+np.count_nonzero(pre>240084604196)==109
    lower=np.minimum(top_min,np.where(new>0,new,top_min))
    assert np.array_equal(as_int(z,'common_min'),lower)
    b=rounded(historical,lower).sum(axis=1)
    u,v=rounded(old,lower),rounded(new,lower)
    assert np.array_equal(as_int(z,'old_relative'),u) and np.array_equal(as_int(z,'new_relative'),v)
    assert np.array_equal(as_int(z,'relative_delta'),v-u)
    c=dict((name,(int(base),int(x))) for (name,_),base,x in zip(cases,pre,b,strict=True))
    assert all((int(x['original']),int(x['common']))==c[x['name']] for x in h)
    assert all(int(x['rank'])==1+np.count_nonzero(b>int(x['common'])) for x in h)
    assert h[0]['name']==s['common_leader'][0] and int(h[0]['common'])==s['common_leader'][1]==int(b.max())
    assert s['old109_relative_on_common_min']==int(u.sum()) and s['new_relative_on_common_min']==int(v.sum())
    assert s['gap_to_leader']==int(b.max()-v.sum()) and s['new_rank_equivalent']==1+np.count_nonzero(b>v.sum())
    assert s['ties_with_candidate']==np.count_nonzero(b==v.sum())
    assert s['minima_changed']==np.count_nonzero(top_min!=lower)
    assert s['strict_win']==bool(v.sum()>b.max()) and s['full_run_source']==FROZEN_SRC
    on=np.array([x['K']=='6' and int(x['T'])>=16006 for x in z])
    assert on.sum()==74 and [q['file'] for q,m in zip(z,on,strict=True) if not m]==[q['file'] for q in o]
    assert not any(x['k6_choice']!='0' or x['k6_ready']!='0' for x,m in zip(z,on,strict=True) if not m)
    assert len({q['input_sha'] for q in z})==CASE_N
    assert np.array_equal(np.array([x['status']=='ok' for x in z]),new>0)
    assert all(q['status']!='ok' or (
        q['official']==q['independent_bits']==q['independent_bfs']==q['new_valid_cost']
        and float(q['wall'])<3 and int(q['ops'])<=int(q['T'])) for q in z)
    for x,y in zip(o,[q for q,m in zip(z,on,strict=True) if not m],strict=True):
        assert all(x[k]==y[k] for k in ('seed','K','T','D','status','wall','old109_wall','cpu','old109_cpu','relative_delta'))
        assert abs(float(x['wall'])-float(x['old109_wall'])-float(x['wall_delta']))<1e-12
    raw=0
    if a.raw:
        for x in z:
            w=a.raw/('worker-'+x['worker'])
            for ext in ('out','err','judge'):
                assert sha(w/(x['file']+'.'+ext))==x[ext+'_sha'];raw+=1
    input_n=0
    if a.input_dir:
        agg=hashlib.sha256()
        for x in z:
            f=(a.input_dir/(x['file']+'.txt')).read_bytes()
            assert hashlib.sha256(f).hexdigest()==x['input_sha']
            agg.update(f);input_n+=1
        assert agg.hexdigest()==s['historical_evidence_sha']['ordered_inputs']
    print(json.dumps(dict(matches_1205x2000=True, cases=CASE_N,historic_participants=PEOPLE_N,scope=int(on.sum()),
          off_times=len(o), scorecsv_sha=src,source_sha=FROZEN_SRC, final_file_sha=sha(d/'audit-cases.csv'),
          valid=int(np.count_nonzero(new)), status=Counter(x['status'] for x in z),
          original_champion=1129730769846,original_109_recomputed=240084604196,
          old_common=int(u.sum()), new_common=int(v.sum()),leader_on_common=[h[0]['name'],int(b.max())],
          rank_equivalent=int(1+np.count_nonzero(b>v.sum())),ties=int(np.count_nonzero(b==v.sum())),
          minima_changes=int(np.count_nonzero(top_min!=lower)),raw_members_verified=raw,input_members_verified=input_n),indent=2))
if __name__=='__main__':main()
