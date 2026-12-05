import json,subprocess
from pathlib import Path
leaders=['0012','0011','0022','0039']
sample=[('grid-backward-gather-verify/in',x) for x in leaders]+[('reverse-shape-dev/in',f'{i:04d}') for i in (5,8,11,16)]
for i,(d,k) in enumerate(sample):
 for rep in range(2):
  for v in ('grid-score-pointer','grid-backward-gather')[::1 if (i+rep)%2==0 else -1]:
   r=subprocess.run(['bin/'+v+'-phase-trace'],input=Path(d,k+'.txt').read_bytes(),capture_output=True,check=True,timeout=2.0)
   trace=[]
   for line in r.stderr.decode().splitlines():
    a,b,c,e,f=line.split()
    trace.append([a,int(b),float(c),float(e),f])
   print(json.dumps(dict(panel=d,case=k,rep=rep,arm=v,phases=trace)),flush=True)
