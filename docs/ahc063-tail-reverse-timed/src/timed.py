import argparse,csv,hashlib,os,re,resource,subprocess,time
from pathlib import Path
from judge import replay
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--driver',type=Path,default=Path('bin/time_driver'))
p.add_argument('--vis',type=Path,default=Path('official/unpacked/tools/target/release/vis'))
a=p.parse_args()
assert os.sched_getaffinity(0)=={6}
a.out.mkdir(parents=True,exist_ok=False)
with (a.out/'score.tsv').open('w') as f:
 print('cohort\tcase\tseed\tN\tM\tC\tarm\tcost\tturn\terror\tmissing\tcuts\teaten\tlength\tseconds\tcpu_seconds\tsha256\tcomment',file=f,flush=True)
 idx=0
 for H in a.cohorts:
  for r in csv.DictReader((H/'meta.csv').open()):
   stem=f"{H.name}.{r['file']}"
   inp=(H/'in'/f"{r['file']}.txt").resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['input_sha256']
   arms=['old','shadow','long_neck']
   order=arms[idx%len(arms):]+arms[:idx%len(arms)]
   if idx%2:order.reverse()
   for arm in order:
    dest=(a.out/(stem+'.'+arm+'.out')).resolve()
    u=resource.getrusage(resource.RUSAGE_CHILDREN)
    start=time.perf_counter_ns()
    z=subprocess.run([a.driver,arm],input=data,capture_output=True,check=True,timeout=2.0)
    dt=(time.perf_counter_ns()-start)/1e9
    v=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=v.ru_utime-u.ru_utime+v.ru_stime-u.ru_stime
    dest.write_bytes(z.stdout);(a.out/(stem+'.'+arm+'.err')).write_bytes(z.stderr)
    chk=replay(data,z.stdout)
    vi=subprocess.run([a.vis.resolve(),inp,dest],cwd=a.out,capture_output=True,check=True,timeout=10)
    q=re.fullmatch(rb'Score = (\d+)\s*',vi.stdout)
    assert q and int(q[1])==chk['cost'] and int(re.search(rb'Cost = (\d+)',z.stderr)[1])==chk['cost']
    c=' | '.join(z.stderr.decode().splitlines())
    print(H.name,r['file'],r['seed'],r['N'],r['M'],r['C'],arm,*chk.values(),f'{dt:.9f}',f'{cpu:.9f}',
          hashlib.sha256(z.stdout).hexdigest(),c,sep='\t',file=f,flush=True)
   idx+=1
   print('case',idx,stem,flush=True)
