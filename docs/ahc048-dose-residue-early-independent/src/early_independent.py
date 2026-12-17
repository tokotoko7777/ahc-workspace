import argparse,csv,hashlib,os,re,resource,subprocess,time
from pathlib import Path
from replay_bits import replay_bits
p=argparse.ArgumentParser()
p.add_argument('dst',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--bin',type=Path,default=Path('bin/early_solver'))
p.add_argument('--vis',type=Path,default=Path('official/tools/target/release/vis'))
a=p.parse_args();a.dst.mkdir(parents=True,exist_ok=False)
assert os.sched_getaffinity(0)=={6}
with (a.dst/'score.tsv').open('w') as f:
 print('cohort\tcase\tseed\tK\tT\tD\tarm\trep\tcost\tpours\tops\terror\tcommon\tinteger\twall\tcpu\tsha256\tcommon_sha\tinteger_sha\tcomment',file=f,flush=True)
 index=0
 for D in a.cohorts:
  for r in csv.DictReader((D/'meta.csv').open()):
   case=r['file'];label=D.name+'.'+case
   inp=(D/'in'/(case+'.txt')).resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['sha256']
   arms=['old','shadow','early']
   first=arms[index%3:]+arms[:index%3]
   if index%2:first.reverse()
   order=[(x,0) for x in first]
   if D.name.startswith('indep-early-short'):
    r2=['old','early'] if index%2 else ['early','old']
    order+= [(x,1) for x in r2]+[(x,2) for x in reversed(r2)]
   cache={}
   for arm,rep in order:
    pref=a.dst/(label+'.'+arm+f'.r{rep}')
    r0=resource.getrusage(resource.RUSAGE_CHILDREN)
    start=time.perf_counter_ns()
    z=subprocess.run([a.bin,arm,'0',pref],input=data,capture_output=True,check=True,timeout=2.95)
    wall=(time.perf_counter_ns()-start)/1e9
    r1=resource.getrusage(resource.RUSAGE_CHILDREN);cpu=r1.ru_utime-r0.ru_utime+r1.ru_stime-r0.ru_stime
    out=Path(str(pref)+'.out').resolve();out.write_bytes(z.stdout)
    Path(str(pref)+'.err').write_bytes(z.stderr)
    listed={}
    for name,q in [('actual',out),('common',Path(str(pref)+'.common.out').resolve()),('integer',Path(str(pref)+'.integer.out').resolve())]:
     b=q.read_bytes();h=hashlib.sha256(b).hexdigest()
     if h not in cache:
      independent=replay_bits(data,b)
      v=subprocess.run([a.vis.resolve(),inp,q],cwd=a.dst,capture_output=True,check=True,timeout=8)
      match=re.fullmatch(rb'Score = (\d+)\s*',v.stdout)
      assert match and independent[0]==int(match[1]),(D,case,arm,independent,match,v.stdout)
      cache[h]=independent
     listed[name]=(cache[h],h)
    actual,h=listed['actual']; common,h2=listed['common']; integer,h3=listed['integer']
    expected=int(re.search(rb' actual (\d+) use_fraction',z.stderr)[1])
    expected_common=int(re.search(rb' common (\d+) common_pours',z.stderr)[1])
    expected_integer=int(re.search(rb' incumbent (\d+) finalist_events',z.stderr)[1])
    assert expected==actual[0] and expected_common==common[0] and expected_integer==integer[0]
    assert actual[0]<=common[0]<=integer[0]
    if arm in ('old','shadow'):assert h==h2
    if re.search(rb' dose_ready 0 ',z.stderr):
     assert h==h2==h3
     assert re.search(rb' pairs 0 saved 0 selected 0 ',z.stderr) and re.search(rb' spent_us 0 ',z.stderr)
    print(D.name,case,r['seed'],r['K'],r['T'],r['D'],arm,rep,*actual[:3],actual[-1],common[0],integer[0],
          f'{wall:.9f}',f'{cpu:.9f}',h,h2,h3,' | '.join(z.stderr.decode().splitlines()),sep='\t',file=f,flush=True)
   index+=1
   print('case',index,label,'validated outputs',len(cache),flush=True)
