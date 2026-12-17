import csv,gzip,sys,statistics as st,math
from pathlib import Path
def read(tags):
 data={}
 extra={}
 for tag in tags:
  for r in csv.DictReader(Path('results',tag+'.csv').open()):
   a=r['arm'];k=r['file'];r['tag']=tag;data.setdefault(a,{})[k]=r
 return data
def decode(r):
 z=gzip.open(Path('out',r['tag'],r['arm'],'0-'+r['file']+'.log.gz'),'rb').read().decode()
 vals={}
 for t in z.splitlines():
  if t.startswith('D2 '):
   fold,m,before,leafs,up,left=map(int,t.split()[1:])
   vals.update(fold=fold,m=m,start=before,leaves=leafs,updates=up,left=left,used=int(r['Q'])-left)
  if t.startswith('TAIL '):
   tail,trans,pruned,calls,hit,steps,exact,examined=map(int,t.split()[1:]);vals.update(tail=tail,trans=trans,pruned=pruned,calls=calls,hit=hit,steps=steps,exact=exact,examined=examined)
 return vals
def stats(d,base):
 for cond in ('all','low','mid','high'):
  def accept(k):return cond=='all'or d[base][k]['band']==cond
  ii=[q for q in d[base]if accept(q)]
  if not ii:continue
  print(cond,len(ii))
  for k in d:
   if not all(i in d[k]for i in ii):continue
   t=[d[k][i]for i in ii];c=[d[base][i]for i in ii]
   assert all(a['input_sha256']==b['input_sha256']for a,b in zip(t,c))
   X=[int(x['score'])for x in t];Y=[int(x['score'])for x in c]
   Z=[x-y for x,y in zip(X,Y)]
   w=sum(x<0 for x in Z);e=Z.count(0);l=len(Z)-e-w
   diag=[decode(a)for a in t]
   print(k,sum(X),f'{w}W{e}T{l}L','geo',round(math.exp(st.mean(math.log(x/y)for x,y in zip(X,Y))),4),
     'bound',sum(x in [1,51]for x in X),'trim',sum(Z)-min(0,min(Z)),'worst',max(Z),
     'q',sum(int(z['Q'])-int(z['repeat'])for z in t),'first',sum(x.get('start',0)for x in diag),
     'cpu',round(sum(float(z['cpu'])for z in t),3),'wall',max(float(z['wall'])for z in t))
if __name__=='__main__':stats(read(sys.argv[2:]),sys.argv[1])
