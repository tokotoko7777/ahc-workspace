"""Re-read saved official dialogue tapes, verify IDs, score, both initial and final MSTs."""
from pathlib import Path
from hashlib import sha256
import sys,json,gzip,csv
from run_matched import decode
root=Path(__file__).resolve().parent.parent
for fn in sys.argv[1:]:
    p=Path(fn);name=p.stem;split=name.split('-')[1];t=root/'raw'/name
    manifest=json.loads((root/'dev'/split/'manifest.json').read_text())
    files={r['file']:r for r in manifest['rows']}
    n=0
    for row in csv.DictReader(p.open()):
        k=row['file'];r=files[k];a=row['arm'];assert r['seed']==row['seed']
        inp=(root/'dev'/split/'in'/(k+'.txt')).read_bytes()
        assert sha256(inp).hexdigest()==row['input_sha']==r['sha256']
        out,err=(gzip.decompress((t/(k+'-'+a+'.'+s+'.gz')).read_bytes()) for s in ('out','log'))
        d=decode(inp,out,err,float(row['wall']))
        for x,v in d.items():assert row[x]==str(v),(p,k,a,x,v,row[x])
        n+=1
    print(name,n,'verified',flush=True)
