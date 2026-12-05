import csv,hashlib,json,subprocess
from pathlib import Path
with open('grid-score-pointer-official-actions.tsv') as f: rows=list(csv.DictReader(f,delimiter='\t'))[::4]
for i,x in enumerate(rows):
 p=Path(f'tools/in/{x["case"]}.txt')
 b=p.read_bytes()
 assert hashlib.sha256(b).hexdigest()==x['input_sha256']
 p=subprocess.run(['bin/grid-score-gather-kernel',str(i)],input=b+x['actions'].encode()+b'\n',capture_output=True,check=True,timeout=3)
 a,c,n=p.stdout.decode().split()
 print(json.dumps(dict(case=x['case'],scatter_ms=float(a),gather_ms=float(c),checked=int(n))),flush=True)
