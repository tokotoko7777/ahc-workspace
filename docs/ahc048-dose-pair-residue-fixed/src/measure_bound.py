from pathlib import Path
import argparse,csv,hashlib,re,subprocess,time
from replay import replay
from replay_bits import replay_bits
p=argparse.ArgumentParser()
p.add_argument('dst',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--bin',type=Path,default=Path('bin/residue_bound'))
p.add_argument('--vis',type=Path,default=Path('official/tools/target/release/vis'))
a=p.parse_args();a.dst.mkdir(parents=True,exist_ok=False)
with (a.dst/'score.tsv').open('w') as f:
 print('cohort\tcase\tseed\tK\tT\tD\tarm\tcost\tpours\tops\tactive\tmixed\terror\tq\tsha256',file=f,flush=True)
 for D in a.cohorts:
  for idx,r in enumerate(csv.DictReader((D/'meta.csv').open())):
   case=r['file'];label=D.name+'.'+case;prefix=a.dst/label
   inp=(D/'in'/(case+'.txt')).resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['sha256']
   z=subprocess.run([a.bin,prefix],input=data,capture_output=True,check=True,timeout=18)
   Path(str(prefix)+'.log').write_bytes(z.stdout)
   lines=z.stdout.decode().splitlines()
   if lines==['no_fraction']:
    print('no_fraction',label,flush=True);continue
   qline=next(line for line in lines if line.startswith('q '));dp_q=int(qline.split()[1])
   outcomes=[line.split() for line in lines if line.startswith('result ')]
   assert len(outcomes)==3
   for _,arm,expected,pours,ops,active,mixed,err in outcomes:
    out=(Path(str(prefix)+'.'+arm+'.out')).resolve(); b=out.read_bytes()
    independent=replay_bits(data,b)
    if idx==0:
     duplicate=replay(data,b)
     assert independent[0]==duplicate[0],(D,case,arm,independent,duplicate)
    v=subprocess.run([a.vis.resolve(),inp,out],cwd=a.dst,capture_output=True,check=True,timeout=8)
    q=re.fullmatch(rb'Score = (\d+)\s*',v.stdout)
    assert q and independent[0]==int(q[1])==int(expected),(D,case,arm,independent,q,expected,v.stdout)
    assert int(ops)<=int(r['T']) and independent[1]==int(pours) and independent[2]==int(ops)
    print(D.name,case,r['seed'],r['K'],r['T'],r['D'],arm,expected,pours,ops,active,mixed,err,dp_q,hashlib.sha256(b).hexdigest(),sep='\t',file=f,flush=True)
   print('case',label,dp_q,flush=True)
