#!/usr/bin/env python3
"""Paired case-level resampling, stratified by preselected density/cohort."""
import argparse,csv,math,random,json
a=argparse.ArgumentParser()
a.add_argument('files',nargs='+')
a.add_argument('--draws',type=int,default=15000)
x=a.parse_args()
groups={}
for p in x.files:
 data={}
 for r in csv.DictReader(open(p)):
  if r["arm"] not in ("control","candidate"):continue
  group=int(5*int(r["M"])>=2*int(r["N"])**2)+int(5*int(r["M"])>=3*int(r["N"])**2)
  data.setdefault(r["seed"],{})[r["arm"]]=(int(r["cost"]),group)
 for pair in data.values():
  assert len(pair)==2
  (c,g),(t,h)=pair['control'],pair['candidate'];assert g==h
  groups.setdefault((p,g),[]).append((c,t))
rand=random.Random(63832101)
def stats(gs):
 original=[pair for g in gs for pair in g]
 cp=sum(c for c,t in original);ts=sum(t for c,t in original)
 estimates=[]
 for _ in range(x.draws):
  sample=[g[rand.randrange(len(g))] for g in gs for _ in g]
  c=sum(i for i,j in sample);v=sum(j for i,j in sample)
  estimates.append(100*(c-v)/c)
 estimates.sort()
 w=sum(c>t for c,t in original);l=sum(c<t for c,t in original);n=w+l
 return dict(n=len(original),control=cp,candidate=ts,pct=100*(cp-ts)/cp,
             ci95=[estimates[int(.025*x.draws)],estimates[int(.975*x.draws)]],
             w=w,ties=len(original)-n,l=l,
             sign_twoside=min(1,2*sum(math.comb(n,i) for i in range(min(w,l)+1))/2**n))
print(json.dumps({'combined':stats(list(groups.values())),
                  'dense':stats([v for (p,g),v in groups.items() if g==2])},indent=2))

