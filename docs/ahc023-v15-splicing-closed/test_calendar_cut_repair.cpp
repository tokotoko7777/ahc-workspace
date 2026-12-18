#include "calendar_cut_repair.hpp"
#include <iostream>
#include <random>
#include <vector>
#include <algorithm>
int main(){
    constexpr int N=55;
    using H=calendar_cut_repair::Repair<N>;using Set=H::Set;
    std::mt19937 rng(15230957);
    auto R=[&](int n){return rng()%n;};
    int trials=0,divided=0,capped=0,bridgeCount=0;
    for(int u=0;u<23000;++u){
        const int n=4+R(N-3),root=R(n);
        std::array<std::vector<int>,N> ed;
        auto edge=[&](int a,int b){ed[a].push_back(b);ed[b].push_back(a);};
        for(int i=1;i<n;++i)edge(i,R(i));
        for(int i=0;i<n;++i)if(R(4)==0){
            int v=R(n);if(i!=v&&std::find(ed[i].begin(),ed[i].end(),v)==ed[i].end())edge(i,v);
        }
        Set a,b,inside;
        for(int v=0;v<n;++v){a[v]=R(5)>0;b[v]=R(5)>0;inside[v]=R(2);}
        a[root]=b[root]=true;a=H::reachable(ed,a,root);b=H::reachable(ed,b,root);
        const auto allowed=a|b,w=(a&~inside)|(b&inside);
        assert(H::reachable(ed,allowed,root)==allowed);
        const bool separ=H::reachable(ed,w,root)!=w;
        auto t=w,g=w;
        const auto x=H::patch(ed,t,allowed,root,n);
        assert(x.feasible&&H::reachable(ed,t,root)==t&&(t&allowed)==t&&(w&t)==w);
        assert((t&~w).count()==unsigned(x.added));
        const auto f=H::patch(ed,g,allowed,root,0);
        assert(f.feasible==!separ);if(separ){assert(x.bridges>0);++capped;}
        else assert(x.added==0&&g==w);
        ++trials;divided+=separ;bridgeCount+=x.bridges;
    }
    assert(trials==23000&&divided>4000&&capped==divided);
    std::cout<<"exact repaired graph masks "<<trials<<", disconnected inputs "<<divided<<", declined zero budget "<<capped
             <<", component links "<<bridgeCount<<"\n";
}
