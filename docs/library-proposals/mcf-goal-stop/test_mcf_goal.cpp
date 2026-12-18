#pragma GCC optimize("O3")
#include "mcf_base_count.hpp"
#include "mcf_goal.hpp"
#include <numeric>
#include <random>
#include <iostream>
#include <tuple>
#include <chrono>
#include <cstdlib>

struct E{int u,v,cap,cost;};
using I=long long;
// Independent small oracle, Bellman-Ford on the residual graph, no potentials.
static std::pair<int,I> oracle(int n,int src,int dst,int want,const std::vector<E>& input){
    struct Arc{int u,v,cap,cost;};
    std::vector<Arc> e;
    for(auto x:input){e.push_back({x.u,x.v,x.cap,x.cost});e.push_back({x.v,x.u,0,-x.cost});}
    int sent=0;I price=0;
    while(sent<want){
        std::vector<I> d(n,1LL<<50);std::vector<int> par(n,-1);d[src]=0;
        for(int t=0;t<n-1;++t)for(int j=0;j<int(e.size());++j){
            auto z=e[j];
            if(z.cap&&d[z.u]!=(1LL<<50)&&d[z.v]>d[z.u]+z.cost){
                d[z.v]=d[z.u]+z.cost;par[z.v]=j;
            }
        }
        if(par[dst]<0)break;
        int add=want-sent,t=0;
        for(int v=dst;v!=src;v=e[par[v]].u){assert(++t<n);add=std::min(add,e[par[v]].cap);}
        for(int v=dst;v!=src;v=e[par[v]].u){int k=par[v];e[k].cap-=add;e[k^1].cap+=add;}
        sent+=add;price+=d[dst]*add;
    }
    return {sent,price};
}
template<class M> struct Sample{ std::pair<int,I> value;double us=0;I pops=0,arcs=0; };
template<class M> Sample<M> run(int n,int s,int t,int q,const std::vector<E>& u,int halt=-1){
    const auto begin=std::chrono::steady_clock::now();
    M exec(n);for(auto z:u)exec.add_edge(z.u,z.v,z.cap,z.cost);
    int checks=0;
    const auto result=exec.flow_until(s,t,q,[&]{return halt>=0&&checks++>=halt;});
    const auto end=std::chrono::steady_clock::now();
    std::vector<int> balance(n);I total=0;
    for(int j=0;j<int(u.size());++j){
        auto x=exec.get_edge(j);
        assert(x.flow>=0&&x.flow<=u[j].cap&&x.from==u[j].u&&x.to==u[j].v);
        balance[x.from]-=x.flow;balance[x.to]+=x.flow;total+=I(x.flow)*x.cost;
    }
    for(int j=0;j<n;++j)assert(balance[j]==(j==s?-result.first:j==t?result.first:0));
    assert(total==result.second);
    Sample<M> out;out.value=result;out.us=std::chrono::duration<double,std::micro>(end-begin).count();
#ifdef MCF_GOAL_AUDIT
    out.pops=exec.popped;out.arcs=exec.scanned;
#endif
    return out;
}

int main(int argc,char** argv){
    using A=MinCostFlow<int,I>;using B=MinCostFlowGoal<int,I>;
    std::mt19937 rng(12213425);
    if(argc==1){
        int tests=0,stops=0;
        for(int k=0;k<6200;++k){
            const int n=2+rng()%12,s=rng()%n,t=(s+1+rng()%(n-1))%n,q=rng()%11;
            std::vector<E> in;
            for(int j=0,sz=rng()%(n*n+1);j<sz;++j)
                in.push_back({int(rng()%n),int(rng()%n),int(rng()%5),int(rng()%21)});
            auto a=run<A>(n,s,t,q,in).value,b=run<B>(n,s,t,q,in).value,c=oracle(n,s,t,q,in);
            assert(a==b&&b==c);
            if(k%3==0){
                const auto x=run<B>(n,s,t,q,in,rng()%6).value;
                const auto p=oracle(n,s,t,x.first,in);
                assert(x==p);++stops;
            }
            ++tests;
        }
        std::cout<<"goal-clipped min cost flow: "<<tests<<" exact independent residual oracles, "
                 <<stops<<" stoppable partial flows checked\n";return 0;
    }
    assert(argc==2||argc==3);const int num=std::atoi(argv[1]),start=argc==3?std::atoi(argv[2]):0;assert(1<=num&&num<=60&&start>=0&&start+num<=120);
    std::cout<<"trial,rows,cols,requested,cost,old_us,new_us,old_pops,new_pops,old_arcs,new_arcs\n";
    for(int i=0;i<start+num;++i){
        const int r=180+60*(i%6),b=64+18*(i%6),free=r+b,s=free+1,t=free+2;
        std::vector<std::pair<int,int>> xy(r+b);
        for(auto& [x,y]:xy)x=rng()%1024,y=rng()%1024;
        std::vector<E> edges;
        int cap=0;
        std::vector<int> oldslots;
        for(int j=0;j<b;++j){int c=1+rng()%2;cap+=c;edges.push_back({r+j,t,c,0});while(c--)oldslots.push_back(j);}
        edges.push_back({free,t,r-cap,0});
        for(int j=0;j<r;++j){
            edges.push_back({s,j,1,0});
            edges.push_back({j,free,1,0});
            std::vector<std::pair<int,int>> costs;
            for(int k=0;k<b;++k){
                const auto [x,y]=xy[j];const auto[a,v]=xy[r+k];
                costs.emplace_back((x-a)*(x-a)+(y-v)*(y-v),k);
            }
            std::partial_sort(costs.begin(),costs.begin()+16,costs.end());

            for(int k=0;k<16;++k){auto [w,b]=costs[k];edges.push_back({j,r+b,1,w}); }
            if(j<cap){
                auto it=std::find_if(costs.begin(),costs.end(),[&](auto z){return z.second==oldslots[j];});
                assert(it!=costs.end());
                if(it>=costs.begin()+16)edges.push_back({j,r+oldslots[j],1,it->first});
            }
        }
        if(i<start)continue;
        Sample<A> x;Sample<B> y;
        if(i%2)y=run<B>(t+1,s,t,r,edges),x=run<A>(t+1,s,t,r,edges);
        else x=run<A>(t+1,s,t,r,edges),y=run<B>(t+1,s,t,r,edges);
        assert(x.value==y.value&&y.value.first==r);
        std::cout<<i<<','<<r<<','<<b<<','<<x.value.first<<','<<x.value.second
            <<','<<x.us<<','<<y.us<<','<<x.pops<<','<<y.pops<<','<<x.arcs<<','<<y.arcs<<'\n';
    }
}
