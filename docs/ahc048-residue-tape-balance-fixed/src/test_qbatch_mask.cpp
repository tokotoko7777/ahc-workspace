#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "qbatch_mask.hpp"
using namespace std;
using namespace batch_mask;
static uint64_t checks=0;
static void verify(int q,const vector<int>& x,int l,int r,Summary s){
    assert(s.units==accumulate(x.begin()+l,x.begin()+r,0ULL));
    assert(s.phase==int(s.units%q));
    assert(s.positive==uint64_t(count_if(x.begin()+l,x.begin()+r,[](int k){return k>0;})));
    Algebra a(q);
    for(int k=0;k<q;++k){
        int d=k;bool good=true;
        for(int i=l;i<r;++i){
            if(x[i]>q-d){good=false;break;}
            d=(d+x[i])%q;
        }
        int z=k;
        assert(a.contains(s.starts,k)==good&&a.advance(z,s)==good);
        if(good)assert(z==d);
        ++checks;
    }
}
int main(){
    const auto ver=Algebra(4);
    assert(ver.concat(ver.leaf(2),ver.leaf(2)).starts==5); // starts 0 and 2
    mt19937_64 g(50740497981990377ULL);
    uint64_t ranges=0,updates=0,rotations=0;
    for(int q:{1,2,3,4,7,19,32,63,64,65,79,95,127,128}){
        Algebra a(q);
        for(int ph=0;ph<q;++ph)for(int j=0;j<q;++j){
            auto t=a.unadvance(Bits(1)<<j,ph);
            assert(t==(Bits(1)<<((j+q-ph)%q)));
            ++rotations;
        }
        for(int len=0;len<=25;++len)for(int t=0;t<32;++t){
            vector<int> x(len);
            for(int& u:x)u=int(g()%(q+2));
            Tree tree(q,x);
            verify(q,x,0,len,tree.all());++ranges;
            for(int z=0;z<9;++z){
                int l=int(g()%(len+1)),r=int(g()%(len+1));if(l>r)swap(l,r);
                int v=l+int(g()%(r-l+1)),b=v+int(g()%(r-v+1));
                auto s=tree.range(l,r);
                verify(q,x,l,r,s);++ranges;
                auto A=tree.range(l,v),B=tree.range(v,b),C=tree.range(b,r);
                assert(s==a.concat(a.concat(A,B),C)&&s==a.concat(A,a.concat(B,C)));
                if(len){
                    int k=int(g()%len);
                    x[k]=int(g()%(q+2));tree.set(k,x[k]);++updates;
                    verify(q,x,0,len,tree.all());++ranges;
                }
            }
        }
    }
    cout<<"ranges "<<ranges<<", explicit starting residues "<<checks<<", edits "<<updates
        <<", one-bit rotations "<<rotations<<"\n";
}
