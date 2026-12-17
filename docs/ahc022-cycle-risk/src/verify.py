#!/usr/bin/env python3
"""Exact dyadic W vs the C++ directed-rounding diagnostic. No contest data."""
import itertools as it,random,subprocess,sys
from fractions import Fraction as F
from pathlib import Path

def losses(a):
    n=len(a)
    W=0;Wt=0
    for p in it.permutations(range(n)):
        w=256**n; k=0
        for i,j in enumerate(p):
            if i!=j:
                w=w*a[i][j]//256;k+=1
        W+=w
        Wt+=w*(4**k)*(5**(n-k))
    return F(W-256**n,W),1-F(Wt,W*5**n)

def main():
    p=Path(sys.argv[1]).resolve()
    rng=random.Random(2201217)
    cases=[]
    for n in range(2,9):
        for j in range(28):
            a=[[0 if x==y else rng.randrange(0,128//(n-1)) for y in range(n)] for x in range(n)]
            if j%3==0:
                # Similarity by powers of 2. Can have large row sums, but cycle weights stay fixed.
                d=[rng.randrange(0,3) for _ in a]
                for x in range(n):
                    for y in range(n):a[x][y]=a[x][y]//4*(2**(2+d[y]-d[x]))
            cases.append(a)
    cases.extend([[[0,256],[256,0]],[[0,512],[512,0]],[[0,-1],[9,0]],[[1,0],[0,0]]])
    lines="".join(str(len(a))+" "+" ".join(str(i) for r in a for i in r)+"\n" for a in cases)
    r=subprocess.run([p],input=lines,text=True,capture_output=True,check=True)
    for i,(a,lin) in enumerate(zip(cases,r.stdout.splitlines(),strict=True)):
        ok,u,v=lin.split()
        if i>=len(cases)-4:
            assert ok=="0",(a,lin)
            continue
        ex,ey=losses(a)
        # The C++ prints 25 significant digits; decimal formatting error is
        # smaller than its internal upward arithmetic allowance at normal values.
        assert ok=="1" and F(u)+F(1,10**24)>=ex and F(v)+F(1,10**24)>=ey,(a,lin,ex,ey)
    print(f"valid={len(cases)-4} invalid=4 permutations={sum(__import__('math').factorial(len(a)) for a in cases[:-4])}")
if __name__=="__main__":main()
