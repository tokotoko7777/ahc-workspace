#!/usr/bin/env python3
"""Reconstruct official AHC036 history before adding both frozen rows to the same bases."""
from pathlib import Path
from array import array
import argparse,csv,json
from bench import verify,sheet
N=2000
SCALE=10**9
WINNER="soumat"
KNOWN=1872786019642
def point(b,c):return (2*SCALE*b+c)//(2*c) if c>0 else 0
def main():
 p=argparse.ArgumentParser()
 for k in ("assets","incumbent","candidate","out"):p.add_argument(k,type=Path)
 a=p.parse_args(); seeds=verify(a.assets)
 with (a.assets/"result.csv").open() as f:
  rows=csv.reader(f); assert next(rows)[:2]==["min",str(SCALE)]
  results={r[0]:array("i",map(int,r[1:])) for r in rows}
 assert len(results)==1094 and all(len(r)==N for r in results.values())
 old=tuple(min(i for i in cs if i>0) for cs in zip(*results.values(),strict=True))
 def scores(m,v):return sum(point(x,y) for x,y in zip(m,v,strict=True))
 historical=sorted(((scores(old,r),u) for u,r in results.items()),reverse=True)
 assert historical[0]==(KNOWN,WINNER)
 known=json.loads((a.assets/"results.json").read_text())
 assert [r["UserScreenName"] for r in known[:3]]==[x[1] for x in historical[:3]]
 inputs=list(csv.DictReader((a.assets/"input.csv").open()))
 arms=[list(csv.DictReader(x.open())) for x in (a.incumbent,a.candidate)]
 for arm in arms:
  assert len(arm)==N
  for i,(r,s,g) in enumerate(zip(arm,seeds,inputs,strict=True)):
   assert r["case"]==g["file"]==f"{i:04}"
   assert int(r["seed"])==s==int(g["seed"])
   assert all(r[f.lower()]==g[f] for f in ("M","LA","LB"))
   assert 0<int(r["score"])<=int(r["actions"])<=100000 and float(r["seconds"])<3
 x,y=(tuple(int(r["score"]) for r in code) for code in arms)
 assert all(u["input_sha256"]==v["input_sha256"] for u,v in zip(*arms,strict=True))
 common=tuple(map(min,zip(old,x,y,strict=True)))
 common_only_y=tuple(map(min,zip(old,y,strict=True)))
 win=results[WINNER]
 top_common=sorted(((scores(common,r),u) for u,r in results.items()),reverse=True)
 top_y=sorted(((scores(common_only_y,r),u) for u,r in results.items()),reverse=True)
 def rank(v,top):return dict(relative=v,rank_equivalent=1+sum(p>v for p,_ in top),ties=sum(p==v for p,_ in top))
 def arm_info(bs,cs,top,data):
  return rank(scores(bs,cs),top)|dict(absolute=sum(cs),max_s=max(float(r["seconds"]) for r in data),max_actions=max(int(r["actions"]) for r in data))
 wt=[sum(a1>b1 for a1,b1 in zip(x,y)),sum(a1==b1 for a1,b1 in zip(x,y)),sum(a1<b1 for a1,b1 in zip(x,y))]
 summary=dict(archive_entrants=len(results),cases=N,formula="round_half_up(10^9*best_nonzero/cost)",archive_top=historical[:3],
              verified_system_input_metadata=N,improved_minima=sum(a1!=b1 for a1,b1 in zip(old,common)),
              fixed=dict(incumbent=arm_info(old,x,historical,arms[0]),candidate=arm_info(old,y,historical,arms[1])),
              common=dict(incumbent=arm_info(common,x,top_common,arms[0]),candidate=arm_info(common,y,top_common,arms[1]),
                          historical_winner=scores(common,win),top=top_common[:3],
                          wtl=wt,new_candidate_gap=scores(common,win)-scores(common,y)),
              candidate_only=dict(candidate=arm_info(common_only_y,y,top_y,arms[1]),
                                  historical_winner=scores(common_only_y,win)))
 rows=[]
 for i,(by,a1,b1,c1,win1) in enumerate(zip(old,x,y,common,win,strict=True)):
  rows.append(dict(case=f"{i:04}",seed=seeds[i],archive_best=by,common_best=c1,soumat=win1,incumbent=a1,candidate=b1,
                   old_relative=point(c1,a1),new_relative=point(c1,b1),winner_relative=point(c1,win1)))
 a.out.mkdir(exist_ok=True,parents=True)
 sheet(a.out/"historical_case_comparison.csv",rows)
 (a.out/"historical_summary.json").write_text(json.dumps(summary,indent=2)+"\n")
 print(json.dumps(summary,indent=2))
if __name__=="__main__":main()
