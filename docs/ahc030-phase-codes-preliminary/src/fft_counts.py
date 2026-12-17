"""Equivalent usual-float adjoint: forward exact support, optional zero-pad correlation."""
from functools import lru_cache
import math
import numpy as np
from scipy import fft
from phase import Counts

def fast_size(s):
    return tuple(fft.next_fast_len(i,real=True) for i in s)

def crop(s):return tuple(slice(0,int(z)) for z in s)

def corr_from(fb,src,s):
    # Irrespective of padded FFT size, only the shifts for which the
    # entire nonzero src stays within back box are read by callers.
    return fft.irfftn(fb*np.conj(fft.rfftn(src,s,workers=1)),s,workers=1)

class FFTCounts(Counts):
    force=False
    def __init__(self,sigs):
        super().__init__(sigs)
        self.fast=0
        self.direct=0
        self.fallback=0
        self.large_tmp=0
        self.max_clipped=0.
        self.peak_abs_corr_negative=0.
    def posterior(self,L):
        back=L
        norm=float(np.sum(self.mass*L))
        assert norm>0
        # Ordinary exact-turn evidence is much larger. Retain the
        # direct numerically conservative path for remote, large-tail replies.
        if norm<1e-11:
            self.fallback+=1
            return super().posterior(L)
        out=[]
        for i in reversed(range(len(self.steps))):
            x=self.front[i];v,inv,w=self.steps[i]
            s=fast_size(back.shape)
            t=math.prod(s)
            self.large_tmp=max(self.large_tmp,t)
            work=x.size*len(v)
            use=self.force or (x.ndim>=2 and work>=max(1_500_000,1.66*t*math.log2(t)))
            if use:
                fb=fft.rfftn(back,s,workers=1)
                corr=corr_from(fb,x,s)
                vals=corr[tuple(v.T)].copy()/len(inv)
                kernel=np.zeros(tuple(v.max(axis=0)+1))
                kernel[tuple(v.T)]=w
                q=corr_from(fb,kernel,s)[crop(x.shape)].copy()
                self.fast+=1
                neg=min(float(vals.min()),float(q.min()))
                self.peak_abs_corr_negative=max(self.peak_abs_corr_negative,-neg)
                self.max_clipped=max(self.max_clipped,abs(min(0.,float(q.min()))))
                if neg< -2e-13*max(1e-15,float(back.max())):
                    self.fallback+=1
                    return super().posterior(L)
                vals=np.maximum(vals,0.);back=np.maximum(q,0.)
            else:
                vals=np.zeros(len(v));go=np.zeros(x.shape)
                for j,(key,p) in enumerate(zip(v,w,strict=True)):
                    t=tuple(slice(int(k),int(k)+l) for k,l in zip(key,x.shape,strict=True))
                    bin=back[t]
                    vals[j]=np.sum(x*bin)/len(inv)
                    go+=bin*p
                back=go
                self.direct+=1
            post=vals[inv]
            total=post.sum()
            if abs(total-norm)>max(5e-14,2e-10*norm):
                self.fallback+=1
                return super().posterior(L)
            out.append(post/total)
        return out[::-1],norm
