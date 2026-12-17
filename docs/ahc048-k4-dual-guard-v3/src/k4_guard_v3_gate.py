#!/usr/bin/env python3
"""Keep the original V2 guard calculations verbatim (including thresholds)."""
import csv,hashlib,json,math,random,statistics,sys
from pathlib import Path
d=Path(sys.argv[1])
previous=Path(sys.argv[2])
groups=('short','edge','kshort','klong')
v2=Path(__file__).with_name('k4_dual_v2_gate.py').read_bytes()
assert hashlib.sha256(v2).hexdigest()=='7478d3b63ba6c3f08f67d0d8af099066fef6561d2957c353b6564ce4a1c4f7ea'
# Execution reads the exact guard-only subsection from the trusted frozen V2 gate, not evaluated code/text from a contestant.
block=v2.decode().split('controls_errors=[];diffs=[];fixed_ok=True;neg_zero=True\n',1)[1].split('verdict=pos_ok',1)[0]
block='controls_errors=[];diffs=[];fixed_ok=True;neg_zero=True\n'+block
def read(root,selected,n):
    by={}
    scores=sorted((r for r in csv.DictReader((root/'scores.csv').open()) if int(r['eligible'])==0),key=lambda r:(r['trial']=='fixed',))
    assert len(scores)==24*n
    for r in scores:
        for k in ('score','done','eligible','position','chosen','ops','pours','T','build_us','q19_done','q38_done','integer','q19','q38'):
            r[k]=int(r[k])
        for k in ('wall_s','cpu_s'):r[k]=float(r[k])
        z=by.setdefault(r['case'],{})
        assert r['mode'] not in z
        z[r['mode']]=r
    assert len(by)==4*n and all(set(z)=={'A1','A2','D1','D2','FA','FD'} for z in by.values())
    g={x:[] for x in groups}
    for z in by.values():
        stem,kind=z['A1']['group'].rsplit('-',1)
        assert stem==selected
        g[kind].append(z)
    assert set(map(len,g.values()))=={n}
    for cases in g.values():
        assert len({z['A1']['seed'] for z in cases})==n
        assert len({z['A1']['in_sha'] for z in cases})==n
    assert len({z['A1']['seed'] for z in by.values()})==4*n
    return scores,g
def evaluate(scores,g):
    a=dict(groups_no=g,tests=scores,math=math,random=random,statistics=statistics)
    exec(compile(block,'unchanged_V2_guard','exec'),a,a)
    info=dict(guard_pass=a['guard'],
          time_ok=a['max_wall']<=2.60 and a['max_build']<=80000,
          count=len(scores),cases=len(a['diffs']),max_wall=a['max_wall'],max_live_wall=a['max_live'],max_build=a['max_build'],
          guard_fixed_identical=a['fixed_ok'],guard_zero=a['neg_zero'],guard_mean=a['mean'],
          guard_dispersion=a['disp'],guard_max_tail=a['tail'],guard_local=a['local_stats'])
    info['guard_and_time']=info['guard_pass'] and info['time_ok']
    return info,a['diffs']
raw,new=read(d,'k4-dual-guard-v3',12)
old,vold=read(previous,'k4-dual-v2',4)
assert {(x['A1']['seed']) for a in new.values() for x in a}.isdisjoint({x['A1']['seed'] for a in vold.values() for x in a})
assert {(x['A1']['in_sha']) for a in new.values() for x in a}.isdisjoint({x['A1']['in_sha'] for a in vold.values() for x in a})
info,diffs=evaluate(raw,new)
prior,pdiffs=evaluate(old,vold)
joined,jdiffs=evaluate(old+raw,{g:vold[g]+new[g] for g in groups})
truth=json.loads((previous/'summary.json').read_text())
assert not truth['independent_pass'] and not prior['guard_and_time']
for k in ('guard_mean','guard_dispersion','guard_max_tail','guard_local','guard_pass','guard_fixed_identical','guard_zero'):
    assert prior[k]==truth[k]
for q,ds in [('guard_diffs.csv',diffs),('v2_guard_diffs_recomputed.csv',pdiffs),('guard_combined_reference.csv',jdiffs)]:
    with (d/q).open('w') as f:
        s=csv.DictWriter(f,fieldnames=ds[0].keys());s.writeheader();s.writerows(ds)
legacy1=json.loads(Path('run/k4-dual-hold48/summary.json').read_text())
assert legacy1['independent_pass'] is False
result=dict(new_v3_guard_only=info,old_v2_guard_only=prior,
            combined_v2_v3_guard_reference=joined,combined_reference_not_a_gate=True,
            prior_v1_full_pass=legacy1['independent_pass'],prior_v1_outside_identical=legacy1['outside_identical'],
            prior_v2_full_pass=truth['independent_pass'],applicable_measured_in_this_run=0,
            v3_guard_gate_pass=info['guard_and_time'],official_2000_started=False)
(d/'summary.json').write_text(json.dumps(result,indent=2,sort_keys=True)+'\n')
print(json.dumps(result,indent=2,sort_keys=True))
