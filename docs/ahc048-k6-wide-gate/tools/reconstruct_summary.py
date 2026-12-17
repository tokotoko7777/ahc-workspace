"""Independently assemble the frozen wide gate from archived rows; no solver or scorer."""
from pathlib import Path
from collections import defaultdict
from types import SimpleNamespace
import csv,json,sys
import run_wide_gate as gate
p,r,o=map(Path,sys.argv[1:]);o.mkdir(parents=True,exist_ok=False)
cases={z['case']:z for z in csv.DictReader((p/'selected.csv').open())}
data=[json.loads(z) for z in (r/'raw-results.jsonl').read_text().splitlines()]
assert len(cases)==96 and len(data)==498
rows=defaultdict(dict)
for z in data:
    k=z['case'];l=z['label']
    assert l not in rows[k] and z['input_sha']==cases[k]['sha256']
    rows[k][l]=z
pos={};off={};fixed={};ref={};clocks={}
for k,info in cases.items():
    d=rows[k];active=int(info['eligible'])
    if active:
        pos[k]={a:d['live-'+a] for a in 'ABD'};ref[k]=d['fixed-q30']
    else:
        off[k]={a:d['live-'+a] for a in ('A1','A2','D1','D2')}
        fixed[k]={a:d['fixed-'+a] for a in 'AD'}
for k,info in cases.items():
    if not info['logical_clock']:continue
    d=rows[k];active=int(info['eligible']);a='B' if active else 'A'
    x,y,z=[d[q] for q in ('clock-record','clock-'+a+'-replay','clock-D-replay')]
    c=gate.verify_clock_file(r/(k+'.clock.bin'),[x,y,z]);c['noarg_diagnostic']=info['logical_clock']=='off-default'
    if active:
        prev=gate.same(x,y)
        old=y.get('trace') is not None and all(u.get('trace')==y.get('trace') for u in (x,z))
        same_q=gate.candidate_equal(x,y,z,ref[k])
        b=y.get('k6') or {};new=z.get('k6') or {}
        old=old and bool(b and new and b['old']==new['old'])
        drawn=ref[k].get('candidate_development',{}).get('out_sha') if new.get('chosen')==30 else y['out_sha']
        c.update(same_old=old,repeat=prev,matching_candidate=same_q,matching_draw=z['out_sha']==drawn)
        c['ok']=all(c[d] for d in ('consumption_ok','same_old','repeat','matching_candidate','matching_draw'))
    else:
        c['same_old']=gate.same(x,y) and gate.same(x,z)
        c['ok']=c['consumption_ok'] and c['same_old']
    clocks[k]=c
gate.summarize(SimpleNamespace(out=o,rows=cases,flat=data),pos,off,fixed,ref,clocks)
print('offline gate assembled from raw rows')
