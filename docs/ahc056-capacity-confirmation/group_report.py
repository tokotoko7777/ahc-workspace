#!/usr/bin/env python3
import argparse,csv,re,statistics
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('data',type=Path,nargs='+');p.add_argument('--pair',type=Path);a=p.parse_args()
def named(k,z):
 m=re.search(r'\b'+k+r' ((?:\d+ ){0,40}\d+)(?!\d)',z)
 return list(map(int,m[1].split())) if m else []
def sumcol(z):
 return [sum(x) for x in zip(*z)] if z else []
for f in a.data:
 rows=list(csv.DictReader(f.open()));table={}
 for x in rows:table.setdefault(x['arm'],{})[x['file']]=x
 print(f.parent.name,len(rows),max((float(r['seconds']),r['arm'],r['file']) for r in rows))
 for k,d in table.items():
    print(k,len(d),*(sum(int(x[q])for x in d.values())for q in ('score','C','Q','M')),
          'cpu',round(sum(float(x['cpu']) for x in d.values()),6),
          'joint',sumcol([named('JOINT',x['diag']) for x in d.values()]),
          'cap',sumcol([named('CAP',x['diag']) for x in d.values()]),
          'fixed',sumcol([named('FIXAD',x['diag']) for x in d.values()]))
    for h in ('base','more255','more','single','varSingle','varStatic','resume'):
     if h==k or h not in table or set(d)!=set(table[h]):continue
     for grp in ('all','short','long'):
      m=[r for i,x in d.items() if grp=='all' or ((int(x['X'])<=2000)==(grp=='short'))
           for r in [(int(x['score'])-int(table[h][i]['score']),i)]]
      if not m:continue
      ww=sum(z<0 for z,i in m);ll=sum(z>0 for z,i in m)
      print(' vs',h,grp,len(m),ww,len(m)-ww-ll,ll,'delta',sum(z for z,i in m),
          'max',max(m),'trim',sum(z for z,i in m)-min(0,min(z for z,i in m)))
if a.pair:
 trials=[list(map(int,l.split()[1:]))for f in sorted(a.pair.glob('pair-*.txt'))for l in f.open()if l.startswith('PAIR ')]
 print('paired plans',len(trials), 'leg counts', {c:sum(z[1]==c for z in trials)for c in range(2,5)})
 print('potential hot row culls',sum(z[4] for z in trials),'multi-leg rows',sum(z[5] for z in trials))
 print('column order', 'captured, same-route compile, best singleton, independent group, pressure group, shared group')
 print('C+Q sums',*[sum(z[i]for z in trials)for i in range(7,13)])
 print('X<recompile',*[sum(z[i]<z[8] for z in trials)for i in range(9,13)])
 print('X<incumbent',*[sum(z[i]<z[7] for z in trials)for i in range(9,13)])
 print('shared beats single and recompile',sum(z[12]<min(z[8],z[9])for z in trials))
 print('shared beats independent',sum(z[12]<z[10] for z in trials))
 print('shared has less rules',sum(z[16]<z[14] for z in trials))
