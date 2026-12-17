"""Check frozen numeric evidence and all saved logs without running solvers/scorers."""
from pathlib import Path
from hashlib import sha256
import csv,json,sys
p,r=map(Path,sys.argv[1:]); sha=lambda b:sha256(b).hexdigest()
def loadcsv(f):return list(csv.DictReader(f.open()))
plan=loadcsv(p/'selected.csv')
all_inputs=loadcsv(p/'generated.csv')
assert len(plan)==18 and len(all_inputs)==30 and sum(int(t['selected']) for t in all_inputs)==18
selected={q['case']:q for q in plan}
for z in all_inputs:
    assert sha((p/z['input_path']).read_bytes())==z['sha256']
lines=[json.loads(x) for x in (r/'raw-results.jsonl').read_text().splitlines()]
assert len(lines)==96
normal=set()
for q in lines:
    k,lab=q['case'],q['label']
    path=r/'single'/k
    assert (k,lab) not in normal
    normal.add((k,lab))
    assert q['input_sha']==selected[k]['sha256'] and int(q['seed'])==int(selected[k]['seed'])
    for suf,field in [('.out','out_sha'),('.err','err_sha')]:
        assert q[field]==sha((path/(lab+suf)).read_bytes())
    if q['valid']:
        assert q['judge_sha']==sha((path/(lab+'.out.judge')).read_bytes())
        assert q['score']==int((path/(lab+'.out.judge')).read_text().split()[-1])
        assert q['ops']==len((path/(lab+'.out')).read_bytes().splitlines())-39
    if 'candidate_development' in q:
        v=q['candidate_development']
        assert (v['out_sha'],v['judge_sha'],v['dose_sha'])==tuple(sha((path/(lab+s)).read_bytes()) for s in ('.k6.out','.k6.out.judge','.k6.dose'))
s=json.loads((r/'summary.json').read_bytes())
assert sum(s['counts'].values())==96
for k,c in s['clock'].items():
    data=(r/(k+'.clock.bin')).read_bytes() if (r/(k+'.clock.bin')).exists() else b''
    assert sha(data)==c['tape_hash'] and len(data)==8*c['positions']
print('30 raw input SHAs, 18 frozen selections,',len(lines),'raw dialogues + judge copies; all archived clock tape SHA match')
