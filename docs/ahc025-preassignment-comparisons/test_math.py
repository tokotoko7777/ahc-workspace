#!/usr/bin/env python3
from collections import Counter
from fractions import Fraction
from itertools import permutations,combinations
from math import comb
from random import Random
rr=Random(352592061)
def total(W,x):return sum(W[i] for i in x)
W=([rr.randrange(1,100000) for i in range(14)] for j in range(200000))
sg=lambda a:(a>0)-(a<0)
tests=0
for w in W:
 order=list(range(len(w))); rr.shuffle(order)
 z=rr.randrange(2,8);u=frozenset(order[:z]);h=frozenset(order[z:z+3]);l=frozenset(order[z+3:])
 s=frozenset(i for i in u if rr.randrange(2)); t=frozenset(i for i in u if rr.randrange(2)); 
 L0,R0=s-t,t-s;L1,R1=h|(s&t),l|(u-(s|t))
 assert not L0&R0 and not L1&R1 and L1 and R1
 score=lambda x:total(w,h|x)**2+total(w,l|(u-x))**2
 raw=score(s)-score(t)
 calc=2*(total(w,L0)-total(w,R0))*(total(w,L1)-total(w,R1))
 assert raw==calc and sg(raw)==sg(total(w,L0)-total(w,R0))*sg(total(w,L1)-total(w,R1))
 tests+=1
print('exact reserve alternatives',tests)
# Two per-side arbitrary rooted trees once their internal extraction order states
# have been fixed. We enumerate all compatible original rank permutations to
# check the factorization into remaining per-half posets and uniform interleavings.
tests=0;ratios=0
for _ in range(92):
 n=rr.randrange(4,9); a=rr.randrange(2,n-1)
 A=list(range(a));B=list(range(a,n));tails=[];edges=[]
 for part in (A,B):
  p=part.copy();rr.shuffle(p)
  k=rr.randrange(len(p)); top=p[:k+1]; tails.append(top)
  edges.extend(zip(top,top[1:]))
  for j in range(k+1,len(p)):edges.append((rr.choice(p[k:j]),p[j]))
  # All extracted peaks precede all unpopped items, by transitivity.
 Full=[q for q in permutations(range(n)) if all(q.index(i)<q.index(j) for i,j in edges)]
 w=rr.choice(Full);prefix=[]; used=Counter()
 for u in w:
  bucket=int(u>=a)
  if used[bucket]==len(tails[bucket]):break
  assert u==tails[bucket][used[bucket]]
  prefix.append(u);used[bucket]+=1
  if rr.randrange(4)==0:break
  if used[bucket]==len(tails[bucket]):break
 remain=[x for x in range(n) if x not in prefix]
 S=set(prefix);e=[(i,j) for i,j in edges if i not in S and j not in S]
 def allowed(q):return all(q.index(i)<q.index(j) for i,j in e if i in q and j in q)
 af=[t for t in permutations(i for i in remain if i<a) if allowed(t)]
 bf=[t for t in permutations(i for i in remain if i>=a) if allowed(t)]
 Cond=[q[len(prefix):] for q in Full if list(q[:len(prefix)])==prefix]
 assert len(Cond)==len(af)*len(bf)*comb(len(remain),len(af[0]))
 F=Counter(tuple(x for x in q if x<a) for q in Cond);G=Counter(tuple(x for x in q if x>=a) for q in Cond)
 assert len(F)==len(af) and len(G)==len(bf) and len(set(F.values()))==len(set(G.values()))==1
 # Under uniform weights, moments of absolute order statistics mean m/(m+1).
 # Exact mean derived two ways: the full permutation set vs the factorization.
 M=len(remain); l=len(af[0])
 for i in remain:
  first=Fraction(sum(M-q.index(i) for q in Cond),len(Cond))
  fac=Fraction(0)
  for slots in combinations(range(M),l):
   idx=slots if i<a else tuple(x for x in range(M) if x not in slots)
   ff=af if i<a else bf
   fac+=Fraction(sum(M-idx[q.index(i)] for q in ff),len(ff)*comb(M,l))
  assert first==fac
  ratios+=1
 tests+=len(Cond)
print('conditional merge',tests,'compatible permutations,',ratios,'exact conditional means')
