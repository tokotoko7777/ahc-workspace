#!/usr/bin/env python3
"""Case paired, alternating order, independent and official scores."""
import argparse,csv,re,statistics,subprocess,time,tempfile
from pathlib import Path
from benchmark import replay,sha
a=argparse.ArgumentParser()
for fld in ('vis','cases','meta','out'):a.add_argument(fld,type=Path)
a.add_argument('arms',nargs='+')
a.add_argument('--start',type=int,default=0);a.add_argument('--stop',type=int,default=12000)
a.add_argument('--resume',action='store_true')
r=a.parse_args();vis=r.vis.resolve()
completed=set()
if r.resume and r.out.exists():
    with r.out.open() as z:
        for old in csv.DictReader(z):
            assert (old['case'],old['arm']) not in completed
            completed.add((old['case'],old['arm']))
solvers={l:[str(Path(ops.split(',')[0]).resolve()),*ops.split(',')[1:]] for l,ops in (x.split('=',1) for x in r.arms)}
with r.out.open('a' if completed else 'w') as f,tempfile.TemporaryDirectory() as tmp:
 d=Path(tmp);out=d/"answer.txt"
 fields="case seed N M C arm cost bites moves perfect length errors missing ms input_sha output_sha warm rollbacks crossed force_correct replay_probes replay_kept rollback_kept passes sync_steps sync_skipped sync_hits sync_board open_trials open_joins open_wins".split()
 wr=csv.DictWriter(f,fieldnames=fields,lineterminator="\n")
 if not completed:wr.writeheader()
 meta=list(csv.DictReader(r.meta.open()))
 for j in range(r.start,min(r.stop,len(meta))):
  row=meta[j];case=(r.cases/(row["file"]+".txt")).resolve();data=case.read_bytes()
  assert tuple(map(int,data.splitlines()[0].split()))==tuple(int(row[k]) for k in ('N','M','C'))
  keys=list(solvers);keys=keys[j%len(keys):]+keys[:j%len(keys)]
  vals={}
  for k in keys:
   if (row['file'],k) in completed:continue
   t=time.monotonic()
   p=subprocess.run(solvers[k],input=data,capture_output=True,cwd=d,check=True,timeout=1.98)
   ms=1000*(time.monotonic()-t);assert ms<1960,(case,k,ms)
   q=replay(data,p.stdout);q.pop('score')
   assert int(re.search(rb'^Cost = (\d+)$',p.stderr,re.M)[1])==q['cost']
   out.write_bytes(p.stdout)
   z=subprocess.run([vis,case,out],cwd=d,capture_output=True,check=True,timeout=5)
   assert z.stdout.strip()==f"Score = {q['cost']}".encode(),(case,z.stdout,z.stderr)
   tag=re.search(rb'^retro (.+)$',p.stderr,re.M)
   detail=dict(zip(fields[-15:-7],map(int,tag[1].split()))) if tag else {}
   extra=re.search(rb"^new_work (.+)$",p.stderr,re.M)
   if extra: detail.update(zip(fields[-7:],map(int,extra[1].split())))
   wr.writerow(dict(case=row['file'],seed=row['seed'],N=row['N'],M=row['M'],C=row['C'],arm=k,**q,ms=f"{ms:.3f}",input_sha=sha(case),output_sha=sha(out),**detail))
   f.flush();vals[k]=q['cost']
  if j%8==0:print(j,vals,flush=True)

