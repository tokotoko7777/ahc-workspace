from pathlib import Path
from run import check,sha
import csv,gzip,re,sys,json
from collections import Counter
labels=['mode','calls','logical','partial','bank','used','commits','physical','padding','moves']
def inspect(tag):
 source=list(csv.DictReader(open('results/'+tag+'.csv')))
 cases=Path('dev',sys.argv[1])
 def get(arm,key,ext):
  return gzip.decompress(Path('out',tag,arm,'0-'+key+'.'+ext+'.gz').read_bytes())
 info={}
 for r in source:
  k=r['file'];a=r['arm']
  assert a not in info.setdefault(k,{})
  vs=get(a,k,'txt');log=get(a,k,'log')
  x=(cases/(k+'.txt')).read_bytes()
  assert sha(x)==r['input_sha256']
  assert all(str(v)==r[f]for f,v in check(x,vs,log).items())
  if a=='base': 
   info[k][a]=(vs.splitlines(),r);continue
  m=re.search(rb'^PIVOT ((?:\d+ ){9}\d+)$',log,re.M);assert m,(r,log[-400:])
  z=dict(zip(labels,map(int,m[1].split()),strict=True))
  u=re.search(rb'^GAP (\d+) (\d+) (\d+)$',log,re.M)
  if u:z.update(zip(['priors','projections','accepted'],map(int,u.groups()),strict=True))
  z['savings']=z['logical']-z['calls']
  info[k][a]=(vs.splitlines(),r|z)
 return info
cases={}
for tag in sys.argv[2:]:
 for key,items in inspect(tag).items():
  by=cases.setdefault(key,{})
  assert not by.keys()&items.keys()
  by.update(items)
def qkey(q):
 t=list(map(int,q.split()));assert t[:2]==[1,1] and len(t)==4;return t[2:]
records=[];sets={}
for key,arena in cases.items():
 base,x=arena['base'];metric=arena['mimic'][1]
 n,d,q=map(int,[x['N'],x['D'],x['Q']]);k=metric['logical'];r=metric['calls']
 assert len(base)==q+1
 assert max(k,r)<=q-q//3
 w=list(map(int,Path('dev',sys.argv[1],key+'.txt').read_text().split()))[3:]
 assert len(w)==n
 adj=[[None]*n for _ in range(n)]
 first=arena['mimic'][0][:r]
 for line in first:
  a,b=qkey(line);assert adj[a][b]is None
  adj[a][b]=(w[a]>w[b])-(w[a]<w[b]);adj[b][a]=-adj[a][b]
 ids=sorted(range(n),key=w.__getitem__)
 rr=[0]*n
 for i,j in zip(ids,ids[1:]):
  z=adj[i][j];assert z is not None and z<=0
  rr[j]=rr[i]-z
 for line in base[:k]:
  a,b=qkey(line)
  assert (rr[a]>rr[b])-(rr[a]<rr[b])==(w[a]>w[b])-(w[a]<w[b])
 for arm,(out,j)in arena.items():
  if arm=='base': continue
  assert j['input_sha256']==x['input_sha256']and j['logical']==k and j['calls']==r and len(out)==q+1
  assert out[:r]==first
  prefix=0
  for a,b in zip(base[k:-1],out[r:-1]):
   if a!=b:break
   prefix+=1
  res=dict(file=key,arm=arm,N=n,D=d,Q=q,score=j['score'],baseline=x['score'],
   same_answer=int(out[-1]==base[-1]),old_core=int(prefix>=q-k-(metric['padding']-metric['bank'])),post_rank_prefix=prefix,all_old_suffix=int(prefix==q-k),
   **{c:j[c]for c in labels+['savings','priors','projections','accepted']if c in j})
  records.append(res)
  u=sets.setdefault(arm,Counter())
  u.update({c:res[c]for c in res.keys()-set(['file','arm','N','D','Q','mode','score','baseline'])})
  u.update({'count':1,'positive':k>r,'equal':k==r,'negative':k<r,'partial_cases':j['partial']>0,
             'failed_mimic':arm=='mimic' and k>=r and (out[-1]!=base[-1]or prefix!=q-k)})
path='checks/audit-'+sys.argv[1]+'-'+sys.argv[-1]
with open(path+'-count.csv','x')as f:
 w=csv.DictWriter(f,fieldnames=list(dict.fromkeys(k for r in records for k in r)),lineterminator='\n')
 w.writeheader();w.writerows(records)
Path(path+'-count.json').write_text(json.dumps(sets,indent=2)+'\n')
for a,t in sets.items():print(a,*[str(k)+'='+str(t[k])for k in ['count','calls','logical','savings','positive','negative','partial_cases','same_answer','all_old_suffix','old_core','used','commits','moves','failed_mimic']])
