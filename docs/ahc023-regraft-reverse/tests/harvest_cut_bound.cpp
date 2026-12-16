#pragma GCC optimize("O3")
#include "../library/harvest_cut_bound.hpp"
#include "../library/reverse_planting.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <vector>
using namespace std;
int main(){
    mt19937 rng(9087142);auto chance=[&](int n){return int(rng()%n);};
    int count=0,excluded=0,feasible=0,baselines=0;
    using ahc_reverse_plant::Job;
    for(int trial=0;trial<2300;++trial){
        int N=3+chance(14),T=6+chance(9);
        vector<vector<int>> g(N);
        auto edge=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int j=1;j<N;++j){
            int p=chance(j);edge(j,p);
            for(int x=0;x<j;++x)if(x!=p&&!chance(9))edge(j,x);
        }
        vector<Job> a;
        auto job=[&]{int d=2+chance(T-1);return Job{chance(N),1+chance(d-1),d};};
        for(int i=0;i<22;++i){
            if(i>=int(a.size())+12)break;
            a.push_back(job());
            if(!ahc_reverse_plant::solve(g,0,T,a).feasible)a.pop_back();
        }
        vector<ahc_harvest_cut::Job> b;
        for(auto q:a)b.push_back({q.vertex,q.latest,q.harvest});
        const ahc_harvest_cut::Bound bound(g,0,T,b);
        ++baselines;
        for(int i=0;i<90;++i){
            ahc_harvest_cut::Mask removed;
            vector<Job> trial;
            const int d1=chance(a.size()+1),d2=chance(a.size()+1);
            for(int j=0;j<int(a.size());++j)
                if(j==d1||j==d2)removed|=ahc_harvest_cut::interval(a[j].latest,a[j].harvest);
                else trial.push_back(a[j]);
            const auto x=job(),y=job();
            const bool pair=chance(2);
            trial.push_back(x);if(pair)trial.push_back(y);
            const bool admissible=bound.keeps({x.vertex,x.latest,x.harvest},removed)
                &&(!pair||bound.keeps({y.vertex,y.latest,y.harvest},removed));
            const bool real=ahc_reverse_plant::solve(g,0,T,trial).feasible;
            assert(!real||admissible);
            ++count;excluded+=!admissible;feasible+=real;
        }
    }
    cout<<count<<" additions on "<<baselines<<" valid baselines; "<<excluded
        <<" safe rejections, feasible "<<feasible<<"\n";
}
