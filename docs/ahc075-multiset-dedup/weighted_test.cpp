#pragma GCC optimize("O3")
#include "weighted_tail.hpp"
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
using namespace std;
using inverse::Tail;
vector<int> histogram(const vector<int>& a,int pad=18){
    const int sum=std::accumulate(a.begin(),a.end(),0);
    vector<int> f(sum+2*pad+2);
    f[pad]=1;
    int used=0;
    for(int u:a){
        used+=u;
        for(int j=used;j>=u;--j)f[pad+j]+=f[pad+j-u];
    }
    partial_sum(f.begin()+pad,f.begin()+pad+sum+1,f.begin()+pad);
    fill(f.begin()+pad+sum+1,f.end(),f[pad+sum]);
    return f;
}
Tail brute(const int* F,int sum,int s,int cap,int cw,int ct){
    auto at=[&](int i){return i<0?0:F[min(i,sum)];};
    auto code=[&](int x,int y,int t){return tuple(cw*(sum+x+y)+ct*t,x+y,t,x,y);};
    int score=1000000000;
    Tail best;
    for(int x=1;x<=cap;++x)for(int t=0;t<=sum+x;++t)for(int y=x;y<=max(x,t+1);++y){
        if(at(t)+at(t-x)+at(t-y)+at(t-x-y)!=s)continue;
        int z=cw*(sum+x+y)+ct*t;
        if(z<score||(z==score&&code(x,y,t)<code(best.x,best.y,best.t))){
            score=z;best={x,y,t};
        }
    }
    return best;
}
int main(){
    mt19937 rng(67512052);
    uint64_t compared=0,hits=0,taildiff=0,replace=0;
    for(int sample=0;sample<1400;++sample){
        int n=1+rng()%7,cap=6;
        vector<int> a(n);
        for(int& x:a)x=1+rng()%6;
        auto f=histogram(a);
        int sum=accumulate(a.begin(),a.end(),0);
        for(int j=0;j<24;++j){
            int s=1+rng()%(2*f[18+sum]);
            auto z=inverse::first(f.data()+18,sum,s,cap);
            for(auto [cw,ct]:{pair(0,1),pair(1,0),pair(1,-1),pair(3,-1),pair(7,1)}){
                auto b=brute(f.data()+18,sum,s,cap,cw,ct);
                auto t=inverse::optimize(f.data()+18,sum,s,cap,cw,ct);
                assert(b==t);
                assert((z.x>0)==(t.x>0));
                if(t.x&&z.x)taildiff+=cw*(t.x+t.y)+ct*t.t<cw*(z.x+z.y)+ct*z.t;
                ++compared;hits+=t.x>0;
            }
        }
        for(int j=0;j<n;++j){
            vector<int> q=a;
            int w=q[j],v=1+rng()%10;q[j]=v;
            int x[120],y[120];
            inverse::remove_card(f.data()+18,sum,w,x);
            inverse::add_card(x,sum-w,v,y);
            auto g=histogram(q);
            for(int k=0;k<=sum-w+v;++k)assert(g[18+k]==y[k]);
            ++replace;
        }
    }
    cout<<compared<<" exact weighted optima and tie-breaks; "<<hits<<" hits; "<<taildiff<<" strict gains over first solution; "<<replace<<" polynomial replacements exact\n";
}
