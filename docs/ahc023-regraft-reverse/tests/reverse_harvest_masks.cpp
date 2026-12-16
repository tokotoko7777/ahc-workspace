#pragma GCC optimize("O3")
#include "../library/reverse_harvest_masks.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <vector>
using namespace std;
using namespace ahc_reverse_harvest;
int main(){
    mt19937 rng(4028232);
    int fixed=0,legal=0;int64_t transitions=0;
    for(int i=0;i<10500;++i){
        const int N=2+rng()%6,K=2+rng()%7,B=1<<N;
        const unsigned full=B-1;
        const unsigned possible=full&~(rng()%4==0?uint32_t(1)<<(rng()%N):0);
        vector<Day> days(K);
        vector<vector<Visible>> v(K+1,vector<Visible>(B));
        for(int j=0;j<K;++j){
            auto& x=days[j];x.eligible=rng()&possible;x.cap=rng()%(N+1);
            for(int t=1;t<=x.cap;++t)x.payoff[t]=x.payoff[t-1]+1+rng()%10;
        }
        for(int j=0;j<=K;++j){
            // Arbitrary predicate direction: does not rely on any particular
            // graph, monotonicity of reach sets, or correlation across days.
            for(int z=0;z<B;++z)v[j][z]={uint32_t(rng())&full&~unsigned(z),rng()%6!=0};
        }
        auto query=[&](int h,unsigned b){return v[h+1][b];};
        const auto r=solve(days,possible,2,query,[]{return false;});
        int best=-1;
        for(unsigned all=possible;all;all=(all-1)&possible)if(popcount(all)>=2&&query(-1,all).ok){
            // Ordinary forward planning of one fixed planted set, evaluated
            // independently for every possible subset.
            vector<int> dp(B,-1),next;dp[0]=0;
            for(int h=0;h<K;++h){
                next.assign(B,-1);
                for(unsigned mask=all;;mask=(mask-1)&all){
                    if(dp[mask]>=0){
                        const unsigned rem=all^mask;
                        const unsigned options=rem&days[h].eligible;
                        for(unsigned a=options;;a=(a-1)&options){
                            const int n=popcount(a);const auto q=query(h,rem^a);
                            if(n<=days[h].cap&&q.ok&&!(a&~q.reach))
                                next[mask|a]=max(next[mask|a],dp[mask]+days[h].payoff[n]);
                            if(!a)break;
                        }
                    }
                    if(!mask)break;
                }
                dp.swap(next);
            }
            best=max(best,dp[all]);++fixed;
        }
        assert(r.value==best);
        transitions+=r.transitions;
        if(best>=0){
            assert(r.now.size()==days.size() && query(-1,r.mask).ok);
            int points=0;unsigned m=r.mask;
            for(int h=0;h<K;++h){
                unsigned a=r.now[h];assert(!(a&~m)&&!(a&~days[h].eligible));
                m^=a;const auto q=query(h,m);assert(q.ok&&!(a&~q.reach));
                points+=days[h].payoff[popcount(a)];
            }
            assert(!m&&points==r.value);
            ++legal;
        }
    }
    cout<<"10500 independently enumerated schedules; "<<fixed<<" fixed masks; "<<legal
        <<" feasible reconstructions; "<<transitions<<" transitions\n";
}
