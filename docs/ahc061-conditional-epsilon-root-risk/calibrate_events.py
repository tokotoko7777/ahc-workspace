"""Identical public transcripts, including the competing risk at our actual move."""
import csv,os,re,subprocess,sys
from pathlib import Path
from benchmark import replay
tester,ref,cases,old,new,out=map(lambda z:Path(z).resolve(),sys.argv[1:])
with out.open('w') as f:
    wr=csv.writer(f,lineterminator='\n')
    wr.writerow('case seed M U arm phase n nll at_risk event_nll event_brier event_tophit value_weight weighted_nll'.split())
    for row in csv.DictReader((cases/'meta.csv').open()):
        inp=(cases/'in'/(row['file']+'.txt')).read_bytes()
        n,m,t,u=map(int,inp.split()[:4])
        ans=subprocess.run([tester,ref],input=inp,capture_output=True,check=True,timeout=2.4,env={**os.environ,'AHC061_TRACE':'1'})
        moves=[list(map(int,x.split())) for x in re.findall(rb'^Turn (.+)$',ans.stderr,re.M)]
        score=replay(inp,moves)
        assert [str(score).encode()]==re.findall(rb'^Score = (\d+)$',ans.stderr,re.M)
        public=b' '.join(inp.split()[:4+n*n+2*m])+b'\n'+(''.join(' '.join(map(str,move))+'\n' for move in moves)).encode()
        for label,exe in [('particle',old),('integrated',new)]:
            z=subprocess.run([exe],input=public,capture_output=True,check=True,timeout=2.4)
            for phase,line in enumerate(z.stdout.decode().splitlines()):
                wr.writerow([row['file'],row['seed'],m,u,label,phase,*line.split()])
            f.flush()
