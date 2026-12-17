#pragma GCC optimize("O3")
#include "../library/ordinal_interval_dag.hpp"
#include <iostream>
#include <random>
#include <algorithm>
#include <numeric>
#include <cassert>
using namespace std;
int main(){
    mt19937 r(928412);
    int observed=0,improved=0;
    for(int k=0;k<15000;++k){
        int n=3+r()%90;
        vector<int> truth(n);vector<float> lo(n),hi(n);
        for(int i=0;i<n;++i){
            truth[i]=r()%49;
            lo[i]=truth[i]-int(r()%24);hi[i]=truth[i]+int(r()%25);
        }
        vector<pair<int,int>> seen;
        for(int i=0;i<n*5;++i){
            int x=r()%n,y=r()%n;if(x==y)continue;
            if(pair{truth[x],x}<pair{truth[y],y})swap(x,y);
            seen.emplace_back(x,y);
        }
        auto L=lo,H=hi;
        bool change=true;
        while(change){
            change=false;
            for(auto [a,b]:seen){
                const int gap=a<b;
                const float x=L[b]+gap,y=H[a]-gap;
                if(L[a]<x)L[a]=x,change=true;
                if(H[b]>y)H[b]=y,change=true;
            }
        }
        auto oo=lo,hh=hi;
        assert(ahc_ordinal_intervals::tighten(lo,hi,seen));
        assert(lo==L&&hi==H);
        for(int i=0;i<n;++i){assert(lo[i]<=truth[i]&&truth[i]<=hi[i]);improved+=lo[i]>oo[i]||hi[i]<hh[i];}
        observed+=seen.size();
        if(k%2==0&&!seen.empty()){
            auto [a,b]=seen.front();seen.emplace_back(b,a);auto x=lo,y=hi;
            assert(!ahc_ordinal_intervals::tighten(lo,hi,seen)&&lo==x&&hi==y);
        }
    }
    cout<<"15000 add-only evidence graphs, "<<observed<<" order relations checked, "<<improved<<" tightened edge intervals, cyclic failures leave both arrays unchanged.\n";
}
