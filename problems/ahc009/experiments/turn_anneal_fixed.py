import csv,hashlib,json,subprocess
from pathlib import Path
a=Path('grid-forward-restrict-official-actions.tsv')
with a.open() as f:
    rows=list(csv.DictReader(f,delimiter='\t'))[::6][:16]
for i,r in enumerate(rows):
    inp=(Path('tools/in')/f'{r["case"]}.txt').read_bytes()
    assert hashlib.sha256(inp).hexdigest()==r['input_sha256']
    inp=inp+r['actions'].encode()+b'\n'
    measured={}
    for arm in ('old','lazy')[::1 if i%2==0 else -1]:
        s=subprocess.run([{'old':'bin/turn-anneal-fixed','lazy':'bin/turn-anneal-lazy-fixed'}[arm]],input=inp,capture_output=True,check=True,timeout=4)
        trace,wall=s.stderr.decode().splitlines()
        measured[arm]=[hashlib.sha256(s.stdout).hexdigest(),trace,float(wall.split()[1])]
    checker=subprocess.run(['bin/turn-anneal-lazy-fixed-check'],input=inp,capture_output=True,check=True,timeout=4)
    assert hashlib.sha256(checker.stdout).hexdigest()==measured['lazy'][0]
    assert measured['old'][:2]==measured['lazy'][:2],(r['case'],measured)
    print(json.dumps(dict(case=r['case'],**measured)),flush=True)
