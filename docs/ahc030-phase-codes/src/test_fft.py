import itertools,math
import numpy as np
from scipy import fft
from fft_counts import FFTCounts,fast_size,corr_from
from phase import Counts,likelihood,mu

def main():
    g=np.random.default_rng(1248716)
    maps=0;planes=0;maxerr=0.;maxev=0.;cells=0;minp=0.
    for sizes in [(4,),(11,),(11,8),(4,7,11),(8,10,6),(5,10,5)]:
        back=g.random(sizes)
        for bb in itertools.product(*(range(1,i+1,max(1,i//3)) for i in sizes)):
            src=g.random(bb);t=fast_size(sizes)
            y=corr_from(fft.rfftn(back,t,workers=1),src,t)
            for z in itertools.product(*(range(b-a+1) for b,a in zip(sizes,bb,strict=True))):
                s=tuple(slice(i,i+k) for i,k in zip(z,bb,strict=True))
                ref=np.sum(back[s]*src)
                assert abs(y[z]-ref)<=2e-13*max(1.,ref)
                cells+=1
            maps+=1
    for j in range(120):
        d=1+j%3;e=.01*(1+j%20);xy=[2+j%3]*d
        c=[g.integers(0,8,size=(10+j%5,d)) for _ in range(1+j%7)]
        actual=[a[int(g.integers(len(a)))] for a in c]
        s=np.stack(actual).sum(0)
        y=[max(0,math.floor(mu(k,e,t)+math.sqrt(k*e*(1-e))*g.normal()+.5)) for k,t in zip(xy,s,strict=True)]
        raw=Counts(c);fast=FFTCounts(c);fast.force=True
        L=likelihood(raw,xy,e,y)
        a,n=raw.posterior(L);b,m=fast.posterior(L)
        err=max(float(np.max(np.abs(q-z))) for q,z in zip(a,b,strict=True))
        maxerr=max(maxerr,err);maxev=max(maxev,abs(m-n));minp=max(minp,fast.max_clipped)
        assert err<3e-13 and n==m
        assert fast.fallback==0 or n<1e-11
        planes+=fast.fast
    print(f'zero-pad virtual vs direct: maps={maps}, admissible shifts={cells}; models=120, fft-adjoints={planes}; max posterior det={maxerr:.13g}; evidence det={maxev}; max clipped negative={minp:.13g}')
if __name__=='__main__':main()
