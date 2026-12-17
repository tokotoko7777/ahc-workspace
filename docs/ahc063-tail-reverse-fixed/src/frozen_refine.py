import argparse,csv,hashlib,re,subprocess,time
from pathlib import Path
from judge import replay
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('baseline',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--driver',type=Path,default=Path('bin/driver2'))
p.add_argument('--vis',type=Path,default=Path('official/unpacked/tools/target/release/vis'))
p.add_argument('--budget',type=int,default=48000)
p.add_argument('--arms',nargs='+',default=['again','stable','neck','both','look','late'])
a=p.parse_args()
a.out.mkdir(parents=True,exist_ok=False)
with (a.out/'score.tsv').open('w') as f:
 print('cohort\tcase\tseed\tN\tM\tC\tarm\tbase_cost\tcost\tturn\terror\tmissing\tcuts\teaten\tlength\tseconds\tsha256\tcomment',file=f,flush=True)
 idx=0
 for H in a.cohorts:
  for r in csv.DictReader((H/'meta.csv').open()):
   stem=f"{H.name}.{r['file']}"
   inp=(H/'in'/f"{r['file']}.txt").resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['input_sha256']
   base=a.baseline/(stem+'.base.out');ascore=replay(data,base.read_bytes())
   order=a.arms[idx%len(a.arms):]+a.arms[:idx%len(a.arms)]
   if idx%2:order.reverse()
   for arm in order:
    dest=(a.out/(stem+'.'+arm+'.out')).resolve()
    start=time.perf_counter_ns()
    z=subprocess.run([a.driver,base,arm,str(a.budget),'30'],input=data,capture_output=True,check=True,timeout=12)
    dt=(time.perf_counter_ns()-start)/1e9
    dest.write_bytes(z.stdout);(a.out/(stem+'.'+arm+'.err')).write_bytes(z.stderr)
    chk=replay(data,z.stdout)
    vi=subprocess.run([a.vis.resolve(),inp,dest],cwd=a.out,capture_output=True,check=True,timeout=10)
    q=re.fullmatch(rb'Score = (\d+)\s*',vi.stdout)
    assert q and int(q[1])==chk['cost'] and chk['cost']<=ascore['cost']
    if arm=='again':
      assert (a.baseline/(stem+'.reverse.out')).read_bytes()==z.stdout
    c=' | '.join(z.stderr.decode().splitlines())
    print(H.name,r['file'],r['seed'],r['N'],r['M'],r['C'],arm,ascore['cost'],*chk.values(),f'{dt:.9f}',
          hashlib.sha256(z.stdout).hexdigest(),c,sep='\t',file=f,flush=True)
   idx+=1
   print('case',idx,stem,flush=True)
