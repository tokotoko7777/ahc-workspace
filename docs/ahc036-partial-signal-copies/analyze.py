#!/usr/bin/env python3
"""Summaries of paired cohorts and bottlenecks. Never selects seeds or tunes solver."""
import argparse,csv,json,re,statistics
from pathlib import Path
def csvrows(f):return list(csv.DictReader(f.open()))
def aggregate(x,absolute,relative=None):
 rows=[absolute(q) for q in x]; total=[sum(v) for v in zip(*rows,strict=True)]
 d=dict(n=len(x),raw0=total[0],raw1=total[1],delta=total[1]-total[0],
        wtl=[sum(a>b for a,b in rows),sum(a==b for a,b in rows),sum(a<b for a,b in rows)])
 if relative is not None:
  r=[relative(q) for q in x]
  d['relative0'],d['relative1'],d['winner']=map(sum,zip(*r,strict=True))
  d['gap']=d['winner']-d['relative1']
 return d
def groups(x,features,abs_fn,rel_fn=None):
 bands={"LB_4to7":lambda a:4<=a["lb"]<=7,"LB_8to12":lambda a:8<=a["lb"]<=12,
        "LB_13to24":lambda a:13<=a["lb"]<=24,"LA_600to799":lambda a:600<=a["la"]<=799,
        "LA_800to999":lambda a:800<=a["la"]<=999,"LA_1000to1200":lambda a:1000<=a["la"]<=1200,
        "sparse_M_lt1200":lambda a:a["m"]<1200,"dense_M_ge1200":lambda a:a["m"]>=1200}
 dst={}
 for k,f in bands.items():
  items=[q for q in x if f(features(q))]
  if items:dst[k]=aggregate(items,abs_fn,rel_fn)
 return dst
def main():
 p=argparse.ArgumentParser()
 p.add_argument("hold",type=Path)
 p.add_argument("--formal",type=Path)
 p.add_argument("--formal-baseline",type=Path)
 p.add_argument("--formal-candidate",type=Path)
 p.add_argument("--out",type=Path,required=True)
 a=p.parse_args()
 d={}
 for row in csvrows(a.hold):d.setdefault(row['case'],{})[row['arm']]=row
 def features(q,arm='prior1450'):return {k:int(q[arm][k]) for k in ('m','la','lb')}
 def scores(q):return tuple(int(q[k]['score']) for k in ('prior1450','selected'))
 out={"hold":groups(list(d.values()),features,scores)}
 if a.formal:
  led,p0,p1=csvrows(a.formal),csvrows(a.formal_baseline),csvrows(a.formal_candidate)
  j={r['case']:r for r in p0}
  assert all(x["case"]==y["case"]==z["case"] and x["seed"]==y["seed"]==z["seed"] for x,y,z in zip(led,p0,p1,strict=True))
  out["formal"]=groups(led,lambda q:{k:int(j[q['case']][k]) for k in ('m','la','lb')},
       lambda q:tuple(int(q[k]) for k in ('incumbent','candidate')),
       lambda q:tuple(int(q[k]) for k in ('old_relative','new_relative','winner_relative')))
  out["formal_worst_raw"]=[dict(case=q['case'],seed=q['seed'],old=q['incumbent'],new=q['candidate'])
    for q in sorted(led,key=lambda q:int(q['candidate'])-int(q['incumbent']),reverse=True)[:10]]
  def metric(g,label):
   return [tuple(map(int,m.groups())) for q in g if
      (m:=re.search(label+r' = (\d+) (\d+) (\d+) (\d+)',q['details']))]
  z=metric(p1,"Splice")
  out["formal_splice"]=dict(saved=sum(r[0] for r in z), used=sum(r[0]>0 for r in z), paired=sum(r[1] for r in z))
 a.out.write_text(json.dumps(out,ensure_ascii=False,indent=2)+"\n")
if __name__=="__main__":main()
