#!/usr/bin/env python3
from pathlib import Path
from verify import replay
import csv,subprocess,tempfile,sys,hashlib
w=Path(sys.argv[1]);pure,base,kernel,cached=map(lambda x:Path(x).resolve(),sys.argv[2:6])
out=Path(sys.argv[6]);
with tempfile.TemporaryDirectory() as td,out.open('w') as o:
 x=Path(td)/'pure.txt'
 p=csv.writer(o,lineterminator='\n')
 p.writerow(['file','seed','trial','arm','before','after','attempts','states','accept','duplicates','nanos','sha'])
 for i,r in enumerate(csv.DictReader((w/'meta.csv').open())):
    src=(w/'in'/(r['file']+'.txt')).read_bytes()
    m=subprocess.run([pure],input=src,capture_output=True,check=True).stdout
    x.write_bytes(m)
    for rep in range(2):
        outs={}
        items=[('base',base),('kernel',kernel),('cached',cached)]
        for k,b in (items if (rep+i)%2==0 else items[::-1]):
            y=subprocess.run([b,x,'260'],input=src,capture_output=True,check=True)
            cols=y.stderr.decode().strip().split(',')
            assert replay(src,y.stdout)[0]==int(cols[1])
            p.writerow([r['file'],r['seed'],rep,k,*cols,hashlib.sha256(y.stdout).hexdigest()])
            outs[k]=y.stdout
        assert len(set(outs.values()))==1
    o.flush()
