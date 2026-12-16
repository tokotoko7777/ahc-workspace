#pragma GCC optimize("O3")
#include "../library/monotone-upper-memo.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <iostream>
#include <random>
int main(){
    using M=ahc::MonotoneUpperMemo<2>;using U=M::Word;
    std::mt19937 rng(82361);
    int hit=0;
    for(int k=0;k<700;++k){
        constexpr int N=16,T=11;
        int S[N],E[N],W[N];
        for(int i=0;i<N;++i){S[i]=rng()%T;E[i]=S[i]+1+rng()%(T-S[i]);W[i]=1+rng()%9;}
        auto exact=[&](U have,M::Restrictions cuts){
            int dp[T+1]{};
            for(int d=1;d<=T;++d){
                dp[d]=dp[d-1];
                for(int i=0;i<N;++i)if(E[i]==d&&((have>>i)&1)&&
                   !(cuts[0]>>S[i]&1)&&!(cuts[1]>>(d-1)&1))
                    dp[d]=std::max(dp[d],dp[S[i]]+W[i]);
            }
            return dp[T];
        };
        for(int rep=0;rep<100;++rep){
            std::array<U,1> prior{U(rng()&65535)},now{U(rng()&65535)};
            M::Restrictions R0{U(rng()&31),U(rng()&31)},R1{U(rng()&127),U(rng()&127)};
            std::array<int,2> K0{int(rng()%N),int(rng()%N)},K1{int(rng()%N),int(rng()%N)};
            if(rep%2==0)now[0]&=prior[0],R1[0]|=R0[0],R1[1]|=R0[1];
            U A=prior[0]|(U(1)<<K0[0])|(U(1)<<K0[1]);
            U B=now[0]|(U(1)<<K1[0])|(U(1)<<K1[1]);
            int bound=exact(A,R0);
            M cache;cache.record(prior,K0,R0,bound);
            bool found=cache.proves_at_most(now,K1,R1,R1[0]&1?bound:bound+1);
            if(found){++hit;assert(exact(B,R1)<=bound);}
            assert(found==(!(B&~A)&&!(R0[0]&~R1[0])&&!(R0[1]&~R1[1])));
            cache.clear();assert(!cache.proves_at_most(now,K1,R1,10000));
        }
    }
    std::cout<<"70000 checked, "<<hit<<" certified negative reoptimization opportunities\n";
}
