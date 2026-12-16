#!/usr/bin/env python3
"""Apply only provably impossible-witness deletion to frozen 10eq, with no price or covariance changes."""
from hashlib import sha256
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path)
p.add_argument('out',type=Path)
a=p.parse_args()
raw=a.base.read_bytes()
assert sha256(raw).hexdigest()=='77f0f12b7151c001d51f155fa690518385239529ba6c97fb3d5224c9fa6fef1f'
s=raw.decode()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''    int infer(Set a,Set b){''','''    int infer(Set a,Set b,const Evidence* retained=nullptr,int nRetained=0){''')
put('''        for(int i=0;i<count;++i){
            const auto& b=recent[i];''','''        if(!retained){retained=recent.data();nRetained=count;}
        for(int i=0;i<nRetained;++i){
            const auto& b=retained[i];''')
lo=s.index('template<bool SaveComparisons=false>\nvoid valueExchange')
hi=s.index('} // namespace forest025',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''        auto search=[&](int a,int c){
            int prior=orient.infer(a,c);''','''        auto search=[&](int a,int c){
            // All operands priced below are subsets of the same two bags.
            // A positive recent sign must put its recorded left side inside
            // one of those bags to prove any candidate. A negative sign must
            // fit its recorded right side. Keep surviving witnesses in order.
            array<cert::Evidence,12> retained;
            int nret=0;
            if constexpr(SaveComparisons)if(b.d>=3){
                const auto A=group[a],B=group[c];
                for(int i=0;i<book.count;++i){
                    const auto w=book.recent[i];
                    if(w.sign>=0&&(A.contains(w.l)||B.contains(w.l))||
                       w.sign<=0&&(A.contains(w.r)||B.contains(w.r)))retained[nret++]=w;
                }
            }
            auto known=[&](Set L,Set R){
                if constexpr(SaveComparisons)if(b.d>=3)
                    return book.infer(L,R,retained.data(),nret);
                return book.infer(L,R);
            };
            int prior=orient.infer(a,c);''')
put('''                prior=book.infer(group[a],group[c]);''','''                prior=known(group[a],group[c]);''')
put('''                int s=(!x||!y)?int(bool(x))-int(bool(y)):book.infer(x,y);''','''                int s=(!x||!y)?int(bool(x))-int(bool(y)):known(x,y);''')
put('''                int t=book.infer(A,B);''','''                int t=known(A,B);''')
a.out.write_text(s[:lo]+t+s[hi:])
