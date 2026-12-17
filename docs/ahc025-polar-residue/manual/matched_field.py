"""Supplementary post-hoc diagnostic. Keep precisely the same 1,084 historical
opponents for both the winner and the new solver. Not a replacement for the
predeclared full added-entrant ranking; no solution parameters are changed.
"""
from pathlib import Path
from array import array
from decimal import Decimal,ROUND_HALF_UP
import csv,json,hashlib,sys,bisect
def js(f):return json.loads(Path(f).read_bytes())
def read(f):return list(csv.DictReader(f.open()))
s=js('formal/ranked/summary.json')
reg=js('formal/independent.json')
assert js('formal/paired.json')['rank']==reg
assert s['historical_entrants']==1085
name,goal=s['official_winner']
src=Path(sys.argv[1]);assert hashlib.sha256(src.read_bytes()).hexdigest()==s['public_hashes']['scores']
with src.open()as f:
 it=csv.reader(f);kind,k,_=next(it)
 assert kind=='rank_min' and int(k)==10**8
 people=[];scores=[]
 for n,*nums in it:
  if n==name:leader=array('i',map(int,nums));continue
  people.append(n);scores.append(array('i',map(int,nums)))
assert len(people)==len(set(people))==1084 and min(leader)>0
rows=[x for f in sorted(Path('formal/ranked').glob('cases-*.csv'))for x in read(f)]
assert len(rows)==5000
def points(b,t):return (10**8*(2170-2*b-t)+1085)//2170
def decimal(b,t):
 x=Decimal(10**8)*(Decimal(1085)-b-Decimal('.5')*t)/1085
 return int(x.to_integral_value(rounding=ROUND_HALF_UP))
totals={k:0 for k in ['original','incumbent','candidate']}
stats={k:dict(better=0,tied=0,worse=0)for k in ['incumbent','candidate']}
segments={k:[]for k in totals}
for row,w,col in zip(rows,leader,zip(*scores,strict=True),strict=True):
 a=sorted(x for x in col if x>=0)
 assert w==int(row['eijirou_absolute'])
 for role in totals:
  x=w if role=='original'else int(row[role+'_score'])
  lo=bisect.bisect_left(a,x);ties=bisect.bisect_right(a,x)-lo
  if role!='original':
   stats[role]['better' if x<w else 'tied' if x==w else 'worse']+=1
   assert lo+int(w<x)==int(row[role+'_better'])and ties+int(w==x)==int(row[role+'_ties'])
  v=points(lo,ties);assert v==decimal(lo,ties)
  if role=='original':assert v==int(row['archived_points'])
  totals[role]+=v;segments[role].append(v)
assert totals['original']==goal==492832027444
gains=[a-b for a,b in zip(segments['candidate'],segments['original'])]
data=dict(kind='post-hoc fixed 1084 opponents plus one',opponents=1084,denominator=1085,
      cases=5000,reference=name,totals=totals,win_tie_loss=stats,
      candidate_minus_original=totals['candidate']-goal,minus_largest_gain=sum(gains)-max(gains),
      matrix_sha256=s['public_hashes']['scores'])
out=Path('manual/matched-field.json')
if out.exists():assert js(out)==data
else:out.write_text(json.dumps(data,indent=2)+'\n')
print(json.dumps(data,indent=2))
