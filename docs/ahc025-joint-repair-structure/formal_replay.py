#!/usr/bin/env python3
"""True official original campaign. Guarded, resumable per case, frozen solver only."""
import argparse,csv,concurrent.futures,hashlib,json,os,re,subprocess,time
from pathlib import Path
from bench import replay
p=argparse.ArgumentParser()
for key in ('archive','official','freeze','gate','artifact','artifact_copy','candidate','work'):
    p.add_argument(key,type=Path)
p.add_argument('--cores',default='0,1,2,4,5,7')
a=p.parse_args()
a.archive=a.archive.resolve();a.official=a.official.resolve()
a.candidate=a.candidate.resolve();a.work=a.work.resolve()
hash=lambda b:hashlib.sha256(b).hexdigest()
m=json.loads(a.freeze.read_text());g=json.loads(a.gate.read_text())
assert m['frozen'] and m['library_readback'] and g['eligible'] and m['source_sha256']==g['source_sha256']
assert a.artifact.read_bytes()==a.artifact_copy.read_bytes() and os.getxattr(a.artifact_copy,'user.library-file-id').startswith(b'libfile_')
assert hash(a.candidate.read_bytes())==m['binary_sha256']
expected={'seeds':'8a39261299bef0387172c0e0c4523c49b0cb993efd4f702ec7cf5124cf5b4c55',
'inputs':'f976c335d6768704d98d48ff174bab34fff41a4ab1b72d91d74fd142a07b91ad',
'scores':'3656f77a7b2c5c59e1e1e78d39eeb5c47d89f830e24d708da2beba914ec1dbeb',
'ranks':'eb86244b1287b95a65023919a5925cdda3845f0605fd30014651feb9be08c4af',
'tools.zip':'ac864127f401f74403a464f45d4188ba65e5caa680ab42e2f14bd6824710fdfe'}
for n,want in expected.items():assert hash((a.archive/n).read_bytes())==want
a.work.mkdir(parents=True,exist_ok=True)
inp=a.work/'in'
if not inp.exists():
 subprocess.run([a.official/'gen',a.archive/'seeds','--dir',inp],cwd=a.work,check=True)
d=hashlib.sha256()
rows=list(csv.DictReader((a.archive/'inputs').open()))
assert len(rows)==5000
base=a.work/'case';base.mkdir(exist_ok=True)
for z in rows:
    f=inp/(z['file']+'.txt');v=f.read_bytes(); d.update(v)
    assert tuple(map(int,v.splitlines()[0].split()))==tuple(int(z[k])for k in ('N','D','Q'))
    z['input_sha256']=hash(v)
assert d.hexdigest()=='b62d14f9d307992485fc99877aec2444c08b4ebff4e05ecb510940fcd552037e'
cores=list(map(int,a.cores.split(',')))
def worker(n,cpu):
 os.sched_setaffinity(0,{cpu})
 count=0
 for i in range(n,5000,len(cores)):
    z=rows[i];u=z['file'];fp=base/(u+'.json')
    if fp.exists():
       old=json.loads(fp.read_text());assert all(old[k]==v for k,v in z.items()) and old['binary_sha256']==m['binary_sha256']
       continue
    content=(inp/(u+'.txt')).read_bytes()
    assert hash(content)==z['input_sha256']
    start=time.monotonic()
    t=subprocess.run([a.official/'tester',a.candidate],input=content,capture_output=True,timeout=2.4,check=True)
    secs=time.monotonic()-start
    one=replay(content,t.stdout)['absolute']
    mm=re.search(rb'Score = (\d+)',t.stderr)
    assert mm and int(mm[1])==one and secs<2.,(u,secs,t.stderr)
    info=z|dict(score=one,seconds=secs,output_sha256=hash(t.stdout),binary_sha256=m['binary_sha256'])
    t=fp.with_suffix('.working')
    t.write_text(json.dumps(info,separators=(',',':'))+'\n');t.replace(fp)
    count+=1
    if count%50==0:print(n,i,count,flush=True)
 return n,count
if __name__=='__main__':
 with concurrent.futures.ProcessPoolExecutor(max_workers=len(cores)) as e:
  for result in e.map(worker,range(len(cores)),cores):print(result,flush=True)
 assert len(list(base.glob('*.json')))==5000
