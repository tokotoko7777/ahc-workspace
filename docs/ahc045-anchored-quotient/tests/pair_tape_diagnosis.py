#!/usr/bin/env python3
"""Post-run only: separate the real matching count, same-tape shadow, and earlier nondeterminism."""
import argparse,csv,gzip,hashlib
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('study',choices=['d2','d3'])
p.add_argument('--out',type=Path,required=True)
a=p.parse_args()
r=Path(__file__).resolve().parent.parent
k0,k1=('mix','mix_shadow') if a.study=='d2' else ('deferred','deferred_control')
buf=[]
def qraw(path):
 q=[]
 for z in gzip.decompress(path.read_bytes()).splitlines():
  if z==b'!':return q
  assert z.startswith(b'? ');q.append(frozenset(z.split()[2:]))
 raise ValueError('no terminal marker')
for b in sorted((r/'results').glob(a.study+'-*.csv')):
 rows={}
 for x in csv.DictReader(b.open()):rows[x['file'],x['arm']]=x
 for file,k in sorted(rows):
  if k!=k0 or (file,k1) not in rows:continue
  v=rows[file,k];c=rows[file,k1];s=rows[file,'incumbent']
  raw=r/'raw'/b.stem
  log=gzip.decompress((raw/f'{file}-{k}.log.gz').read_bytes())
  ans=[int(x.split()[1]) for x in log.splitlines() if x.startswith(b'ANCHORACTIVE ')]
  debts=[int(x.split()[1]) for x in log.splitlines() if x.startswith(b'ANCHORDEBT ')]
  planned=[int(x.split()[1]) for x in log.splitlines() if x.startswith(b'ANCHORPLAN ')]
  A=qraw(raw/f'{file}-{k}.out.gz');B=qraw(raw/f'{file}-{k1}.out.gz')
  assert len(A)==int(v['queries']) and len(B)==int(c['queries'])
  common=0
  for x,y in zip(A,B):
    if x!=y:break
    common+=1
  phase=ans[0]-1 if ans else debts[0] if debts else planned[0] if planned else int(v['queries'])
  phase_exact=phase<=len(B) and A[:phase]==B[:phase]
  h=dict(study=b.stem,file=file,seed=v['seed'],m=v['m'],l=v['l'],active_q=v.get('fill_mixed',v['active_probes']),
         same_count=len(A)==len(B),count_a=len(A),count_control=len(B),question_prefix=common,
         choice_after=phase,prechoice_equal=phase_exact,
         same_question_sets=A==B,same_tape_shadow=v['anchor_shadow'],
         strict_local_gain=v['anchor_gain'],num_changed=v['anchor_members'],
         active_cost=v['score'],ordinary_cost=c['score'],incumbent_cost=s['score'])
  if 'fill_original_gain' in v:
    h.update(active_backfill=v['fill_original_gain'],ordinary_backfill=c['fill_original_gain'],
             actual_deferred=v['deferred_slots'],control_deferred=c['deferred_slots'],
             all_changes_shadow=v['deferred_full_shadow'],control_all_changes_shadow=c['deferred_full_shadow'])
  buf.append(h)
with a.out.open('w') as f:
 w=csv.DictWriter(f,fieldnames=list(buf[0]));w.writeheader();w.writerows(buf)
print(len(buf), 'matched cases', sum(t['same_count'] for t in buf), 'same actual Q',
      sum(t['prechoice_equal'] for t in buf if int(t['active_q'])>0), 'active cases with same prior question sets')
