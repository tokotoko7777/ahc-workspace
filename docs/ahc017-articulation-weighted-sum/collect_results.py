#!/usr/bin/env python3
"""Audit same graph/case identities and connectivity; no solvers or timed replay."""
from pathlib import Path
import argparse,csv,hashlib,json
def case(d,n):
    p=d/'evidence'/(n+'.txt');s=d/'evidence'/(n+'.schedule')
    g=[tuple(map(int,z.split())) for z in p.read_text().splitlines()]
    N,M,D,K=g[0];es=g[1:M+1]
    days=list(map(int,s.read_text().split()))
    assert len(days)==M and all(1<=x<=D for x in days)
    assert all(days.count(a)<=K for a in range(1,D+1))
    for day in range(1,D+1):
        adj=[[] for _ in range(N)]
        for (u,v,w),a in zip(es,days,strict=True):
            if a!=day:adj[u-1].append(v-1);adj[v-1].append(u-1)
        seen={0};walk=[0]
        for u in walk:
            for v in adj[u]:
                if v not in seen:seen.add(v);walk.append(v)
        assert len(seen)==N,'old initial schedule not connected'
    with (d/'results'/(n+'.days.csv')).open() as f:
        rows=[{k:int(v) for k,v in r.items()} for r in csv.DictReader(f)]
    assert [x['day'] for x in rows]==[0,1,(D+1)//2,D]
    for r in rows:
        assert r['N']==N and r['direct_pair_sum']==r['block_pair_sum']
        assert r['active_M']==M-days.count(r['day'])
        assert r['direct_relax']==2*r['active_M']*(N-1) and r['direct_sources']==N-1
        assert r['unreachable_pairs']==0 and r['components']==1
        if r['blocks']==1:
            assert r['max_block']==N and all(r['direct_'+k]==r['block_'+k] for k in ('sources','relax','push','pop','pairs'))
    sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
    return dict(case=n,N=N,M=M,D=D,K=K,all_days_connected=True,scope=[r['day'] for r in rows],
                input_sha=sha(p),schedule_sha=sha(s),days=rows)
def main():
    p=argparse.ArgumentParser();p.add_argument('stage',type=Path);a=p.parse_args()
    data=[case(a.stage,n) for n in ('0000','0001')]
    r=[v for d in data for v in d['days'] if v['day']>0]
    ks=('direct_relax','block_relax','direct_push','block_push','direct_pop','block_pop','direct_sources',
        'block_sources','direct_pairs','block_pairs','tarjan_arcs','incidence_arcs','block_edge_visits')
    counts={k:sum(v[k] for v in r) for k in ks}
    counts['extra_graph_counter_only']=counts['tarjan_arcs']+counts['incidence_arcs']+counts['block_edge_visits']
    # Different operations are not directly interchangeable; record counts, not a runtime estimate.
    passes=counts['block_relax']*100<=counts['direct_relax']*90
    out=dict(case_count=len(data),workday_count=len(r),all_days_integer_exact=True,
       total_measured_graphs=sum(len(x['days']) for x in data), time_comparison_done=False,
       workday_counters=counts,reduction_relax=1-counts['block_relax']/counts['direct_relax'],
       max_vertices_outside_core=max(v['N']-v['max_block'] for v in r),
       all_other_blocks_one_edge=all(v['blocks']==v['bridges']+1 for v in r),
       advances=passes,data=data)
    print(json.dumps(out,indent=2))
if __name__=='__main__':main()
