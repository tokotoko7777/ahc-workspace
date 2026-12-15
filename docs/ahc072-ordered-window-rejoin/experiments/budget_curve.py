#!/usr/bin/env python3
"""No timer in the patch search. Nested fixed attempts on the same frozen plan."""
import argparse,csv,hashlib,subprocess,tempfile
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from verify import replay
p=argparse.ArgumentParser()
for k in ('tools','cases','pure','test','out'):p.add_argument(k,type=Path)
p.add_argument('--attempts',nargs='+',type=int,default=[180,650,1800])
a=p.parse_args()
with tempfile.TemporaryDirectory() as d,a.out.open('w') as f:
    d=Path(d);out=csv.writer(f,lineterminator='\n')
    out.writerow('file seed N K M walls iterations before after tried states accepted duplicates ns sha'.split())
    plan=d/'root.txt';ans=d/'ans.txt'
    for q in csv.DictReader((a.cases/'meta.csv').open()):
        b=(a.cases/'in'/(q['file']+'.txt')).resolve()
        data=b.read_bytes()
        stock=subprocess.run([a.pure.resolve()],input=data,capture_output=True,check=True).stdout
        plan.write_bytes(stock)
        last=replay(data,stock)[0]
        for n in a.attempts:
            z=subprocess.run([a.test.resolve(),plan,str(n)],input=data,capture_output=True,check=True)
            rows=z.stderr.decode().strip().split(',')
            score=replay(data,z.stdout)[0]
            assert score==int(rows[1])<=last
            last=score;ans.write_bytes(z.stdout)
            v=subprocess.run([(a.tools/'vis').resolve(),b,ans,'--no-vis'],cwd=d,capture_output=True,check=True)
            assert v.stdout.strip()==f'Score = {score}'.encode()
            out.writerow([*(q[k] for k in 'file seed N K M walls'.split()),n,*rows,hashlib.sha256(z.stdout).hexdigest()])
        f.flush()
