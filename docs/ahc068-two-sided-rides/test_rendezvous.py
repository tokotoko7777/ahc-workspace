from collections import deque
import random
rng=random.Random(68001213)
trials=0; beats=0; tested_states=0; largest=0
example=None
for rep in range(1050):
 n=4+rep%3; size=n*n
 # Only necessary for a legal single endpoint shift: no blocked
 # adjacent walls in a length-2d interval, even with width one.
 rows=[[rng.random()<.09 for _ in range(n-1)] for j in range(n)]
 cols=[[rng.random()<.09 for _ in range(n-1)] for j in range(n)]
 graph=[set() for _ in range(size)]
 for a in range(n):
  for b in range(n):
   for d in range(2):
    q=a if d else b
    walls=cols[b] if d else rows[a]
    for L in range(n):
     for R in range(L+1,n+1,1):
      D=(R-L)//2
      if not D or (R-L)%2 or not L<=q<R or any(walls[L:R-1]):continue
      z=q+D if q<L+D else q-D
      graph[a*n+b].add(z*n+b if d else a*n+z)
 p=rng.randrange(size);dist={p:0};queue=deque([p])
 while queue:
  x=queue.popleft()
  for y in graph[x]:
   if y not in dist:dist[y]=dist[x]+1;queue.append(y)
 if len(dist)!=size:continue
 C=list(range(size));rng.shuffle(C)
 if C[p]==p:continue
 inv=[0]*size
 for u,v in enumerate(C):inv[v]=u
 cost,edge=min((dist[u]+dist[C[u]],(u,C[u])) for u in dist)
 queue=deque([(p,p,0)]); seen={(p,p)}
 while queue:
  u,v,d=queue.popleft();tested_states+=1
  if C[u]==v:break
  for s,t in [(x,v) for x in graph[u]]+[(u,x) for x in graph[v]]:
   if (s,t) not in seen:seen.add((s,t));queue.append((s,t,d+1))
 assert d==cost
 # Independent explicit layered BFS with the same safe early termination.
 layer={p:0};Q=deque([p]);short=2*size
 while Q and layer[Q[0]]<short:
  u=Q.popleft()
  for v in graph[u]:
   if v in layer:continue
   layer[v]=layer[u]+1;Q.append(v)
   if C[v] in layer:short=min(short,layer[v]+layer[C[v]])
   if inv[v] in layer:short=min(short,layer[v]+layer[inv[v]])
 assert short==cost
 one=min(dist[C[p]],dist[inv[p]])
 assert cost<=one
 if cost<one:
  beats+=1
  if one-cost>largest:largest=one-cost;example=(n,p,edge,one,cost)
 trials+=1
assert trials>600 and beats>50
print(f'{trials} matched-state shortest proofs; {tested_states} independent (position,label) BFS states; '
      f'{beats} routes shorter than either one-sided choice; largest {largest}, example {example}')
