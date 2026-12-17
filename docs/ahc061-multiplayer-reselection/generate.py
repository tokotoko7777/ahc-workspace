#!/usr/bin/env python3
"""Generate independent development or frozen validation cases. Reads no outcomes."""
from pathlib import Path
import csv,sys,hashlib,subprocess,itertools
here=Path(__file__).resolve().parent
gen=Path(sys.argv[1]).resolve()
parent=Path(sys.argv[2])
split=sys.argv[3]
mode={'dev':1,'pilot':2,'test':0,'natural':0,'stress':1,'strata':4,'front':0,'confirm':0}[split]
used=set(map(int,(here/'excluded.txt').read_text().split()))
if split in ('natural','stress','confirm'):
    used.update(map(int,(here/'development.txt').read_text().split()))
for p in sorted(parent.glob('*/meta.csv')):
    if p.parent.name!=split: used.update(int(x['seed']) for x in csv.DictReader(p.open()))
root=parent/split
root.mkdir(exist_ok=True,parents=True)
dest=root/'in'
dest.mkdir(exist_ok=True)
groups=[(m,u,mode) for m in range(2 if split!='pilot' else 3,9) for u in (1,3,5)] if mode else [(0,0,{'test':14,'natural':56,'front':36,'confirm':48}[split])]
rows=[]
for m,u,n in groups:
    d=root/f'g{m}-{u}'
    path=d/'seeds.txt'
    d.mkdir(exist_ok=True)
    def derive(i):return int.from_bytes(hashlib.sha256(f'ahc061-reselect-rival-v1/20261217/{split}/{m}/{u}/{i}'.encode()).digest()[:8],'big')
    seeds=[derive(i) for i in range(n)]
    assert not(set(seeds)&used) and len(set(seeds))==n
    used.update(seeds)
    path.write_text(''.join(f'{x}\n' for x in seeds))
    command=[gen,path,'-d',d/'in','-v']
    if m:command+=['--M',str(m),'--U',str(u)]
    result=subprocess.run(command,text=True,capture_output=True,check=True)
    for r,seed in zip(csv.DictReader(result.stdout.splitlines()),seeds,strict=True):
        assert int(r['seed'])==seed
        data=(d/'in'/(r['file']+'.txt')).read_bytes()
        M,U=int(r['M']),int(r['U'])
        assert not m or (m,u)==(M,U)
        assert list(map(int,data.splitlines()[0].split()))==[10,M,100,U]
        rows.append((seed,M,U,hashlib.sha256(data).hexdigest(),data))
with (root/'meta.csv').open('w') as fp:
    w=csv.writer(fp,lineterminator='\n')
    w.writerow(('file','seed','M','U','sha256'))
    for i,(seed,m,u,sha,data) in enumerate(sorted(rows)):
        file=f'{i:04}'
        (dest/(file+'.txt')).write_bytes(data)
        w.writerow((file,seed,m,u,sha))
print(split,len(rows),hashlib.sha256((root/'meta.csv').read_bytes()).hexdigest())
