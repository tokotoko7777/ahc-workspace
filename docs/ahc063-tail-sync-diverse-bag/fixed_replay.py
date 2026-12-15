#!/usr/bin/env python3
import csv,sys,subprocess,re,tempfile,statistics,hashlib
from pathlib import Path
from benchmark import replay
V,C,D,O=map(lambda x:Path(x).resolve(),sys.argv[1:5])
strict="--strict" in sys.argv
CAND=[x for x in sys.argv[5:] if x!="--strict"]
CAND=[Path(s).resolve() for s in CAND]
with tempfile.TemporaryDirectory() as tmp,O.open('w') as f:
    names='case seed N M C arm repeats ms steps skip sync board joins open open_win open_joins sha'.split()
    w=csv.DictWriter(f,names,lineterminator='\n');w.writeheader()
    for i,z in enumerate(csv.DictReader((C/'meta.csv').open())):
        case=C/(z['file']+'.txt')
        warm=D/(z['file']+'.txt')
        inp=case.read_bytes(); opts=set(); prev={}
        for j in range(4):
            arms=list(range(len(CAND)))
            arms=arms[(j+i)%len(arms):]+arms[:(j+i)%len(arms)]
            for k in arms:
                if j and k>=2 and "brute" in CAND[k].name:continue
                if j>1 and k>=2 and not strict:continue
                reps=12 if ("brute" not in CAND[k].name and (strict or k<2)) else 2
                result=subprocess.run([CAND[k],warm,str(reps)],input=inp,check=True,capture_output=True,timeout=22)
                sig=hashlib.sha256(result.stdout).hexdigest()
                e=replay(inp,result.stdout)
                if j==0:
                    q=Path(tmp)/'out';q.write_bytes(result.stdout)
                    t=subprocess.run([V,case,q],cwd=tmp,check=True,capture_output=True)
                    assert t.stdout.strip()==f"Score = {e['score']}".encode()
                if strict or k<=2:opts.add(sig)
                row=dict(zip(names[-10:-1],re.search(rb'^fixed (.+)$',result.stderr,re.M)[1].decode().split()))
                c,zr=int(row['joins']),int(row['steps'])+int(row['skip'])
                if strict or k<=2:
                    prev.setdefault(j,set()).add((c//reps,zr//reps))
                w.writerow({**{k:v for k,v in z.items() if k!='file'},'case':z['file'],'arm':CAND[k].name,'repeats':reps,'sha':sig,**row})
                f.flush()
        if len(opts)!=1 or max(map(len,prev.values()))!=1:raise ValueError((z,opts,prev))
