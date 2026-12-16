#!/usr/bin/env python3
"""Run the exact frozen speed candidate only; compare to the verified prior official score ledger."""
import argparse,csv,hashlib,json,multiprocessing,os,re
from concurrent.futures import ProcessPoolExecutor,as_completed
from pathlib import Path
from bench import official,replay
p=argparse.ArgumentParser()
for k in ('tools','inputs','meta','baseline','candidate','prior','out','frozen_holdout'):p.add_argument(k,type=Path)
p.add_argument('--cores',nargs='+',type=int,default=[3,4,5,6,7])
p.add_argument('--start',type=int,default=0);p.add_argument('--end',type=int,default=5000)
a=p.parse_args()
h=lambda b:hashlib.sha256(b).hexdigest()
def sha(p):return h(p.read_bytes())
def catsha(d): 
 x=hashlib.sha256()
 for f in sorted(d.glob('cases-*.csv')):x.update(f.read_bytes())
 return x.hexdigest()
source_sha="04700d76a901b392fb29d2d5f01a58d388975c67614b3fbceb315ca1adfaf412"
binary_sha="e87d6b70c6ba5d6f8e23efeb9204ed3506dda0f8022dde173afd623cd222f509"
assert sha(a.candidate)==binary_sha
assert sha(a.baseline)=='4ee20356deee36eba56fde4d3a8709aed31b3c9e648ce474d217996ba07f2c79'
prior_good={}
for f in sorted(a.prior.glob('cases-*.csv')):
 for v in csv.DictReader(f.open()):
  assert v['file'] not in prior_good;prior_good[v['file']]=v
assert len(prior_good)==5000
prior_summary=json.loads((a.prior/'summary.json').read_text())
assert prior_summary['arms']['candidate']['own_added']==484175230450
assert prior_summary['arms']['candidate']['winner_added']==492733839949
assert prior_summary['arms']['candidate']['added_rank']==10
assert len(set(a.cores))==len(a.cores)
a.out.mkdir(exist_ok=True,parents=True)
freeze=a.out/'frozen-evidence.json'
proof=dict(research='pure-witness-filter',src=source_sha,binary=binary_sha,holdout_digest=sha(a.frozen_holdout),
           verified_prior_ledger=catsha(a.prior),exact_original_manifest=sha(a.meta),count=5000,
           scope='3N<=Q<10N and 3<=D<=7')
if freeze.exists():assert json.loads(freeze.read_text())==proof
else:freeze.write_text(json.dumps(proof,indent=2)+'\n')
proof_sha=sha(freeze)
records=list(csv.DictReader(a.meta.open()))
assert len(records)==5000
assert [r['file'] for r in records]==[f'{i:04d}' for i in range(5000)]
assert a.start%250==a.end%250==0
def bind():
 idx=multiprocessing.current_process()._identity[-1]-1
 os.sched_setaffinity(0,{a.cores[idx%len(a.cores)]})
def test(i):
 S=records[i:i+250]
 csvp=a.out/f'full-{i:04d}.csv';tag=a.out/f'full-{i:04d}.json'
 if csvp.exists() and tag.exists():
  r=json.loads(tag.read_text());assert sha(csvp)==r['sha256'] and r['evidence']==proof_sha
  rr=list(csv.DictReader(csvp.open()));assert len(rr)==500
  return [i,r['peak'],r['changed'],r['outside_differences'],True]
 temp=csvp.with_suffix('.tmp')
 peak=0.;changed=0;outside=[]
 with temp.open('w') as f:
  z=['file','seed','N','D','Q','input_sha256']
  writer=csv.DictWriter(f,fieldnames=z+['arm','score','seconds','output_sha256'],lineterminator='\n')
  writer.writeheader()
  for v in S:
   k=v['file'];meta={q:v[q] for q in z};p=(a.inputs/(k+'.txt'))
   data=p.read_bytes();assert h(data)==v['input_sha256']==prior_good[k]['input_sha256']
   assert byte_parser(data)==tuple(int(v[k]) for k in ('N','D','Q'))
   N,D,Q=byte_parser(data);scope=3*N<=Q<10*N and 3<=D<=7
   o=prior_good[k]
   assert o['candidate_output_sha256']==v['previous_dialogue_sha256'] and o['candidate_score']==v['previous_score']
   stdout,err,elapsed=official(a.tools.resolve(),a.candidate.resolve(),data)
   score=replay(data,stdout)['absolute']
   exact=re.fullmatch(rb'Score = (\d+)\s*',err);assert exact and int(exact[1])==score
   hx=h(stdout);peak=max(peak,elapsed)
   different=hx!=o['candidate_output_sha256'];changed+=different
   if not scope and different:outside.append(k)
   writer.writerow(dict(meta,arm='incumbent',score=o['candidate_score'],seconds=o['candidate_seconds'],output_sha256=o['candidate_output_sha256']))
   writer.writerow(dict(meta,arm='candidate',score=score,seconds=f'{elapsed:.7f}',output_sha256=hx))
 temp.rename(csvp)
 tag.write_text(json.dumps(dict(evidence=proof_sha,sha256=sha(csvp),peak=peak,changed=changed,outside_differences=outside,count=len(S)))+'\n')
 return [i,peak,changed,outside,False]
def byte_parser(data):return tuple(map(int,data.splitlines()[0].split()))
with ProcessPoolExecutor(max_workers=len(a.cores),initializer=bind) as pool:
 fs=[pool.submit(test,i) for i in range(a.start,a.end,250)]
 for f in as_completed(fs):print(*f.result(),flush=True)
