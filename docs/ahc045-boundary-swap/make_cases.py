from pathlib import Path
import csv,hashlib,subprocess,sys
g,official,work=map(lambda x:Path(x).resolve(),sys.argv[1:])
sizes={'dev':24,'hold':48,'extra':24,'kernel':10,'reserve':36,'stress_low':6,'stress_mid':6,'stress_high':6}
used={int(x) for x in official.read_text().split()}
assert len(used)==3000
for f in (Path(__file__).parent/'excluded').glob("*.txt"):
    used.update(map(int,f.read_text().split()))
all_rows=[]
for mode,k in sizes.items():
    seeds=[int.from_bytes(hashlib.sha256(f'AHC045/boundary-move-resolve-20261216/rev1/{mode}/{i}'.encode()).digest()[:8],'little') for i in range(k)]
    assert not used.intersection(seeds) and len(set(seeds))==k
    used.update(seeds)
    d=work/mode;d.mkdir(parents=True,exist_ok=True)
    ss=d/'seeds.txt';ss.write_text(''.join(f'{s}\n' for s in seeds))
    fixed={'stress_low':(56,5,1600),'stress_mid':(160,8,2100),'stress_high':(350,10,1800)}
    opts=[]
    if mode in fixed:
        M,L,W=fixed[mode];opts=['--M',str(M),'--L',str(L),'--W',str(W)]
    p=subprocess.run([g,ss,'-v','-d',d/'in',*opts],check=True,capture_output=True,text=True,timeout=40)
    (d/'meta.csv').write_text(p.stdout)
    rows=list(csv.DictReader(p.stdout.splitlines()))
    assert [int(r['seed']) for r in rows]==seeds
    for r in rows:
        inp=(d/'in'/(r['file']+'.txt')).read_bytes()
        all_rows.append(dict(split=mode,**r,sha256=hashlib.sha256(inp).hexdigest()))
with (work/'cases.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,list(all_rows[0]),lineterminator='\n');w.writeheader();w.writerows(all_rows)
