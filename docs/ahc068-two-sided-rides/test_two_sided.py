import random
from collections import Counter
g=random.Random(628992)
runs=0; check=0; weld=0
def pairs(n,op):
 d,y,x,h,w=op
 if d=='V':
  h//=2; shift=h*n
 else:
  w//=2;shift=w
 return [(r*n+c,r*n+c+shift) for r in range(y,y+h) for c in range(x,x+w)]
def apply(n,board,op):
 for a,b in pairs(n,op):board[a],board[b]=board[b],board[a]
def inv(a):
 b=[0]*len(a)
 for i,x in enumerate(a):b[x]=i
 return b
def peel(n,a):
 q=[r*n+x for r in range(n) for x in (range(n) if r%2==0 else range(n-1,-1,-1))]
 res=[]
 for i,p in enumerate(q):
  j=next(j for j in range(i,len(q)) if a[q[j]]==p)
  while j>i:
   x,y=sorted((q[j-1],q[j]))
   op=('V',x//n,x%n,2,1) if x%n==y%n else ('H',x//n,x%n,1,2)
   apply(n,a,op);res.append(op);j-=1
 assert a==list(range(n*n));return res
for trial in range(520):
 n=4+trial%3; start=list(range(n*n));g.shuffle(start)
 snapshot=start.copy();reverse_side=False
 prefix=[];suffix=[]
 for i in range(1+g.randrange(40)):
  d=g.choice('HV')
  h=2*g.randint(1,n//2) if d=='V' else g.randint(1,n)
  w=2*g.randint(1,n//2) if d=='H' else g.randint(1,n)
  op=(d,g.randrange(n-h+1),g.randrange(n-w+1),h,w)
  if g.randrange(2):reverse_side=not reverse_side;snapshot=inv(snapshot)
  if reverse_side:suffix.append(op)
  else:prefix.append(op)
  apply(n,snapshot,op)
  replay=start.copy()
  for op in prefix:apply(n,replay,op)
  for op in suffix:
   relabel=list(range(n*n));apply(n,relabel,op)
   replay=[relabel[t] for t in replay]
  if reverse_side:replay=inv(replay)
  assert replay==snapshot;check+=1
 if reverse_side:snapshot=inv(snapshot)
 actual=prefix+peel(n,snapshot)+list(reversed(suffix))
 board=start.copy()
 for op in actual:apply(n,board,op)
 assert board==list(range(n*n));weld+=1
 backward=peel(n,inv(start))
 board=start.copy()
 for op in reversed(backward):apply(n,board,op)
 assert board==list(range(n*n));runs+=1
print(f'{runs} full inverse solves, {weld} combined prefix/residual/suffix solves, {check} independent reconstructed half-tape states')
