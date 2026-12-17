#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../library/bounded-edge-budget-shortest-path.hpp"
#define main regional_bundle__main
#include "region-bundle.cpp"
#undef main
int main(int argc,char** argv){
    using namespace std;
    if(argc!=3)return 1;
    Cost m;if(!m.read(argv[1],argv[2]))return 1;
    m.mark();
    vector<vector<bounded_shortest::Edge>> g(m.n);
    for(int j=0;j<m.m;++j){
        auto [a,b,w]=m.e[j];g[a].push_back({b,w,m.old[j]});g[b].push_back({a,w,m.old[j]});
    }
    vector<array<long long,5>> den(m.days);
    vector<array<long long,4>> count(m.days);
    for(int u=0;u<m.n;++u)if(m.root_hit[u]){
        const auto base=bounded_shortest::layers(g,u,-1,0);
        for(int day=0;day<m.days;++day){
            const auto hit=bounded_shortest::layers(g,u,day,3);
            for(int j=0;j<m.n;++j){
                const auto a=hit[j],b=hit[m.n+j],c=hit[2*m.n+j],d=hit[3*m.n+j],f=base[j];
                assert(f<=d&&d<=c&&c<=b&&b<=a&&a<inf);
                const long long w=m.root_hit[u];
                den[day][0]+=w*(a-f);den[day][1]+=w*(a-b);den[day][2]+=w*(b-c);
                den[day][3]+=w*(c-d);den[day][4]+=w*(d-f);
                count[day][0]+=w*(a>f);count[day][1]+=w*(b>f);
                count[day][2]+=w*(c>f);count[day][3]+=w*(d>f);
            }
        }
    }
    for(int j=0;j<m.days;++j){
        cout<<j+1;
        for(auto a:den[j])cout<<' '<<a;
        for(auto a:count[j])cout<<' '<<a;
        cout<<'\n';
    }
}
