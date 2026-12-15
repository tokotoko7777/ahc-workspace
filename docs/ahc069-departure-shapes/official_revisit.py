#!/usr/bin/env python3
import argparse,csv,hashlib,json,statistics
from pathlib import Path
from decimal import Decimal
N=2000;K=10**9;P=1128
TOP=('asi1024',1981252894878)
HASHES={
 'seeds':'f63752a346a388e810574d22c9ee271f4f77d0b5f9e353084f2c335417c96482',
 'metadata':'53a2f72e96d7b9b40f3968797422cb4c7ce849a3a7eaeeae720a2fc5e0ee0fa5',
 'historical':'786a2204ffee292478e225dfed315024266eaa27b648287047a2955417cc25c9',
 'ranks':'7a9300335d1f27b3d2af0e4613b8c5b24df8874b1e272654fdd2a828e5429a1b'}
def points(a,b):return (2*K*a+b)//(2*b) if b else 0
def other(a,b):
 if not b:return 0
 q,r=divmod(K*a,b)
 return q+int(2*r>=b)
def total(v,m):return sum(points(a,b) for a,b in zip(v,m,strict=True))
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def compare(a,b):
 return [sum(x>y for x,y in zip(a,b)),sum(x==y for x,y in zip(a,b)),sum(x<y for x,y in zip(a,b))]
def main():
 p=argparse.ArgumentParser()
 for k in ('official','cases','prior','runs','out'):p.add_argument(k,type=Path)
 a=p.parse_args()
 for k,h in HASHES.items():assert sha(a.official/k)==h,k
 meta=list(csv.DictReader((a.official/'metadata').open()))
 seeds=(a.official/'seeds').read_text().splitlines()
 assert len(meta)==len(seeds)==len(set(seeds))==N
 assert [v['seed'] for v in meta]==seeds
 assert [v['file'] for v in meta]==[f'{i:04d}' for i in range(N)]
 ref=[]
 for f in sorted(a.prior.glob('official_*.csv')):ref.extend(csv.DictReader(f.open()))
 assert len(ref)==N
 r={}
 for f in sorted(a.runs.glob('full-*.csv')):
  for z in csv.DictReader(f.open()):
   key=z['arm'],int(z['file']);assert key not in r
   r[key]=z
 assert len(r)==N*3 and {k for k,_ in r}=={'candidate','control','forecast2'}
 cc=hashlib.sha256()
 for i,m in enumerate(meta):
  q=a.cases/(m['file']+'.txt')
  raw=q.read_bytes()
  cc.update(raw)
  hh=hashlib.sha256(raw).hexdigest()
  n,z,x=raw.splitlines()[0].decode().split()
  assert n=='50' and z=='1000' and Decimal(x)==Decimal(m['R'])
  np=sum(k.count(b'#') for k in raw.splitlines()[1:51])
  assert np==int(m['num_cluster'])+int(m['num_pond'])
  assert hh==ref[i]['input_sha'] and ref[i]['seed']==m['seed'] and ref[i]['file']==m['file']
  for k in ('candidate','control','forecast2'):
   v=r[k,i]
   assert len(v['protocol'])==64 and v['file']==m['file'] and v['seed']==m['seed'] and v['input_sha']==hh
   assert decimal_equals(v['R'],x) and int(v['ponds'])==np
   assert int(v['internal_diff'])==int(v['timeout_turns'])==0 and float(v['wall'])<1.95
 assert cc.hexdigest()=='cce9d846da87e93ed2ec1a934b4abdb47c2d8dad437e4fb7f53db99124e2f4c4'
 table={}
 with (a.official/'historical').open() as f:
  c=csv.reader(f);assert next(c)[:2]==['max',str(K)]
  for name,*v in c:
   assert name not in table and len(v)==N
   table[name]=[max(0,int(a)) for a in v]
 assert len(table)==P
 highest=[max(x) for x in zip(*table.values(),strict=True)]
 assert all(highest)
 oldrank={k:total(v,highest) for k,v in table.items()}
 assert max(oldrank,key=oldrank.get)==TOP[0] and oldrank[TOP[0]]==TOP[1]
 off=json.loads((a.official/'ranks').read_text())
 assert [u['UserScreenName'] for u in off if u['Place']==1]==[TOP[0]]
 arms=['prior','control','forecast2','candidate']
 ours={'prior':[int(x['score']) for x in ref]}
 for k in arms[1:]:ours[k]=[int(r[k,i]['score']) for i in range(N)]
 assert sum(ours['prior'])==119813126140 and total(ours['prior'],highest)==1439514828798
 joint=[max(v) for v in zip(highest,*ours.values(),strict=True)]
 newrank={k:total(v,joint) for k,v in table.items()}
 best_history=max(newrank,key=newrank.get)
 assert sum(other(x,m) for x,m in zip(table[TOP[0]],joint,strict=True))==newrank[TOP[0]]
 summary=dict(cases=N,historical_count=P,maxima_updated=sum(a<b for a,b in zip(highest,joint,strict=True)),
              archived_winner=list(TOP),winner_new_basis=[best_history,newrank[best_history]],
              same_basis_asi1024=newrank[TOP[0]],arms={})
 for k in arms:
  v=ours[k]
  absbest=total(v,joint)
  assert absbest==sum(other(x,m) for x,m in zip(v,joint,strict=True))
  lst=ref if k=='prior' else [r[k,i] for i in range(N)]
  alone=[max(a,b) for a,b in zip(v,highest,strict=True)]
  stats={field:sum(int(x.get(field) or 0) for x in lst)
         for field in ('moved','accepted','tested','paired','tripled','forecasts','site_changes','release_changes','wide_calls','wide_pairs','wide_triples','proactive_calls','proactive_wins')}
  summary['arms'][k]=dict(raw=sum(v),relative_fixed=total(v,highest),relative_joint=absbest,
     relative_solo=total(v,alone),asi1024_solo=total(table[TOP[0]],alone),
     rank=1+sum(x>absbest for x in newrank.values()),ties=sum(x==absbest for x in newrank.values()),
     versus_prior=compare(v,ours['prior']),versus_control=compare(v,ours['control']),versus_asi1024=compare(v,table[TOP[0]]),
     mean_wall=statistics.mean(float(x['wall']) for x in lst),median_wall=statistics.median(float(x['wall']) for x in lst),max_wall=max(float(x['wall']) for x in lst),**stats)
 timing=[i for i in range(N) if abs(float(r['control',i]['wall'])-float(r['candidate',i]['wall']))<=.04]
 summary['timing_near_posthoc']={k:dict(cases=len(timing),raw=sum(v[i] for i in timing),relative=sum(points(v[i],joint[i]) for i in timing)) for k,v in ours.items()}
 summary['slices']={}
 match={'R_low':lambda x:Decimal(x['R'])<=Decimal('.029'), 'R_mid':lambda x:Decimal('.029')<Decimal(x['R'])<=Decimal('.070'),
  'R_high':lambda x:Decimal(x['R'])>Decimal('.070'),
  'few_ponds':lambda x:int(x['num_cluster'])+int(x['num_pond'])<400,
  'many_ponds':lambda x:int(x['num_cluster'])+int(x['num_pond'])>=800}
 for k,condition in match.items():
  xs=[i for i,m in enumerate(meta) if condition(m)]
  summary['slices'][k]={x:dict(cases=len(xs),raw=sum(v[i] for i in xs),relative=sum(points(v[i],joint[i]) for i in xs)) for x,v in ours.items()}
 a.out.mkdir(parents=True,exist_ok=True)
 cols='file seed R num_cluster num_pond input_sha minimum_unused archive_max common_max asi1024_abs prior_abs prior_output'.split()
 cols.remove('minimum_unused')
 ks='score wall accepted moved paired tripled forecasts site_changes release_changes wide_calls wide_pairs wide_triples proactive_calls proactive_wins protocol'.split()
 for st in range(0,N,125):
  with (a.out/f'case-{st:04d}.csv').open('w') as f:
   w=csv.DictWriter(f,fieldnames=cols+[f'{k}_{n}' for k in ('control','forecast2','candidate') for n in ks],lineterminator='\n');w.writeheader()
   for i in range(st,min(st+125,N)):
    d=dict(meta[i],input_sha=ref[i]['input_sha'],archive_max=highest[i],common_max=joint[i],asi1024_abs=table[TOP[0]][i],prior_abs=ours['prior'][i],prior_output=ref[i]['protocol'])
    d.update({f'{k}_{n}':r[k,i].get(n,'') for k in ('control','forecast2','candidate') for n in ks})
    w.writerow(d)
 (a.out/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
 print(json.dumps({k:v for k,v in summary.items() if k!='slices'},indent=2))
def decimal_equals(a,b):return Decimal(a)==Decimal(b)
if __name__=='__main__':main()

