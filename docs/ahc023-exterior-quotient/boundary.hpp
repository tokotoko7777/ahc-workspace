#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>
#include <utility>
namespace boundary {
using Bits=std::uint64_t;
inline Bits bit(int x){return Bits(1)<<x;}
// At most 20 cells in a connected grid region, with at most 42 outward
// incidences and one additional root component. Local cells and open outside
// components sharing a border fit in one word.
struct Frame {
    std::array<Bits,64> to{};
    Bits wall=0,demand=0,live=0,bad=0;
    int count=0,root=-1;
    bool ok=true;
    void init(const std::vector<std::vector<int>>& graph,int start,
            const std::vector<int>& region,const std::vector<int>& local,
            const std::vector<unsigned char>& closed,const std::vector<unsigned char>& required,int* project=nullptr) {
        count=region.size();root=local[start];ok=true;
        to.fill(0);wall=demand=0;
        if(project)std::fill_n(project,graph.size(),-1);
        for(int i=0;i<count;++i){
            int u=region[i];if(project)project[u]=i;
            if(closed[u])wall|=bit(i);
            if(required[u])demand|=bit(i);
            for(int v:graph[u])if(local[v]>=0)to[i]|=bit(local[v]);
        }
        int n=graph.size();
        unsigned char visit[512]{};
        int q[512];
        assert(n<=512&&count<=20);
        for(int u=0;u<n;++u){
            if(local[u]>=0||closed[u]||visit[u])continue;
            bool isRoot=false,target=false;
            Bits ports=0;int tail=1;visit[u]=1;q[0]=u;
            for(int i=0;i<tail;++i){
                int v=q[i];
                isRoot|=(v==start);
                target|=required[v];
                for(int w:graph[v]){
                    if(local[w]>=0)ports|=bit(local[w]);
                    else if(!closed[w]&&!visit[w])visit[w]=1,q[tail++]=w;
                }
            }
            if(!ports&&!isRoot){
                if(target)ok=false; // a required exterior component has no route to the root
                continue;
            }
            assert(count<64);
            int v=count++;
            if(project)for(int i=0;i<tail;++i)project[q[i]]=v;
            if(isRoot)root=v;
            if(target)demand|=bit(v);
            to[v]=ports;
            for(;ports;ports&=ports-1)to[std::countr_zero(ports)]|=bit(v);
        }
    }
    void retarget(const std::vector<unsigned char>& required,const int* project){
        demand=0;ok=true;
        for(int i=0;i<(int)required.size();++i)if(required[i]){
            if(project[i]<0)ok=false;
            else demand|=bit(project[i]);
        }
    }
    std::pair<int,int> both(int v,int parent,int* seen,int* low,int& stamp,Frame& other){
        seen[v]=low[v]=++stamp;live|=bit(v);
        int a=(demand&bit(v))!=0,b=(other.demand&bit(v))!=0;
        if(a)bad|=bit(v);
        if(b)other.bad|=bit(v);
        Bits next=to[v]&~wall;
        while(next){
            int u=std::countr_zero(next);next&=next-1;
            if(u==parent)continue;
            if(seen[u]){low[v]=std::min(low[v],seen[u]);continue;}
            const auto [v0,v1]=both(u,v,seen,low,stamp,other);
            low[v]=std::min(low[v],low[u]);
            if(low[u]>=seen[v]){
                if(v0)bad|=bit(v);
                if(v1)other.bad|=bit(v);
            }
            a+=v0;b+=v1;
        }
        return {a,b};
    }
    void refreshPair(Frame& other){
        assert(root==other.root&&wall==other.wall);
        live=bad=other.live=other.bad=0;
        if(root<0||(wall&bit(root)))return;
        int seen[64]{},low[64],stamp=0;
        both(root,-1,seen,low,stamp,other);
        other.live=live;
    }
    int dfs(int v,int parent,int* seen,int* low,int& stamp){
        seen[v]=low[v]=++stamp;live|=bit(v);
        int k=(demand&bit(v))!=0;
        if(k)bad|=bit(v);
        Bits next=to[v]&~wall;
        while(next){
            int u=std::countr_zero(next);next&=next-1;
            if(u==parent)continue;
            if(seen[u]){low[v]=std::min(low[v],seen[u]);continue;}
            const int targets=dfs(u,v,seen,low,stamp);
            low[v]=std::min(low[v],low[u]);
            if(targets&&low[u]>=seen[v])bad|=bit(v);
            k+=targets;
        }
        return k;
    }
    void refresh(){
        live=bad=0;
        if(root<0||(wall&bit(root)))return;
        int seen[64]{},low[64],stamp=0;
        dfs(root,-1,seen,low,stamp);
    }
    bool valid()const{return ok&&!(demand&~live);}
};
}
