#pragma GCC optimize("O3")
#include "../library/harvest_frontier.hpp"
#include <iostream>
#include <random>
using namespace std;
using namespace ahc_harvest_frontier;
int main(){
    mt19937 gen(4503189);
    int64_t sets=0,variants=0;
    int cases=0,multiple=0;
    for(int test=0;test<9000;++test){
        const int N=2+gen()%6,K=2+gen()%8,M=1<<N;
        const unsigned all=M-1,possible=all&~(gen()%3==0?1u<<(gen()%N):0u);
        std::vector<Day> d(K);
        std::vector<std::vector<Visible>> scene(K+1,std::vector<Visible>(M));
        for(auto& h:d){
            h.eligible=gen()&possible;h.cap=gen()%(N+1);
            for(int j=1;j<=h.cap;++j)h.payoff[j]=h.payoff[j-1]+1+gen()%8;
        }
        for(auto& h:scene)for(unsigned m=0;m<unsigned(M);++m)h[m]={uint32_t(gen())&all&~m,gen()%7!=0};
        auto query=[&](int j,unsigned b){return scene[j+1][b];};
        const auto reference=ahc_reverse_harvest::solve(d,possible,2,query,[]{return false;});
        const auto results=ahc_harvest_frontier::solve(d,possible,2,3,6,query,[]{return false;});
        if(reference.value<0){assert(results.options.empty());continue;}
        assert(!results.options.empty());++cases;
        const auto& first=results.options[0];
        assert(first.mask==reference.mask&&first.value==reference.value&&first.now==reference.now);
        vector<int> vals(M,-1);
        for(unsigned mask=possible;mask;mask=(mask-1)&possible)if(popcount(mask)>=2&&query(-1,mask).ok){
            // Enumerate each original fixed planted mask independently.
            vector<int> dp(M,-1),next;dp[0]=0;
            for(int h=0;h<K;++h){
                next.assign(M,-1);
                for(unsigned b=mask;;b=(b-1)&mask){
                    if(dp[b]>=0){
                        const auto live=d[h].eligible&mask&~b;
                        for(unsigned x=live;;x=(x-1)&live){
                            const int len=popcount(x);const auto z=query(h,mask&~(b|x));
                            if(len<=d[h].cap&&z.ok&&!(x&~z.reach))
                                next[b|x]=max(next[b|x],dp[b]+d[h].payoff[len]);
                            if(!x)break;
                        }
                    }
                    if(!b)break;
                }
                dp.swap(next);
            }
            vals[mask]=dp[mask];++sets;
        }
        const int n=std::count_if(vals.begin(),vals.end(),[&](int x){return x>=0&&x+6>=first.value;});
        assert(int(results.options.size())==min(n,3)&&results.nearMasks==n);
        multiple+=n>1;
        std::array<bool,256> seen{};
        for(const auto& p:results.options){
            assert(vals[p.mask]==p.value&&!seen[p.mask]);seen[p.mask]=true;
            unsigned now=p.mask;int accumulated=0;
            for(int h=0;h<K;++h){
                auto x=p.now[h];assert(!(x&~now));
                now^=x;
                const auto z=query(h,now);
                assert(z.ok&&!(x&~z.reach)&&!(x&~d[h].eligible)&&popcount(x)<=d[h].cap);
                accumulated+=d[h].payoff[popcount(x)];
            }
            assert(!now&&accumulated==p.value);++variants;
        }
    }
    cout<<"9000 trials; "<<sets<<" independently reconstructed primary subsets; "<<cases
        <<" feasible test boards; "<<multiple<<" multiple budgets; "<<variants<<" certified choices\n";
}
