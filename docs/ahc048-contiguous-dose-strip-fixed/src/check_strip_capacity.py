#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,re,sys,subprocess
from replay_bits import replay_bits
assert len(sys.argv)==4
dst=Path(sys.argv[1]);dst.mkdir(parents=True,exist_ok=False)
binary=Path('bin/strip_capacity').resolve()
vis=Path('official/tools/target/release/vis').resolve()
for where,q in zip(sys.argv[2:],(9,15),strict=True):
    base=Path(where)
    for r in csv.DictReader((base/'meta.csv').open()):
        inp=(base/'in'/(r['file']+'.txt')).resolve();data=inp.read_bytes()
        assert hashlib.sha256(data).hexdigest()==r['sha256']
        z=subprocess.run([binary,str(q)],input=data,capture_output=True,check=True,timeout=20)
        ans=(dst/(base.name+'.'+r['file']+'.out')).resolve();ans.write_bytes(z.stdout)
        text=z.stderr.decode().strip()
        (dst/(base.name+'.'+r['file']+'.log')).write_text(text+'\n')
        v=subprocess.run([vis,inp,ans],cwd=dst,capture_output=True,check=True,timeout=8)
        m=re.fullmatch(rb'Score = (\d+)\s*',v.stdout); assert m
        s=replay_bits(data,z.stdout)
        assert s[:3]==(int(m[1]),int(re.search(r' pours=(\d+)',text)[1]),int(re.search(r' ops=(\d+)',text)[1]))
        print(base.name,r['file'],r['seed'],text,'legal fixed-pattern geometry only',s[0],hashlib.sha256(z.stdout).hexdigest())
