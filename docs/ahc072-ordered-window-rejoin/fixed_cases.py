#!/usr/bin/env python3
import argparse,csv,subprocess,tempfile
from pathlib import Path
from verify import replay
p=argparse.ArgumentParser()
for k in ('tools','work','pure','diag','output'):p.add_argument(k,type=Path)
a=p.parse_args(); tool=(a.tools/'vis').resolve()
pure=a.pure.resolve(); diag=a.diag.resolve();
with tempfile.TemporaryDirectory() as d,a.output.open('w') as f:
  x=Path(d)/'pure.txt'
  columns='score trials legal staged hits nanos'.split()
  out=csv.writer(f,lineterminator='\n')
  out.writerow(['file','seed','sha_plan','l','r','shared','payload','old',*[f'{t}_{c}' for t in ['old','memo','stage','both'] for c in columns]])
  for r in csv.DictReader((a.work/'meta.csv').open()):
    name=r['file'];s=(a.work/'in'/(name+'.txt')).resolve()
    data=s.read_bytes()
    plan=subprocess.run([pure],input=data,capture_output=True,check=True).stdout
    x.write_bytes(plan)
    score=replay(data,plan)[0]
    v=subprocess.run([tool,s,x,'--no-vis'],cwd=d,capture_output=True,check=True)
    assert v.stdout.strip()==f'Score = {score}'.encode()
    cp=subprocess.run([diag,x,'4'],input=data,capture_output=True,check=True)
    from hashlib import sha256
    for row in csv.reader(cp.stdout.decode().splitlines()):out.writerow([name,r['seed'],sha256(plan).hexdigest(),*row])
    f.flush()
