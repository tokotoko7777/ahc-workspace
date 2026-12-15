#!/usr/bin/env python3
"""Read-only validation of the frozen hashes and published numeric evidence."""
from pathlib import Path
from hashlib import sha256
import csv,json,statistics
p=Path(__file__).resolve().parent
r=p/'results'
for line in (r/'frozen.sha256').read_text().splitlines():
    h,name=line.split()
    assert sha256((p/name).read_bytes()).hexdigest()==h
a=r/'authentic';s=json.loads((a/'summary.json').read_text())
rows=[]
for f in sorted(a.glob('case-*.csv')):
    with f.open() as ff:rows.extend(csv.DictReader(ff))
assert len(rows)==s['cases']==2000 and len({q['seed'] for q in rows})==2000
assert [q['file'] for q in rows]==[f'{i:04}'for i in range(2000)]
assert [sum(int(x[k])for x in rows)for k in ['previous_abs','control_score','candidate_score']]==[686563,684505,622464]
assert max(float(x['candidate_seconds'])for x in rows)==1.475524
def eq(e):
    d,n=map(int,e);a,b=divmod(10**9*n,d)
    return a+(2*b>=d)
for i in rows:
    v=int(i['common_min'])
    assert v==int(i['archive_min']) and v>0
    for k,q in [('mech39_abs','mech39_common'),('previous_abs','previous_common'),
                ('control_score','control_common'),('candidate_score','candidate_common')]:
        assert int(i[q])==eq((i[k],v))
assert sum(int(x['candidate_common']) for x in rows)==s['arms']['candidate']['common']==1256463699857
assert sum(int(x['mech39_common']) for x in rows)==s['shared_mech39']==1995670086683
assert sum(int(x['previous_common']) for x in rows)==s['arms']['previous']['common']==1129052611075
v=[int(q['candidate_score'])-int(q['control_score']) for q in rows]
assert [sum(x<0 for x in v),sum(x==0 for x in v),sum(x>0 for x in v)]==[1999,0,1]
assert max(v)==2 and min(v)==-115
gate=json.loads((r/'gate.json').read_text());assert gate['gate'] and gate['held']['n']==90 and gate['stress']['n']==40
for stem,bn,m in [('held-01','held',90),('stress-01','stress',40),('extra-held','held2',90),('twenty-grid','challenge',36)]:
    with (r/(stem+'.csv')).open() as ff: j=list(csv.DictReader(ff))
    with (p/'seeds'/(bn+'.csv')).open() as ff: meta={v['file']:v for v in csv.DictReader(ff)}
    assert len(meta)==m
    arms={x['arm'] for x in j};assert len(arms)*m==len(j)
    for arm in arms:
        k={x['file']:x for x in j if x['arm']==arm}
        assert k.keys()==meta.keys()
        assert all(x['seed']==meta[i]['seed'] and x['sha_in']==meta[i]['input_sha256'] for i,x in k.items())
x=json.loads((r/'extra-summary.json').read_text())
assert x['fresh_additional']['candidate']['total']==32770
assert x['challenge_N20K12']['candidate']['at_most_550']==13
assert x['memory']['peak_KiB']==12288
print(f"2000 cases, score {s['arms']['candidate']['common']}, homogeneous historical minimum; verified files and case sets")
