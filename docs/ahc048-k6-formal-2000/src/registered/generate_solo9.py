"""Approved launcher invokes this for independent probes only, not true inputs."""
import csv,hashlib,os,subprocess,sys
from pathlib import Path
assert os.environ.get('K6_FORMAL_APPROVAL')=='approved' and os.environ.get('K6_FORMAL_LOCK')=='held'
plan,out=[Path(x).resolve() for x in sys.argv[1:3]]
gen=Path(__file__).resolve().parents[1]/'bin/official-gen'
sha=lambda z:hashlib.sha256(z).hexdigest()
assert sha(gen.read_bytes())=='03927425e622bff5aec80ce24f05f2070c7e9b8a1d0477ac5ba63f3b80894c72'
rows=list(csv.DictReader((plan/'solo9-planned.csv').open()));assert len(rows)==9
assert not {int(z['seed']) for z in rows}&set(map(int,(plan/'excluded-seeds.txt').read_bytes().split()))
deny=set((plan/'excluded-input-hashes.txt').read_text().split())
out.mkdir(exist_ok=False);outrows=[]
for x in rows:
 d=out/x['file'];d.mkdir()
 (d/'seed.txt').write_text(x['seed']+'\n')
 cmd=[gen,d/'seed.txt','-d',d/'in','-v','--K',x['K'],'--T',x['T']]
 if x['D']:cmd+=['--D',x['D']]
 p=subprocess.run(cmd,check=True,capture_output=True)
 (d/'meta.csv').write_bytes(p.stdout)
 assert len(a:=list(csv.DictReader((d/'meta.csv').open())))==1
 m=a[0];assert all(m[k]==x[k] for k in ('seed','K','T')) and (not x['D'] or x['D']==m['D'])
 f=d/'in/0000.txt';h=sha(f.read_bytes())
 assert h not in deny;deny.add(h)
 outrows.append(dict(x,D=m['D'],input_path=str(f),input_sha=h))
with (out/'solo.csv').open('x') as f:
 w=csv.DictWriter(f,list(outrows[0]),lineterminator='\n');w.writeheader();w.writerows(outrows)
print('independent solo9 generated and frozen',sha((out/'solo.csv').read_bytes()))
