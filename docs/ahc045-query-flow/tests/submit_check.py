"""Verify standalone build without experiment-only audit macros."""
from pathlib import Path
import json,subprocess,time,re,hashlib
from independent import score
r=Path.cwd();rows=[]
for split in ['v3_nat','v3_balanced','v3_pack','v3_thin']:
    data=(r/'dev'/split/'in/0000.txt').read_bytes()
    a=time.monotonic()
    q=subprocess.run([r/'official/tester',r/'bin/submit'],input=data,capture_output=True,timeout=2.3,check=True)
    d=time.monotonic()-a
    s=score(data,q.stdout)
    assert re.findall(rb'^Score = (\d+)$',q.stderr,re.M)==[str(s['score']).encode()] and d<2
    rows.append(dict(split=split,wall=d,input_sha=hashlib.sha256(data).hexdigest(),**s))
(r/'results/submit-checks.json').write_text(json.dumps(rows,indent=1)+'\n')
print('Standalone GNU C++23:',len(rows),'cases legal, max wall',max(z['wall'] for z in rows))
