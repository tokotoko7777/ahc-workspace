#!/usr/bin/env python3
from collections import defaultdict
from pathlib import Path
import argparse,csv,json,math,statistics as st
p=argparse.ArgumentParser()
p.add_argument('files',nargs='+',type=Path)
p.add_argument('--ref',default='incumbent')
p.add_argument('--split',action='store_true')
p.add_argument('--json',type=Path)
a=p.parse_args()
def compare(a,b,k):
 x=[(int(a[n]['absolute']),int(b[n]['absolute']))for n in k]
 dd=[y-z for y,z in x]
 ratio=[y/z for y,z in x]
 return dict(n=len(x),now=sum(y for y,z in x),old=sum(z for y,z in x),delta=sum(dd),
             trim=sum(dd)-min(0,min(dd)),geo=math.exp(st.mean(map(math.log,ratio))),
             median=st.median(ratio),worst=max(ratio),w=sum(d<0 for d in dd),t=dd.count(0),l=sum(d>0 for d in dd),
             same=sum(a[n]['normal_sha']==b[n]['normal_sha'] for n in k),
             cpu=sum(float(a[n]['cpu'])for n in k),ref_cpu=sum(float(b[n]['cpu'])for n in k),
             max_sec=max(float(a[n]['seconds'])for n in k))
j={}
for f in a.files:
 g=defaultdict(dict)
 for r in csv.DictReader(f.open()):
  k=(r['file'],r['rep'])
  assert k not in g[r['arm']];g[r['arm']][k]=r
 if not g:continue
 ref=g[a.ref];ds={}
 for arm,rs in sorted(g.items()):
  kk=ref.keys()&rs.keys()
  assert all(rs[k]['input_sha256']==ref[k]['input_sha256'] for k in kk)
  parts={'all':kk}
  if a.split:
   parts.update({n:{k for k in kk if v(ref[k])} for n,v in dict(low=lambda x:x['band']=='low',mid=lambda x:x['band']=='mid',
       high=lambda x:x['band']=='high',d2=lambda x:int(x['D'])==2,d3to7=lambda x:3<=int(x['D'])<=7,
       d8plus=lambda x:int(x['D'])>=8).items()})
  for part,k in parts.items():
   if not k:continue
   z=compare(rs,ref,sorted(k));ds.setdefault(arm,{})[part]=z
   print(f"{f.stem} {arm:14s} {part:6s} {z['n']:3} score {z['now']:12,} delta {z['delta']:+12,} trim {z['trim']:+12,} geo {z['geo']:.5f} W/T/L {z['w']:3}/{z['t']:3}/{z['l']:3} CPU {z['cpu']:.4f}/{z['ref_cpu']:.4f}, max {z['max_sec']:.4f}s, SHA same {z['same']}")
 j[f.stem]=ds
if a.json:a.json.write_text(json.dumps(j,indent=2)+'\n')
