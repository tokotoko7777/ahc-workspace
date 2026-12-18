#include "calendar_separator_graft.hpp"
#include <iostream>
#include <random>
#include <algorithm>
constexpr int N=26,Q=28;
using G=calendar_separator_graft::Graft<N,Q>;
using Mask=G::Mask;
auto B(int q){return G::B(q);}
using Graph=std::array<std::vector<int>,N>;
static G::Set flood(const Graph& graph,G::Set on,int root){
    G::Set seen;seen[root]=true;int q[N],tail=1;q[0]=root;assert(on[root]);
    for(int i=0;i<tail;++i)for(int v:graph[q[i]])if(on[v]&&!seen[v])seen[v]=true,q[tail++]=v;
    return seen;
}
int main(){
    std::mt19937 gen(15230823);
    auto R=[&](int n){return gen()%n;};
    long long verified=0,unchanged=0,failed=0,repairs=0,stitches=0;
    for(int j=0;j<12500;++j){
        const int n=5+R(N-4),root=R(n),T=5+R(16);
        Graph ed;
        auto edge=[&](int a,int b){ed[a].push_back(b);ed[b].push_back(a);};
        for(int v=1;v<n;++v)edge(v,R(v));
        for(int v=0;v<n;++v)if(R(3)==0){
            const int a=R(n);
            if(v!=a&&std::find(ed[v].begin(),ed[v].end(),a)==ed[v].end())edge(v,a);
        }
        G::Dates dest{},source{};
        for(int q=1;q<=T+1;++q){
            for(auto* d:{&dest,&source}){
                G::Set on;on[root]=true;
                for(int u=0;u<n;++u)if(q==1||q==T+1||R(8)>0)on[u]=true;
                on=flood(ed,on,root);
                for(int u=0;u<n;++u)if(on[u])(*d)[u]|=B(q);
            }
        }
        const int cut=R(n);
        if(cut==root)continue;
        G::Set raw;for(int i=0;i<n;++i)if(i!=cut)raw[i]=true;
        const G::Set outside=flood(ed,raw,root);
        const auto area=raw&~outside;
        if(area.none())continue;
        assert(G::validSeparator(ed,area,cut,root));
        G::Dates out{},strict{};
        const auto a=G::mix(ed,dest,source,T,area,cut,root,false,strict);
        const auto b=G::mix(ed,dest,source,T,area,cut,root,true,out);
        assert(b.valid);
        if(a.valid){assert(strict==out&&b.repairs==0&&b.extraCells==0);++unchanged;}
        else {assert(b.repairs>0);++failed;}
        for(int v=0;v<n;++v)if(area[v])assert(out[v]==source[v]);else assert((out[v]&dest[v])==dest[v]);
        for(int q=1;q<=T+1;++q){
            G::Set m;for(int v=0;v<n;++v)if(out[v]&B(q))m[v]=true;
            assert(flood(ed,m,root)==m);++verified;
        }
        int got=0;for(int u=0;u<n;++u)got+=__builtin_popcountll(uint64_t(out[u]&~(area[u]?source[u]:dest[u])));
        assert(got==b.extraCells);repairs+=got;++stitches;
    }
    assert(stitches>2300&&failed>500&&unchanged>500);
    std::cout<<"static regions checked "<<stitches<<", all date masks "<<verified<<", strict preserves "<<unchanged
            <<", strict declines "<<failed<<", safe repair open events "<<repairs<<"\n";
}
