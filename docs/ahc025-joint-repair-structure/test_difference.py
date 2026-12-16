#!/usr/bin/env python3
import random
r=random.Random(842215)
for test in range(65000):
    val=[r.randrange(1,100001)for _ in range(r.randrange(2,40))]
    m=r.randrange(1,len(val))
    first=list(range(m));second=list(range(m,len(val)))
    r.shuffle(first);r.shuffle(second)
    def split(x):
        a=r.randrange(len(x)+1);u=set(x[:a]);v=set(x[a:])
        if sum(val[i]for i in u)<sum(val[i]for i in v):u,v=v,u
        return u,v
    a,b=split(first);c,d=split(second)
    left=a|d;right=b|c
    assert left and right and not left.intersection(right)
    t=lambda x:sum(val[i]for i in x)
    x=t(a)-t(b);y=t(c)-t(d)
    observed=t(left)-t(right)
    assert observed==x-y
    if observed<0:left,right=right,left
    assert t(left)-t(right)==abs(x-y)
    assert left|right==set(range(len(val)))
print('65000 disjoint signed merge proofs')
