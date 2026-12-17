import argparse,csv,hashlib,re,subprocess,time
from pathlib import Path
from independent import replay
p=argparse.ArgumentParser()
p.add_argument('dst',type=Path);p.add_argument('baseline',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--bin',type=Path,default=Path('bin/adaptive'))
p.add_argument('--vis',type=Path,default=Path('official/tools/target/release/vis'))
a=p.parse_args()
a.dst.mkdir(parents=True,exist_ok=False)
with (a.dst/'score.tsv').open('w') as f:
 print('cohort\tcase\tseed\tN\tM\tK\tarm\tcost\treach\tsource\tsha256',file=f,flush=True)
 for D in a.cohorts:
  for r in csv.DictReader((D/'meta.csv').open()):
   case=r['file'];label=D.name+'.'+case;prefix=a.dst/label
   inp=(D/'in'/(case+'.txt')).resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['sha256']
   base=a.baseline/(label+'.warm.out')
   z=subprocess.run([a.bin,base,prefix],input=data,capture_output=True,check=True,timeout=15)
   prefix.with_suffix('.'+case+'.log').write_bytes(z.stdout)
   outcomes=[line.split() for line in z.stdout.decode().splitlines() if line.startswith('result ')]
   assert len(outcomes)==4
   for _,arm,expected,source in outcomes:
    out=(Path(str(prefix)+'.'+arm+'.out')).resolve(); b=out.read_bytes()
    actual,reaches=replay(data.splitlines(),b)
    if arm=='warm':assert base.read_bytes()==b
    v=subprocess.run([a.vis.resolve(),inp,out],cwd=a.dst,capture_output=True,check=True,timeout=5)
    q=re.fullmatch(rb'Score = (\d+)\s*',v.stdout)
    assert q and actual==int(q[1])==int(expected),(D,case,arm,actual,q,expected,v.stdout)
    print(D.name,case,r['seed'],r['N'],r['M'],r['K'],arm,actual,reaches,source,hashlib.sha256(b).hexdigest(),sep='\t',file=f,flush=True)
   print('case',D.name,case,flush=True)
