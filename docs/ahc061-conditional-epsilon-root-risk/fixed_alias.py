import csv,sys,subprocess,time,os,re,hashlib,tempfile
from pathlib import Path
from benchmark import replay
tester,ref,cohort,old,new,out=map(lambda z:Path(z).resolve(),sys.argv[1:])
with out.open('w') as f:
    w=csv.writer(f,lineterminator='\n');w.writerow(('case','seed','M','U','round','arm','seconds','output_sha','proposals','reuse'))
    for i,row in enumerate(csv.DictReader((cohort/'meta.csv').open())):
        inp=(cohort/'in'/(row['file']+'.txt')).read_bytes()
        n,m,t,u=map(int,inp.split()[:4])
        z=subprocess.run([tester,ref],input=inp,check=True,capture_output=True,timeout=2.3,env={**os.environ,'AHC061_TRACE':'1'})
        moves=re.findall(rb'^Turn (.+)$',z.stderr,re.M)
        assert t==len(moves)
        assert [str(replay(inp,[list(map(int,x.split())) for x in moves])).encode()]==re.findall(rb'^Score = (\d+)$',z.stderr,re.M)
        data=b' '.join(inp.split()[:4+n*n+2*m])+b'\n'+b'\n'.join(moves)
        hashes=set()
        for r in range(5):
            runs=[('off',old),('on',new)]
            for k,exe in runs[::(-1 if (r+i)%2 else 1)]:
                st=time.perf_counter()
                q=subprocess.run([exe],input=data,check=True,capture_output=True,timeout=3)
                tt=time.perf_counter()-st
                x=hashlib.sha256(q.stdout).hexdigest()
                hashes.add(x)
                proposals,reuse=map(int,q.stderr.split())
                w.writerow((row['file'],row['seed'],m,u,r,k,tt,x,proposals,reuse))
                f.flush()
        assert len(hashes)==1,hashes
