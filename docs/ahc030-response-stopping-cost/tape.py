#!/usr/bin/env python3
"""Offline checker. Hidden positions are used only here, not by the policy."""
import argparse
from pathlib import Path
from collections import Counter,defaultdict
from benchmark import Judge
ap=argparse.ArgumentParser()
ap.add_argument('dirs',nargs='+',type=Path)
ap.add_argument('--inputs',default=Path('dev'),type=Path)
ap.add_argument('--published',action='store_true')
args=ap.parse_args()
all_data=Counter()
for p in args.dirs:
 cohort=p.name.removeprefix('tape-')
 cases=Counter()
 for_path=p if args.published else p/'raw'
 for f in sorted(for_path.glob('*.out')):
  home=args.inputs/cohort
  if not args.published:home=home/'in'
  j=Judge((home/f"{f.name.split('.')[0]}.txt").read_bytes())
  q=defaultdict(list);known_expected=[]
  actual={}
  for line in f.read_bytes().splitlines():
   if line.startswith(b'#JOINSTOP '):
    a=list(map(int,line.split()[1:]));assert a[0]==j.step
    known_expected.append(a[3:7])
   if line.startswith(b'#JT '):
    l=line.split();op,point,deg=map(int,l[1:4]);assert op==j.step and len(l[4:])==deg+1
    y=j.hidden[point];ans=l[4+y];assert ans!=b'-',(f,op,point,y,l[4:])
    if ans not in (b'R',b'F'):
     assert len(ans)==400 and {i for i,b in enumerate(reversed(ans))if b==49}==j.truth
     ans=b'E'
    q[op].append((point,ans.decode()))
   now=j.step;r=j.operate(line)
   if r is not None:
    z=line.split();typ='answer' if z[0]==b'a' else 'dig' if z[1]==b'1' else 'survey'
    xy=int(z[2])*j.n+int(z[3])
    actual[now]=(typ,xy,r)
  assert j.solved
  if q:cases['cases with change offers']+=1
  for op,items in q.items():
   (old,first),(alt,second)=items
   assert actual[op][:2]==('dig',old) and old!=alt
   cases['eligible alternative']+=1
   cases[f'old={first},alt={second}']+=1
   if first=='R':
    cases['old_ready']+=1
    cases['old_ready_next_survey']+=actual[op+1][0]=='survey'
    cases['old_ready_next_answer_correct']+=actual[op+1][0]=='answer' and actual[op+1][2]==1
   if first=='E':
    cases['old_proof']+=1
    cases['old_proof_next_answer_correct']+=actual[op+1][0]=='answer' and actual[op+1][2]==1
  assert len(known_expected)==len(q)
  for a in known_expected:
   for k,v in zip(['expected_old_E_micro','expected_alt_E_micro','expected_old_R_micro','expected_alt_R_micro'],a):
    cases[k]+=v
 print(cohort,dict(sorted(cases.items())))
 all_data.update(cases)
print('TOTAL',dict(sorted(all_data.items())))
