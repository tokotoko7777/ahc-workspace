#!/usr/bin/env python3
import csv,hashlib,io,sys,subprocess,tarfile,tempfile
from pathlib import Path
from collections import defaultdict
if len(sys.argv)!=6:
    raise SystemExit('usage: restore.py official_gen archived.tar.gz meta-member group-mode output-dir')
gen, archive, member, mode, output=sys.argv[1:]
gen,output=Path(gen).resolve(),Path(output).resolve()
(output/'in').mkdir(parents=True,exist_ok=True)
with tarfile.open(archive) as t:
    assert t.getmember(member).isfile()
    src=t.extractfile(member).read()
rows=list(csv.DictReader(io.StringIO(src.decode())))
groups=defaultdict(list)
for r in rows:
    k=(r['M'],r['U']) if mode=='fixed' else ()
    groups[k].append(r)
restored=0
with tempfile.TemporaryDirectory(prefix='regen_used_061_',dir=output) as t:
    base=Path(t)
    for g,gs in groups.items():
        fn=base/'seed.txt'
        fn.write_text(''.join(r['seed']+'\n' for r in gs))
        cmd=[str(gen),str(fn),'-d',str(base/'raw'),'-v']
        if g:cmd+=['--M',g[0],'--U',g[1]]
        data=subprocess.check_output(cmd,text=True)
        derived=list(csv.DictReader(data.splitlines()))
        assert len(derived)==len(gs)
        for r,x in zip(gs,derived,strict=True):
            assert all(r[k]==x[k] for k in ('seed','M','U'))
            b=(base/'raw'/(x['file']+'.txt')).read_bytes()
            h=hashlib.sha256(b).hexdigest()
            assert h==r['sha256'],(r,h)
            assert list(map(int,b.splitlines()[0].split()))==[10,int(r['M']),100,int(r['U'])]
            (output/'in'/(r['file']+'.txt')).write_bytes(b)
            restored+=1
(output/'meta.csv').write_bytes(src)
print('Exact archived input restoration',restored,'of',len(rows),'meta',hashlib.sha256(src).hexdigest())
