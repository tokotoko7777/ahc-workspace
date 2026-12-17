import argparse,csv,hashlib,math,re,resource,subprocess,time
from pathlib import Path
from tapes import Judge
p=argparse.ArgumentParser()
p.add_argument('output',type=Path)
p.add_argument('cohort',nargs='+',type=Path)
p.add_argument('--tester',type=Path,default=Path('../ahc030_support_active_20261216/tools/tools/target/release/tester'))
p.add_argument('--exe-prefix',default='bin/next-')
a=p.parse_args()
arms=['strong','skip','weighted-shadow','weighted']
a.output.mkdir(parents=True,exist_ok=False)
with (a.output/'score.tsv').open('w') as f:
 print('cohort\tcase\tseed\tN\tM\teps\tarm\tscore\tdrill\tsurvey\tsurvey_cost\twrong\twrong_cost\tops\twall\tcpu\taction_sha256\tattempts\tfit\ttimeouts\tshape_reject\tnext_eval\tchanged\tmitm_added\textra_us\tcert_calls\tcert_ignored\tcert_unknown\tcert_us',file=f,flush=True)
 i=0
 for root in a.cohort:
  for r in csv.DictReader((root/'meta.csv').open()):
   d=(root/'in'/f"{r['file']}.txt").read_bytes();assert hashlib.sha256(d).hexdigest()==r['input_sha256']
   choice=arms[i%4:]+arms[:i%4]
   if i&1:choice=choice[::-1]
   for arm in choice:
    exe=a.exe_prefix+arm
    beg=time.perf_counter_ns();cpu0=resource.getrusage(resource.RUSAGE_CHILDREN)
    z=subprocess.run([a.tester,exe],input=d,capture_output=True,check=True,timeout=3.5)
    wall=(time.perf_counter_ns()-beg)/1e9;cpu1=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=cpu1.ru_utime+cpu1.ru_stime-cpu0.ru_utime-cpu0.ru_stime
    stem=a.output/f"{root.name}.{r['file']}.{arm}"
    Path(str(stem)+'.out').write_bytes(z.stdout);Path(str(stem)+'.err').write_bytes(z.stderr)
    jj=Judge(d)
    wrong=0;surveys=0;survey_cost=0.;valid=[]
    for x in z.stdout.splitlines():
     x=x.strip();jj.play(x)
     if x and not x.startswith(b'#'):
      valid.append(x)
      if x.startswith(b'a ') and not jj.solved:wrong+=1
      if x.startswith(b'q ') and int(x.split()[1])>=2:
       surveys+=1;survey_cost+=1./math.sqrt(int(x.split()[1]))
    assert wall<3 and jj.solved and re.fullmatch(rb'Score = '+str(jj.score()).encode()+rb'\s*',z.stderr),(r,arm,wall,z.stderr,jj.score())
    assert abs(jj.spent-(len(jj.dig)+survey_cost+wrong))<1e-9
    met=re.findall(rb'^#DENSE ([\d ]+)$',z.stdout,re.M)
    diag=list(map(int,met[-1].split())) if met else [0]*8
    assert len(diag)==8
    proof=re.findall(rb'^#SKIPPROOF ([\d ]+)$',z.stdout,re.M)
    cert=list(map(int,proof[-1].split())) if proof else [0]*4
    assert len(cert)==4
    key=hashlib.sha256(b'\n'.join(valid)).hexdigest()
    print(root.name,r['file'],r['seed'],jj.n,jj.m,r['eps'],arm,jj.score(),len(jj.dig),surveys,f'{survey_cost:.9f}',wrong,wrong,jj.time,f'{wall:.9f}',f'{cpu:.9f}',key,*diag,*cert,sep='\t',file=f,flush=True)
   i+=1
   print('case',i,root.name,r['file'],flush=True)
