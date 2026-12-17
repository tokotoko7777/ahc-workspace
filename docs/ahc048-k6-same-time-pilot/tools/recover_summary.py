"""Redo only the preregistered aggregation from the complete immutable raw ledger."""
from pathlib import Path
from hashlib import sha256
from types import SimpleNamespace
import csv,json,sys
root=Path(__file__).resolve().parents[1]
src=root/'tools/run_small_pilot.py'
text=src.read_text()
# Execution completed all 96 solver outputs before this reporting-only bug.
a="key=r['case'];live=pos[r];a,b,d=[live[k] for k in 'ABD'];z=ref[key]"
b="key=r;live=pos[r];a,b,d=[live[k] for k in 'ABD'];z=ref[key]"
assert text.count(a)==1
ns=dict(__file__=str(src),__name__='k6_readback_only')
exec(compile(text.replace(a,b),str(src),'exec'),ns)
g,out=map(Path,sys.argv[1:])
r={r['case']:r for r in csv.DictReader((g/'selected.csv').open())}
lines=[json.loads(z) for z in (out/'raw-results.jsonl').read_text().splitlines()]
assert len(lines)==96 and len(r)==18 and not (out/'summary.json').exists()
by={k:{} for k in r}
for z in lines:
    c=z['case'];l=z['label']
    assert l not in by[c] and z['input_sha']==r[c]['sha256']
    by[c][l]=z
pos={};off={};fixes={};refs={};clocks={}
for k,v in r.items():
    w=by[k];app=int(v['eligible'])
    if app:
        refs[k]=w['fixed-q30'];pos[k]={a:w['live-'+a] for a in 'ABD'}
    else:
        off[k]={a:w['live-'+a] for a in ('A1','A2','D1','D2')}
        fixes[k]={a:w['fixed-'+a] for a in 'AD'}
for k,v in r.items():
    if not v['logical_clock']:continue
    applicable=int(v['eligible']);w=by[k];a='B' if applicable else 'A'
    one,two,three=[w[q] for q in ('clock-record','clock-'+a+'-replay','clock-D-replay')]
    c=ns['verify_clock_file'](out/(k+'.clock.bin'),(one,two,three))
    if applicable:
        repeat=ns['same'](one,two)
        old=all(z.get('trace') is not None and two.get('trace')==z.get('trace') for z in (one,three))
        q=ns['candidate_equal'](one,two,three,refs[k]);D=three.get('k6') or {};B=two.get('k6') or {}
        orig=(B.get('old')==D.get('old')) if D and B else False
        act=three['out_sha']==(refs[k].get('candidate_development',{}).get('out_sha') if D.get('chosen')==30 else two['out_sha'])
        c.update(same_old=old and orig,repeat=repeat,matching_candidate=q,matching_draw=act)
        c['ok']=all(c[t] for t in ('consumption_ok','same_old','repeat','matching_candidate','matching_draw'))
    else:
        c.update(same_old=ns['same'](one,two) and ns['same'](one,three))
        c['ok']=c['consumption_ok'] and c['same_old']
    clocks[k]=c
ns['summarize'](SimpleNamespace(rows=r,flat=lines,out=out),pos,off,fixes,refs,clocks)
# The aggregation helper is a later process and no longer owns solver children.
j=out/'summary.json'
blob=json.loads(j.read_bytes())
blob['maxrss_kib_children_including_judges']=None
blob['aggregation_note']='solver runner logged all 96, then hit a post-run key-type error; computed from immutable logs; no repeated case; RSS unavailable'
j.write_text(json.dumps(blob,indent=2,sort_keys=True)+'\n')
