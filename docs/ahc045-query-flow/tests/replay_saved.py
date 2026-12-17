"""Decode archived bytes and compare every numerical diagnostic that was stored."""
from pathlib import Path
import sys,csv,json,gzip,hashlib
from flow_audit_v3 import audit
for fn in sys.argv[1:]:
    p=Path(fn);trial=p.stem
    split=trial.split('-',1)[1]
    d=Path('dev')/split
    records={x['file']:x for x in json.loads((d/'manifest.json').read_text())['rows']}
    here=Path('raw')/trial
    n=0
    for r in csv.DictReader(p.open()):
        i=r['file'];a=r['arm'];m=records[i]
        data=(d/'in'/(i+'.txt')).read_bytes()
        assert r['seed']==m['seed'] and r['input_sha']==m['sha256']==hashlib.sha256(data).hexdigest()
        out,err=[gzip.decompress((here/(i+'-'+a+'.'+fmt+'.gz')).read_bytes()) for fmt in ('out','log')]
        z,s=audit(data,out,err)
        for k,v in z.items():
            if k in r:assert r[k]==str(v),(i,a,k,r[k],v)
        check=here/(i+'-'+a+'.shadow.gz')
        if check.exists():assert gzip.decompress(check.read_bytes())==s
        n+=1
    print(trial,n,'replayed',flush=True)
