"""Fixed work, rectangle-only data, isolate grouping before the first question."""
from pathlib import Path
import json,time,subprocess,hashlib,csv,re
p=Path(__file__).resolve().parent.parent
out=[]
for split in ('diag_nat','diag_sparse','diag_mid','diag_many'):
    d=p/'dev'/split
    for n,r in enumerate(csv.DictReader((d/'meta.csv').open())):
        if n>=5:break
        # The tested binary receives exactly the interactive public prefix.
        with (d/'in'/(r['file']+'.txt')).open('rb') as f:
            public=b''.join(f.readline() for i in range(2+int(r['N'])))
        phases=[]
        for rep in range(2):
            res=[None,None]
            for a in (range(2) if (n+rep)%2 else reversed(range(2))):
                now=time.perf_counter()
                x=subprocess.run([p/'bin'/f'group_fixed_{a}'],input=public,check=True,capture_output=True,timeout=7)
                wall=time.perf_counter()-now
                info=re.search(rb'^IRGROUP ([^\n]+)',x.stderr,re.M)
                assert info
                g=[list(map(int,k.split())) for k in x.stdout.splitlines()]
                sz=list(map(int,public.splitlines()[1].split()))
                assert list(map(len,g))==sz and sorted(u for G in g for u in G)==list(range(int(r['N'])))
                res[a]=dict(wall=wall,stats=info[1].decode().split(),hash=hashlib.sha256(x.stdout).hexdigest())
            assert res[0]['hash']==res[1]['hash']
            phases.append(res)
        assert phases[0][0]['hash']==phases[1][0]['hash']
        out.append(dict(split=split,seed=r['seed'],phases=phases))
print(json.dumps(out,indent=2))
