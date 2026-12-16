#!/usr/bin/env python3
import argparse,csv,hashlib,json,tempfile,subprocess
from pathlib import Path
from bench import replay
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('raw',type=Path);p.add_argument('--official',type=Path);a=p.parse_args()
s=a.source.resolve();r=a.raw.resolve();v=a.official.resolve()if a.official else None
sha=lambda a:hashlib.sha256(a).hexdigest()
bighash=hashlib.sha256()
for d in (s,r):
 files=set()
 for l in (d/'SHA256SUMS').read_text().splitlines():
  h,f=l.split('  ',1);assert f not in files
  files.add(f);assert sha((d/f).read_bytes())==h,f
 assert len(files)+1==sum(q.is_file()for q in d.rglob('*'))
ref=json.loads((s/'audit/summary.json').read_text())
for k,h in ref['file_hashes'].items():assert sha((r/'official'/k).read_bytes())==h
for k,h in ref['source'].items():assert sha((s/'source'/f'{k}.cpp').read_bytes())==h
assert (s/'generated.csv').read_bytes()==(r/'generated.csv').read_bytes()==(r/'official/official-inputs.csv').read_bytes()
meta=list(csv.DictReader((r/'generated.csv').open()));assert len(meta)==2000
data=[]
for i,x in enumerate(meta):
 assert x['file']==f'{i:04d}'
 d=(r/'in'/f'{i:04d}.txt').read_bytes();data.append(d);bighash.update(d)
assert bighash.hexdigest()==ref['input_order_sha256']=='c9c9e337c35eccace0698af900acb9aedd89959462c2665a6e32d5cce9002427'
public={}
for f in sorted((s/'audit').glob('cases-*.csv')):
 for z in csv.DictReader(f.open()):
  i=int(z['i']);assert i not in public and z['input_sha']==sha(data[i])
  public[i]=z
assert len(public)==2000
cnt=0;legal=0;time=0;seen=set()
with tempfile.TemporaryDirectory() as work:
 for f in sorted((r/'results').glob('shard-*.csv')):
  for x in csv.DictReader(f.open()):
   k=x['arm'];i=int(x['case']);key=(i,k)
   assert key not in seen;seen.add(key)
   for h in ('score','C','Q','M','moves','trace','move_sha','output_sha','cpu','wall','cpu_id','legal','within_limit','reason'):
    assert public[i][k+'_'+h]==x[h],(i,k,h)
   o=r/'outputs'/f.stem/f"{x['case']}.{k}.out";d=o.read_bytes()
   assert sha(d)==x['output_sha'] and sha(data[i])==x['input_sha']
   assert int(float(x['wall'])<2.)==int(x['within_limit'])
   if x['legal']=='1':
    z=replay(data[i],d);assert z==tuple(int(x[f])for f in ('score','C','Q','M','moves','trace')) and z[4]==int(x['X'])
    path=replay(data[i],d,True)
    assert sha('\n'.join(','.join(map(str,h))for h in path).encode())==x['move_sha']
    if v:
     z0=subprocess.run([v,r/'in'/f'{i:04d}.txt',o],cwd=work,capture_output=True,check=True,timeout=8.)
     assert z0.stdout.strip()==f"Score = {x['score']}".encode()
   legal+=int(x['legal']);time+=int(x['within_limit']);cnt+=1
assert cnt==4000 and legal==sum(z['legal']for z in ref['performance'].values()) and time==sum(z['within_2']for z in ref['performance'].values())
print('same original inputs',len(data),'exact traces',cnt,'legal',legal,'under two seconds',time,'official replay',bool(v))
