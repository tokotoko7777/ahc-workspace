import csv,hashlib,random,subprocess
from pathlib import Path
with open('grid-score-pointer-official-actions.tsv') as f: rows=list(csv.DictReader(f,delimiter='\t'))[::4]
rng=random.Random(73510)
count=0
for q in rows:
 inp=(Path('tools/in')/(q['case']+'.txt')).read_bytes()
 assert hashlib.sha256(inp).hexdigest()==q['input_sha256']
 paths=[q['actions']]
 for i in range(5):
  a=list(paths[0])
  for _ in range(5+3*i):a[rng.randrange(200)]=rng.choice('UDLR')
  paths.append(''.join(a))
 subprocess.run(['bin/reward-shape-check'],input=inp+('\n'.join(paths)+'\n').encode(),check=True,timeout=4)
 count+=6*len(paths)
print('identical neutral sweeps:',count)
