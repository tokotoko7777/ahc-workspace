#include "../library/monotone-shortest-route.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <deque>
#include <iostream>
#include <random>
#include <vector>

// Independent direction order: a forward BFS records the first step of the
// first discovered shortest route. No backward cached distances are reused.
static int first(const std::vector<std::vector<int>>& g,
                 const std::vector<unsigned char>& block, int s,int t) {
    if(block[s]||block[t])return -1;
    if(s==t)return s;
    std::vector<int> inherited(g.size(),-1);
    std::deque<int> q{s};inherited[s]=s;
    while(!q.empty()) {
        const int v=q.front();q.pop_front();
        for(int u:g[v])if(!block[u]&&inherited[u]<0){
            inherited[u]=v==s?u:inherited[v];
            if(u==t)return inherited[u];
            q.push_back(u);
        }
    }
    return -1;
}
int main(){
    const std::vector<std::vector<int>> diamond{{2,1},{0,3},{0,3},{1,2,4},{3}};
    ahc::MonotoneShortestRoute m(5);
    assert(m.next(diamond,0,4)==2);
    assert(m.rebuilds()==1);
    m.block(1); // Off the canonical path.
    assert(m.next(diamond,0,4)==2 && m.rebuilds()==1);
    assert(m.next(diamond,2,4)==3 && m.next(diamond,2,4)==3);
    m.block(0); // Behind the current vertex.
    assert(m.next(diamond,2,4)==3 && m.rebuilds()==1);
    m.block(3);
    assert(m.next(diamond,2,4)==-1 && m.rebuilds()==2);
    assert(m.next(diamond,3,3)==-1);
    m.reset();
    assert(m.next(diamond,4,4)==4 && m.rebuilds()==0);
    assert(m.next(diamond,0,4)==2);
    m.block(2);
    assert(m.next(diamond,0,4)==1); // Old tie-break can no longer win.

    std::mt19937 rng(13372681);
    std::uint64_t cached=0, rebuilt=0, verified=0;
    for(int sample=0;sample<1200;++sample){
        const int n=6+int(rng()%58);
        std::vector<std::vector<int>> g(n);
        std::vector<unsigned char> block(n);
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)if(rng()%100<unsigned(4+sample%46)){
            g[i].push_back(j);g[j].push_back(i);
        }
        for(auto& v:g)std::shuffle(v.begin(),v.end(),rng);
        ahc::MonotoneShortestRoute route(n);
        int s=rng()%n,t=rng()%n;
        for(int turn=0;turn<240;++turn){
            const int action=rng()%24;
            if(action==0){
                rebuilt+=route.rebuilds();cached+=route.cache_queries();
                route.reset();std::fill(block.begin(),block.end(),0);
            }
            if(action>=1&&action<=5){
                int v=rng()%n;
                route.block(v);block[v]=1;
            }
            if(action==6||action==7||s==t)t=rng()%n;
            if(action==8||action==9||block[s])s=rng()%n;
            const int got=route.next(g,s,t);
            assert(got==first(g,block,s,t));
            if(action==10)assert(route.next(g,s,t)==got);
            ++verified;
            if(got>=0&&action!=11)s=got;
        }
        rebuilt+=route.rebuilds();cached+=route.cache_queries();
    }
    assert(cached>10000 && rebuilt>10000);
    std::cout<<"queries "<<verified<<", cached "<<cached<<", rebuilt "<<rebuilt<<'\n';
}
