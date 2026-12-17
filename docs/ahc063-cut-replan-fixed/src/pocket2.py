from pathlib import Path
from judge import replay
import argparse,csv,hashlib,subprocess,re,time
P=argparse.ArgumentParser()
P.add_argument('base',type=Path);P.add_argument('out',type=Path);P.add_argument('cohorts',type=Path,nargs='+')
P.add_argument('--no-vis',action='store_true')
P.add_argument('--arms',nargs='+',default=['cut_strong','uncut_strong','novel_bridge'])
P.add_argument('--binary',default='bin/pocket2')
a=P.parse_args()
a.out.mkdir(exist_ok=False,parents=True)
vis=Path('official/unpacked/tools/target/release/vis').resolve()
arms=a.arms
with (a.out/'score.tsv').open('w') as h:
 print('cohort\tcase\tseed\tarm\told_cost\told_turn\told_error\told_missing\tcost\tturn\terror\tmissing\tcuts\teaten\tlength\tseconds\tsha256\tcomment',file=h,flush=True)
 i=0
 for H in a.cohorts:
  for r in csv.DictReader((H/'meta.csv').open()):
   case=r['file'];stem=f'{H.name}.{case}'
   inp=H/'in'/(case+'.txt');data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['input_sha256']
   base=a.base/(stem+'.old.out')
   old=replay(data,base.read_bytes())
   order=arms[i%3:]+arms[:i%3]
   if i%2:order.reverse()
   for arm in order:
    start=time.perf_counter()
    z=subprocess.run([a.binary,base,arm],input=data,capture_output=True,check=True,timeout=10)
    dt=time.perf_counter()-start
    o=(a.out/(stem+'.'+arm+'.out')).resolve()
    o.write_bytes(z.stdout);(a.out/(stem+'.'+arm+'.err')).write_bytes(z.stderr)
    chk=replay(data,z.stdout)
    assert chk['cost']<=old['cost']
    if not a.no_vis:
     y=subprocess.run([vis,inp.resolve(),o],cwd=a.out,capture_output=True,check=True)
     m=re.fullmatch(rb'Score = (\d+)\s*',y.stdout)
     assert m and int(m[1])==chk['cost']
    print(H.name,case,r['seed'],arm,*[old[k] for k in ('cost','turn','error','missing')],*chk.values(),f'{dt:.9f}',hashlib.sha256(z.stdout).hexdigest(),z.stderr.decode().strip(),sep='\t',file=h,flush=True)
   i+=1;print('case',i,stem,flush=True)
