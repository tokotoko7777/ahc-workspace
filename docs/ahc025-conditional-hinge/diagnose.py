"""Post hoc official replay analysis only. Never invoked by a contestant."""
from pathlib import Path
import csv,gzip,math,statistics,collections,sys
from run import score,exact
def analyze(tag,cohort,arm='base'):
 rows=[r for r in csv.DictReader(open(f'results/{tag}.csv'))if r['arm']==arm]
 data=[]
 for r in rows:
  k=r['file']; n,d,q,*w=map(int,(Path('dev')/cohort/(k+'.txt')).read_bytes().split())
  out=gzip.decompress((Path('out')/tag/arm/f"0-{k}.txt.gz").read_bytes()).splitlines()
  out=[x for x in out if not x.startswith(b'#')]
  y=list(map(int,out[-1].split()))
  vals,g=score(w,d,y);assert vals==int(r['score'])
  sets=[set(i for i,x in enumerate(y) if x==j)for j in range(d)]
  own={};single=0;later=0;firstBulk=q; order=[1<<i for i in range(n)]
  for i,l in enumerate(out[:-1]):
   a,b,*ids=map(int,l.split());l,r0=frozenset(ids[:a]),frozenset(ids[a:])
   own[l,r0]=own[r0,l]=i
   if a+b==2:
    single+=1
    if i>firstBulk:later+=1
    u,v=ids
    if w[u]>=w[v]:order[u]|=1<<v
    if w[v]>=w[u]:order[v]|=1<<u
   elif i<firstBulk:firstBulk=i
  for j,v in enumerate(order):
   for i,w0 in enumerate(order):
    if w0>>j&1:order[i]|=v
  best=[0]*5;num=[0]*5; merit=0; winner='none';u1=u2=0
  maxitems=[-1]+list(range(n))
  for a in range(d):
   for b in range(d):
    G=g[a]-g[b]
    if G<=0:continue
    L,R=map(frozenset,(sets[a],sets[b]))
    cmp=(L,R) in own
    for i in L:
     for j in [-1]+sorted(R):
      x=w[i]-(w[j]if j>=0 else 0)
      if not(0<x<G):continue
      known=(j<0 or bool(order[i]>>j&1))
      cost=not known
      A,B=L-{i},R-{j}
      have=(A,B)in own
      z=2*x*(G-x)
      if z>merit:
       merit=z;winner='shift'if j<0 else 'swap';u1=known;u2=cmp
      for h,ok in enumerate([True,known,cmp,known and cmp,have]):
       if ok:num[h]+=1;best[h]=max(best[h],z)
  alt=[]
  for z in best:
   scaled=10000*(d*(sum(x*x for x in g)-z)-sum(g)**2)
   floor=math.isqrt(scaled)//d
   alt.append(1+floor+int(4*scaled>=d*d*(2*floor+1)**2))
  data.append(dict(file=k,N=n,D=d,Q=q,band=r['band'],bucket='2'if d==2 else '3-7'if d<=7 else '8+',score=vals,wall=float(r['wall']),dummy=int(r['repeat']),single=single,lateSingle=later,firstBulk=firstBulk,winner=winner,T=int(u1),G=int(u2),solo=alt[0],known_cost1=alt[1],known_orientation=alt[2],known_both=alt[3],known_residual=alt[4],possible=num[0],one=num[1],both=num[3],residual=num[4],lowerBound=max(0.,max(w)-sum(w)/d)*100/math.sqrt(d-1)))
 with open(f'results/{tag}-post.csv','w')as f:
  writer=csv.DictWriter(f,fieldnames=data[0],lineterminator='\n');writer.writeheader();writer.writerows(data)
 for band in ('low','mid','high'):
  for bucket in ('2','3-7','8+','all'):
   g=[r for r in data if r['band']==band and (r['bucket']==bucket or bucket=='all')]
   if not g:continue
   a=[sum(r[k] for r in g) for k in 'score solo known_cost1 known_orientation known_both known_residual'.split()]
   print(band,bucket,len(g),*a,'possible',sum(r['possible']>0 for r in g),'T/G',sum(r['T']for r in g),sum(r['G']for r in g),'dummy',sum(r['dummy']for r in g),'lb',int(sum(r['lowerBound']for r in g)), 'mean w',round(sum(r['wall'] for r in g)/len(g),3))
 print('total',len(data),'max wall',max(r['wall'] for r in data))
if __name__=='__main__':analyze(*sys.argv[1:])
