import argparse,csv,hashlib,re,subprocess,time
from pathlib import Path
from judge import replay
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--stock',type=Path,default=Path('bin/stock'))
p.add_argument('--driver',type=Path,default=Path('bin/driver'))
p.add_argument('--vis',type=Path,default=Path('official/unpacked/tools/target/release/vis'))
p.add_argument('--budget',type=int,default=48000)
p.add_argument('--tries',type=int,default=30)
p.add_argument('--arm',nargs='+',default=['reverse','forward','shadow'])
p.add_argument('--ms',type=int,default=140)
a=p.parse_args()
a.out.mkdir(parents=True,exist_ok=False)
with (a.out/'score.tsv').open('w') as f:
 print('cohort\tcase\tseed\tN\tM\tC\tarm\tcost\tturn\terror\tmissing\tcuts\teaten\tlength\tseconds\tsha256\tcomment',file=f,flush=True)
 turn=0
 for H in a.cohorts:
  for r in csv.DictReader((H/'meta.csv').open()):
   stem=f"{H.name}.{r['file']}"
   inp=(H/'in'/f"{r['file']}.txt").resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['input_sha256']
   for arm in ['base',*(a.arm[turn%len(a.arm):]+a.arm[:turn%len(a.arm)])] if turn%2==0 else ['base',*(a.arm[turn%len(a.arm):]+a.arm[:turn%len(a.arm)])[::-1]]:
    dest=(a.out/(stem+'.'+arm+'.out')).resolve()
    if arm=='base':cmd=[a.stock,'14',str(a.ms),'40',str(a.ms//2)]
    else:cmd=[a.driver,a.out/(stem+'.base.out'),arm,str(a.budget),str(a.tries)]
    t=time.perf_counter_ns()
    z=subprocess.run(cmd,input=data,capture_output=True,check=True,timeout=10)
    dt=(time.perf_counter_ns()-t)/1e9
    dest.write_bytes(z.stdout);(a.out/(stem+'.'+arm+'.err')).write_bytes(z.stderr)
    chk=replay(data,z.stdout)
    vi=subprocess.run([a.vis.resolve(),inp,dest],cwd=a.out,capture_output=True,check=True,timeout=10)
    q=re.fullmatch(rb'Score = (\d+)\s*',vi.stdout)
    assert q and int(q[1])==chk['cost'],(stem,arm,vi.stdout[:200],chk)
    if arm=='base':baseline=chk['cost'];base=z.stdout
    else:
     assert chk['cost']<=baseline
     if arm=='shadow':assert z.stdout==base
    c=' | '.join(z.stderr.decode().splitlines())
    print(H.name,r['file'],r['seed'],r['N'],r['M'],r['C'],arm,*chk.values(),f'{dt:.9f}',
          hashlib.sha256(z.stdout).hexdigest(),c,sep='\t',file=f,flush=True)
   turn+=1
   print('case',turn,stem,flush=True)
