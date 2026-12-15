from pathlib import Path
import csv,hashlib,subprocess,sys
g,official,work=map(lambda x:Path(x).resolve(),sys.argv[1:])
sizes={'dev':20,'hold':40,'extra':24,'kernel':10,'reserve':32}
used={int(x) for x in official.read_text().split()}
assert len(used)==3000
for f in (Path(__file__).parent/'excluded').glob("*.txt"):
    used.update(map(int,f.read_text().split()))
all_rows=[]
for mode,k in sizes.items():
    seeds=[int.from_bytes(hashlib.sha256(f'AHC045/multi-cut-quality-20261216/rev1/{mode}/{i}'.encode()).digest()[:8],'little') for i in range(k)]
    assert not used.intersection(seeds) and len(set(seeds))==k
    used.update(seeds)
    d=work/mode;d.mkdir(parents=True,exist_ok=True)
    ss=d/'seeds.txt';ss.write_text(''.join(f'{s}\n' for s in seeds))
    p=subprocess.run([g,ss,'-v','-d',d/'in'],check=True,capture_output=True,text=True,timeout=40)
    (d/'meta.csv').write_text(p.stdout)
    rows=list(csv.DictReader(p.stdout.splitlines()))
    assert [int(r['seed']) for r in rows]==seeds
    for r in rows:
        inp=(d/'in'/(r['file']+'.txt')).read_bytes()
        all_rows.append(dict(split=mode,**r,sha256=hashlib.sha256(inp).hexdigest()))
with (work/'cases.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,list(all_rows[0]),lineterminator='\n');w.writeheader();w.writerows(all_rows)
