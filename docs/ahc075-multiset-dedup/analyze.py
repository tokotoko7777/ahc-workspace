#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,functools,json,math,random,statistics
def shell(p):
 rows={}
 for r in csv.DictReader(p.open()):
  rows.setdefault(r["arm"],{})[r["case"]]=r
 return rows
@functools.cache
def bound(s):
 r=0
 for k in range(61):
  r+=math.comb(60,k)
  if r>=s:
   return k,260000-((k**10000-1).bit_length() if k>1 else 0)
def stat(rows,name,ctl):
 a,b=rows[name],rows[ctl]
 assert sorted(a)==sorted(b)
 z=[]
 for k in sorted(a):
  x,y=a[k],b[k]
  assert x["input_sha"]==y["input_sha"] and x["card_target"]==x["count"]==y["count"]
  z.append(int(x["score"])-int(y["score"]))
 rng=random.Random(7512801)
 vals=sorted(sum(rng.choices(z,k=len(z))) for _ in range(10000))
 return dict(test=name,control=ctl,n=len(z),total=sum(int(q["score"]) for q in a.values()),
        control_total=sum(int(q["score"]) for q in b.values()),delta=sum(z),
        wtl=[sum(x>0 for x in z),z.count(0),sum(x<0 for x in z)],max_gain=max(z),worst=min(z),
        sample_interval=[vals[249],vals[9749]],median_k=statistics.median(int(q["k"]) for q in a.values()),
        elapsed_max=max(float(q["ms"]) for q in a.values()),
        allones_score_upper=sum(bound(int(q["card_target"]))[1] for q in a.values()))
def main():
 p=argparse.ArgumentParser()
 p.add_argument("csv",type=Path);p.add_argument("--arm",default="flat_multisets")
 p.add_argument("--control",nargs="+",default=["restored","early_unique"])
 args=p.parse_args(); rows=shell(args.csv)
 print(json.dumps([stat(rows,args.arm,k) for k in args.control],ensure_ascii=False,indent=2))
if __name__=="__main__":main()
