from pathlib import Path
import csv,hashlib,subprocess,sys
g,off,work=map(lambda x:Path(x).resolve(),sys.argv[1:])
sizes={'dev':18,'hold':40,'extra':24,'kernel':8,'reserve':32}
used={int(x) for x in off.read_text().split()}
assert len(used)==2000
for f in (Path(__file__).parent/'excluded').glob('*.txt'):
    used.update(map(int,f.read_text().split()))
manifest=[]
for grp,n in sizes.items():
    seeds=[int.from_bytes(hashlib.sha256(f'ahc056/suffix-proof-bridge/20261216/rev1/{grp}/{i}'.encode()).digest()[:8],'little') for i in range(n)]
    assert not(set(seeds)&used) and len(set(seeds))==n
    used.update(seeds)
    dest=work/grp;dest.mkdir(parents=True,exist_ok=True)
    me=dest/'seeds.txt';me.write_text(''.join(f'{v}\n' for v in seeds))
    r=subprocess.run([g,me,'-v','-d',dest/'in'],check=True,capture_output=True,text=True,timeout=30)
    (dest/'meta.csv').write_text(r.stdout)
    rr=list(csv.DictReader(r.stdout.splitlines()));assert [int(r['seed']) for r in rr]==seeds
    manifest.extend(dict(split=grp,**r,sha=hashlib.sha256((dest/'in'/(r['file']+'.txt')).read_bytes()).hexdigest()) for r in rr)
with (work/'cases.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,list(manifest[0]),lineterminator='\n');w.writeheader();w.writerows(manifest)
