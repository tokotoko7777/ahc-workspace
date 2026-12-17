import csv,sys,statistics,math,collections,gzip
from pathlib import Path
def data(tags):
 d=collections.defaultdict(dict)
 for tag in tags:
  for z in csv.DictReader(open(f'results/{tag}.csv')):
   key=z['seed'],z['rep'];a=z['arm']
   assert key not in d[a]
   z['tag']=tag; d[a][key]=z
 return d
def run(tags,ref='base',arm=None,active='all'):
 d=data(tags)
 for a in d:
  if arm and a!=arm:continue
  X=d[ref];Y=d[a];assert X and Y
  keys=sorted(X.keys()&Y.keys());Keys=[]
  for k in keys:
   x=X[k];n,q,h=map(int,(x['N'],x['Q'],x['D']))
   if {'all':True,'low':q<3*n,'mid':3*n<=q<10*n,'high':q>=10*n,'act':q<10*n and h>=3,'many':q<10*n and h>=8,'small':q<10*n and 3<=h<=7,'tight':q<4*n and h>=8,'micro':q<10*n and h>=5 and n<6*h,'macro':q<10*n and h>=5 and n>=6*h}[active]:Keys.append(k)
  if not Keys:continue
  x=[int(X[k]['score'])for k in Keys];y=[int(Y[k]['score'])for k in Keys]
  delta=[b-a for a,b in zip(x,y)]
  w,t,l=sum(v<0 for v in delta),sum(v==0 for v in delta),sum(v>0 for v in delta)
  cpux=sum(float(X[k]['cpu'])for k in Keys);cpuy=sum(float(Y[k]['cpu'])for k in Keys)
  wall=max(float(Y[k]['wall'])for k in Keys)
  log=[math.log(b/a)for a,b in zip(x,y)]
  print(f'{active:5} {ref:8} {a:10} {len(Keys):3} {sum(x):9}→{sum(y):9} Δ{sum(delta):+9} tr{sum(delta)-min(0,min(delta)):+9} geo{math.exp(statistics.mean(log)):.4f} {w:3}W{t:3}T{l:3}L cpu{cpuy:6.2f}×{cpuy/cpux:.2f} max{wall:.3f} worst{max(delta):+8} same{sum(X[k]["output_sha"]==Y[k]["output_sha"]for k in Keys):3}')
if __name__=='__main__':
 import argparse
 p=argparse.ArgumentParser();p.add_argument('tags',nargs='+');p.add_argument('--ref',default='base');p.add_argument('--arm');p.add_argument('--active',default='act')
 z=p.parse_args()
 for scope in z.active.split(','):run(z.tags,z.ref,z.arm,scope)
