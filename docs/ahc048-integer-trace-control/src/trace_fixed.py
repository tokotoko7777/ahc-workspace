from pathlib import Path
import argparse,csv,hashlib,re,subprocess
from replay_bits import replay_bits
p=argparse.ArgumentParser()
p.add_argument('dst',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--bin',type=Path,default=Path('bin/trace_solver'))
p.add_argument('--vis',type=Path,default=Path('official/tools/target/release/vis'))
a=p.parse_args();a.dst.mkdir(parents=True,exist_ok=False)
with (a.dst/'score.tsv').open('w') as dest:
 print('cohort\tcase\tseed\tK\tT\tD\tarm\tfile_type\tcost\tpours\tops\tsha256\ttrace\tcandidate_digest',file=dest,flush=True)
 for H in a.cohorts:
  for r in csv.DictReader((H/'meta.csv').open()):
   case=r['file'];label=H.name+'.'+case
   inp=(H/'in'/(case+'.txt')).resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['sha256']
   outputs={};verified={};traces={}
   no_fraction=int(r['K'])<8 or int(r['T'])<16000
   for arm in ('old','shadow','residue'):
    prefix=a.dst/(label+'.'+arm)
    z=subprocess.run([a.bin,arm,'48',prefix],input=data,capture_output=True,check=True,timeout=12)
    Path(str(prefix)+'.out').write_bytes(z.stdout);Path(str(prefix)+'.err').write_bytes(z.stderr)
    tw=re.search(rb'TRACE048 ([^\n]*)',z.stderr)[1].split()
    t=dict(zip(tw[::2],tw[1::2]))
    assert t[b'fixed']==b'48' and t[b'warmed']==b'18'
    assert t[b'called']==t[b'completed']==b'66' and t[b'stop']==b'finite-policy-limit'
    if no_fraction:assert t[b'dose_ready']==b'0'
    traces[arm]=t;out={}
    for kind in ('integer','common','final'):
     suffix='.out' if kind=='final' else '.'+kind+'.out'
     q=(Path(str(prefix)+suffix)).resolve()
     b=q.read_bytes();out[kind]=b
     digest=hashlib.sha256(b).hexdigest()
     if digest not in verified:
      score=replay_bits(data,b)
      o=subprocess.run([a.vis.resolve(),inp,q],cwd=a.dst,capture_output=True,check=True,timeout=8)
      raw=re.fullmatch(rb'Score = (\d+)\s*',o.stdout)
      assert raw and score[0]==int(raw[1])
      verified[digest]=score[:3]
     print(H.name,case,r['seed'],r['K'],r['T'],r['D'],arm,kind,*verified[digest],digest,
           t[b'integer_hash'].decode(),t[b'candidate_hash'].decode(),sep='\t',file=dest,flush=True)
    if no_fraction:assert out['integer']==out['common']==out['final']
    if arm!='residue':assert out['common']==out['final']
    outputs[arm]=out
   assert outputs['old']['integer']==outputs['shadow']['integer']==outputs['residue']['integer']
   assert outputs['old']['common']==outputs['shadow']['common']==outputs['residue']['common']
   assert traces['old']==traces['shadow']==traces['residue']
   print('case',label,'no_fraction' if no_fraction else 'fraction_allowed',len(verified),flush=True)
