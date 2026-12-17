"""Recreate the scored evidence inventory without running a solver or reading rankings."""
from pathlib import Path
from hashlib import sha256
from collections import Counter
import csv,json,sys
p,r=map(Path,sys.argv[1:]);sha=lambda b:sha256(b).hexdigest()
def rows(f):return list(csv.DictReader(f.open()))
plan=rows(p/'selected.csv');full=rows(p/'generated.csv')
assert len(plan)==96 and len(full)==200 and sum(int(t['selected']) for t in full)==96
selected={q['case']:q for q in plan}
assert len(selected)==len({r['sha256'] for r in plan})==96
for z in full:assert sha((p/z['input_path']).read_bytes())==z['sha256']
lines=[json.loads(x) for x in (r/'raw-results.jsonl').read_text().splitlines()]
unique=set();typ=Counter();valid=0;fixed_candidates=0
for q in lines:
    k,lab=q['case'],q['label'];f=r/'single'/k
    assert (k,lab) not in unique
    unique.add((k,lab));typ[q['kind']]+=1
    assert q['input_sha']==selected[k]['sha256'] and int(q['seed'])==int(selected[k]['seed'])
    for suf,field in [('.out','out_sha'),('.err','err_sha')]:
        assert q[field]==sha((f/(lab+suf)).read_bytes())
    if q['valid']:
        valid+=1
        assert q['judge_sha']==sha((f/(lab+'.out.judge')).read_bytes())
        assert q['score']==int((f/(lab+'.out.judge')).read_text().split()[-1])
        assert q['ops']==len((f/(lab+'.out')).read_bytes().splitlines())-39
    if 'candidate_development' in q:
        fixed_candidates+=1
        v=q['candidate_development']
        assert (v['out_sha'],v['judge_sha'],v['dose_sha'])==tuple(sha((f/(lab+s)).read_bytes()) for s in ('.k6.out','.k6.out.judge','.k6.dose'))
s=json.loads((r/'summary.json').read_bytes())
assert typ==dict(live=336,fixed=96,clock=18,**{'fixed-draw':48}) and sum(s['counts'].values())==len(lines)==498
assert len(s['clock'])==6
for k,c in s['clock'].items():
    q=r/(k+'.clock.bin');data=q.read_bytes() if q.exists() else b''
    assert sha(data)==c['tape_hash'] and len(data)==8*c['positions']
print('200 frozen raw inputs, 96 selections, 498 dialogue logs,',valid,'valid and archived official judge hashes,',fixed_candidates,
      'separate q30 draws, all clock SHAs verified')
