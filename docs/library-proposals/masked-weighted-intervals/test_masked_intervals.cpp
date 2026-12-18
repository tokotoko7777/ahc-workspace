#pragma GCC optimize("O3")
#include "masked-weighted-intervals.hpp"
#include <bits/stdc++.h>
using namespace std;
struct Case {
    int a,b;
    vector<pair<int,int>> ranges;
    array<double,10> draws;
};
int main(){
    mt19937_64 r(256045);
    vector<Case> cs;
    for(int i=0;i<12000;++i){
        int a=-1000000+r()%2000000;
        int width=1+(i%7==0?r()%10000:r()%1800);
        if(i%13==0)width=4095+(i%3);
        Case c{a,a+width,{},{}};
        int K=(i%3==0?3+r()%20:i%3==1?16+r()%128:30+r()%600);
        for(int j=0;j<K;++j){
            int l=a+r()%(width+1),q=a+r()%(width+1);
            if(j%11==0)l=q;
            if(l>q)swap(l,q);
            c.ranges.emplace_back(l,q);
        }
        for(auto& x:c.draws)x=(r()>>11)*0x1p-53;
        cs.push_back(std::move(c));
    }
    weighted_axis_intervals::Scratch ref(1.8);
    ahc_masked_weighted_intervals::Scratch alt(1.8);
    int entries=0,fast=0;
    for(auto& c:cs){
        ref.clear();alt.reset(c.a,c.b);
        fast+=alt.fast();
        for(auto [a,b]:c.ranges){ref.add(a,b);alt.add(a,b);}
        ref.prepare(c.a,c.b);alt.prepare();
        assert(ref.spans.size()==alt.spans().size());
        for(int j=0;j<int(ref.spans.size());++j){
            auto a=ref.spans[j],b=alt.spans()[j];
            assert(a.lo==b.lo&&a.length==b.length&&a.satisfaction==b.satisfaction);++entries;
        }
        for(double p:c.draws)assert(ref.sample(p)==alt.sample(p));
    }
    auto timed=[](){timespec s{};int j=clock_gettime(CLOCK_THREAD_CPUTIME_ID,&s);assert(j==0);
        return int64_t(s.tv_sec)*1000000000LL+s.tv_nsec;};
    int64_t time[2][3]{};
    uint64_t sum[2][3]{};
    for(int sample=0;sample<5;++sample)for(int take=0;take<2;++take){
        const int arm=sample%2^take;
        for(int stratum=0;stratum<3;++stratum){
            const auto before=timed();uint64_t h=0;
            for(int n=stratum;n<int(cs.size());n+=3){
                auto& c=cs[n];
                if(arm==0){
                    ref.clear();for(auto [a,b]:c.ranges)ref.add(a,b);ref.prepare(c.a,c.b);
                    h=h*0x18530af5+ref.sample(c.draws[0]);
                }else{
                    alt.reset(c.a,c.b);for(auto [a,b]:c.ranges)alt.add(a,b);alt.prepare();
                    h=h*0x18530af5+alt.sample(c.draws[0]);
                }
            }
            time[arm][stratum]+=timed()-before;sum[arm][stratum]=h;
        }
    }
    assert(fast>9500&&fast<12000);
    cout<<"OK "<<fast<<" bounded, "<<entries<<" exactly matched spans, 120000 identical samples\n";
    for(int i=0;i<3;++i){assert(sum[0][i]==sum[1][i]);cout<<i<<' '<<time[0][i]/5<<' '<<time[1][i]/5<<' '<<sum[0][i]<<'\n';}
}
