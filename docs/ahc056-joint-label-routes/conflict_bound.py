#!/usr/bin/env python3
"""Lower bounds for color count given a fixed route and fixed state at each step."""
import argparse,csv,functools
from collections import defaultdict
from pathlib import Path
from bench import replay

def events(inp,out):
 seq=replay(inp,out,True)
 n=int(inp.splitlines()[0].split()[0])
 x=out.splitlines();C,Q,m=map(int,x[0].split())
 board=[int(v) for ln in x[1:n+1] for v in ln.split()]
 table={}
 for ln in x[n+1:]:
  c,q,a,s,d=ln.split();table[int(c),int(q)]=int(a),int(s),b'UDLRS'.index(d)
 q=0;l=[]; colors=[]
 for y,z,d in seq:
  v=y*n+z; colors.append(board[v]);a,s,dd=table[board[v],q]
  assert d==dd
  l.append((v,q,s,d))
  board[v]=a;q=s
 return l,colors,C,Q

def lower(inp,out):
 t,colors,C,Q=events(inp,out);lg=len(t);nx=[-1]*lg;last={};bucket=defaultdict(list)
 for i,(v,q,*_) in enumerate(t):
  if v in last:nx[last[v]]=i
  last[v]=i;bucket[q].append(i)
 @functools.lru_cache(maxsize=None)
 def diff(i,j):
  if i==j:return False
  _,q,s,d=t[i];_,qq,ss,dd=t[j]
  if q!=qq:return False
  if d!=dd or (i+1<lg and j+1<lg and s!=ss):return True
  i,j=nx[i],nx[j]
  if i<0 or j<0:return False
  return diff(min(i,j),max(i,j))
 maxbasic,maxpair,checks=0,0,0
 for q,steps in bucket.items():
  n=len(steps)
  pairs={(t[i][2],t[i][3]) for i in steps if i+1<lg}
  simple=len(pairs)+int(steps[-1]+1==lg and not any(d==t[lg-1][3] for s,d in pairs))
  maxbasic=max(maxbasic,simple)
  adj=[0]*n
  for a,i in enumerate(steps):
   for b in range(a+1,n):
    j=steps[b];checks+=1
    if diff(i,j):
     assert colors[i]!=colors[j]
     adj[a]|=1<<b;adj[b]|=1<<a
  # A found clique gives a rigorous lower bound; not claimed maximum.
  ct=simple
  starts=sorted(range(n),key=lambda i:adj[i].bit_count(),reverse=True)[:8]
  for i in starts:
   size=1;sp=adj[i]
   while sp:
    opt=-1;deg=-1;remain=sp
    while remain:
     l=remain&-remain;j=l.bit_length()-1;remain^=l
     d=(adj[j]&sp).bit_count()
     if d>deg:opt,deg=j,d
    size+=1;sp&=adj[opt]
   ct=max(ct,size)
  maxpair=max(maxpair,ct)
 assert 1<=maxbasic<=maxpair<=C
 return C,Q,maxbasic,maxpair,checks

if __name__=='__main__':
 p=argparse.ArgumentParser()
 for z in ('cohort','outputs','csvfile'):p.add_argument(z,type=Path)
 p.add_argument('arm');a=p.parse_args()
 with a.csvfile.open('w') as f:
  w=csv.writer(f,lineterminator='\n');w.writerow(('id','seed','C','Q','control_lb','cascade_clique_lb','pairs'))
  for x in csv.DictReader((a.cohort/'manifest.csv').open()):
   i=x['file'];r=lower((a.cohort/'in'/f'{i}.txt').read_bytes(),(a.outputs/f'{i}.{a.arm}.out').read_bytes())
   w.writerow((i,x['seed'],*r))
