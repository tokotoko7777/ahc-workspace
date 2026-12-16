from pathlib import Path
import hashlib,json,sys
root,seed,*dirs=map(Path,sys.argv[1:])
x=seed.read_bytes()
assert hashlib.sha256(x).hexdigest()=='8a39261299bef0387172c0e0c4523c49b0cb993efd4f702ec7cf5124cf5b4c55'
r=set(map(int,x.split()));assert len(r)==5000
for d in dirs:
 for p in d.rglob('manifest.json'):
  try:
   z=json.loads(p.read_bytes())
   if isinstance(z,dict): continue
   r.update(int(a['seed']) for a in z if isinstance(a,dict) and 'seed' in a)
  except (ValueError,KeyError,PermissionError):
   continue
root.write_text(''.join(f'{s}\n' for s in sorted(r)))
