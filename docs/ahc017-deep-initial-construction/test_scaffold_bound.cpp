#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
using I64=std::int64_t;
constexpr int V=14, inf=1'000'000;
struct E{int a,b,w;};
using Dist=std::array<std::array<int,V>,V>;
Dist floyd(int n,const std::vector<E>& graph,const std::vector<char>& open){
    Dist d{};
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)d[i][j]=i==j?0:inf;
    for(int i=0;i<int(graph.size());++i)if(open[i]){
        auto a=graph[i];d[a.a][a.b]=d[a.b][a.a]=std::min(d[a.a][a.b],a.w);
    }
    for(int k=0;k<n;++k)for(int i=0;i<n;++i)for(int j=0;j<n;++j)
        d[i][j]=std::min(d[i][j],d[i][k]+d[k][j]);
    return d;
}
int main(){
    std::mt19937 rng(110223017);
    int tests=0,single=0,multi=0,tight=0;
    for(int f=0;f<600;++f){
        const int n=4+rng()%11;
        std::vector<E> graph;
        for(int id=1;id<n;++id)graph.push_back({id,int(rng()%id),1+int(rng()%110)});
        for(int j=0;j<2*n+4;++j){
            const int a=rng()%n,b=(a+1+rng()%(n-1))%n;
            graph.push_back({a,b,1+int(rng()%90)});
        }
        const int m=graph.size();
        std::vector<int> order(m),uf(n);
        std::iota(order.begin(),order.end(),0);std::iota(uf.begin(),uf.end(),0);
        std::shuffle(order.begin(),order.end(),rng);
        auto root=[&](int v){while(v!=uf[v])v=uf[v]=uf[uf[v]];return v;};
        std::vector<char> scaffold(m,0),open(m,1);
        int selected=0;
        for(int e:order)if(int a=root(graph[e].a),b=root(graph[e].b);a!=b){
            uf[a]=b;scaffold[e]=1;++selected;
        }
        assert(selected==n-1);
        const auto baseline=floyd(n,graph,open),backup=floyd(n,graph,scaffold);
        std::vector<I64> demand(m);
        std::array<I64,V> weights{};
        for(int s=0;s<n;++s)weights[s]=rng()%8;
        for(int s=0;s<n;++s)for(int t=0;t<n;++t)if(s!=t&&weights[s]){
            int v=t;
            while(v!=s){
                int next=-1;
                for(int i=0;i<m;++i){
                    const auto [a,b,w]=graph[i];
                    if(v!=a&&v!=b)continue;
                    const int u=a^b^v;
                    if(baseline[s][u]+w==baseline[s][v]){
                        demand[i]+=weights[s];next=u;break;
                    }
                }
                assert(next>=0);v=next;
            }
        }
        for(int j=0;j<60;++j){
            std::fill(open.begin(),open.end(),1);
            I64 bound=0;
            int b=0;
            for(int i=0;i<m;++i)if(!scaffold[i]&&rng()%5==0){
                open[i]=0;++b;auto e=graph[i];
                bound+=demand[i]*std::max(0,backup[e.a][e.b]-e.w);
            }
            const auto actual=floyd(n,graph,open);
            I64 real=0;
            for(int a=0;a<n;++a)for(int b=0;b<n;++b){
                assert(actual[a][b]<inf&&actual[a][b]>=baseline[a][b]);
                real+=weights[a]*(actual[a][b]-baseline[a][b]);
            }
            assert(bound>=real);++tests;single+=b==1;multi+=b>1;tight+=real==bound;
        }
    }
    std::cout<<tests<<" exact all-pairs upper bound comparisons; "<<single<<" one closure, "
             <<multi<<" multiple closures, "<<tight<<" tight\n";
}
