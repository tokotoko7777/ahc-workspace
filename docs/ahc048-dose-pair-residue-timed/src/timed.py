from pathlib import Path
import argparse,csv,hashlib,os,re,resource,subprocess,time
from replay_bits import replay_bits
p=argparse.ArgumentParser()
p.add_argument('dst',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--bin',type=Path,default=Path('bin/timed_solver'))
p.add_argument('--vis',type=Path,default=Path('official/tools/target/release/vis'))
a=p.parse_args();a.dst.mkdir(parents=True,exist_ok=False)
assert os.sched_getaffinity(0)=={6}
with (a.dst/'score.tsv').open('w') as f:
 print('cohort\tcase\tseed\tK\tT\tD\tarm\tcost\tpours\tops\terror\twall\tcpu\tsha256\tcomment',file=f,flush=True)
 index=0
 for D in a.cohorts:
  for r in csv.DictReader((D/'meta.csv').open()):
   case=r['file'];label=D.name+'.'+case
   inp=(D/'in'/(case+'.txt')).resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['sha256']
   arms=['old','shadow','residue']
   order=arms[index%3:]+arms[:index%3]
   if index%2:order.reverse()
   for arm in order:
    r0=resource.getrusage(resource.RUSAGE_CHILDREN)
    start=time.perf_counter_ns();z=subprocess.run([a.bin,arm],input=data,capture_output=True,check=True,timeout=2.93)
    wall=(time.perf_counter_ns()-start)/1e9
    r1=resource.getrusage(resource.RUSAGE_CHILDREN);cpu=r1.ru_utime-r0.ru_utime+r1.ru_stime-r0.ru_stime
    out=(a.dst/(label+'.'+arm+'.out')).resolve(); b=z.stdout
    out.write_bytes(b);(a.dst/(label+'.'+arm+'.err')).write_bytes(z.stderr)
    independent=replay_bits(data,b)
    v=subprocess.run([a.vis.resolve(),inp,out],cwd=a.dst,capture_output=True,check=True,timeout=8)
    q=re.fullmatch(rb'Score = (\d+)\s*',v.stdout)
    check=re.search(rb' actual (\d+) use_fraction',z.stderr)
    assert q and check and independent[0]==int(q[1])==int(check[1]),(D,case,arm,independent,q,check,v.stdout)
    print(D.name,case,r['seed'],r['K'],r['T'],r['D'],arm,*independent[:3],independent[-1],f'{wall:.9f}',f'{cpu:.9f}',hashlib.sha256(b).hexdigest(),
          ' | '.join(z.stderr.decode().splitlines()),sep='\t',file=f,flush=True)
   index+=1
   print('case',index,label,flush=True)
