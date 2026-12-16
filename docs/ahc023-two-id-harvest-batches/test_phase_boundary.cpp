#pragma GCC optimize("O3")
#include "phase_boundary.hpp"
#include <random>
#include <iostream>
#include <numeric>
using namespace std;
int main(){
    mt19937 rng(5272371);
    int64_t queries=0;
    for(int i=0;i<7800;++i){
        const int H=2+rng()%5,W=2+rng()%5,N=H*W,root=rng()%N;
        vector<vector<int>> g(N);
        auto edge=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int v=0;v<N;++v){
            if(v%W+1<W&&rng()%5)edge(v,v+1);
            if(v/W+1<H&&rng()%5)edge(v,v+W);
        }
        vector<int> managed(N);iota(managed.begin(),managed.end(),0);shuffle(managed.begin(),managed.end(),rng);
        const int K=1+rng()%min(8,N);managed.resize(K);
        vector<char> closed(N),p(N),h(N);
        for(int v=0;v<N;++v){closed[v]=rng()%3==0;p[v]=rng()%9==0;h[v]=rng()%9==0;}
        ahc_phase::Boundary phase(g,root,managed,closed,p,h);
        for(unsigned mask=0;mask<(1u<<K);++mask){
            auto real=closed;
            for(int j=0;j<K;++j)if(mask>>j&1)real[managed[j]]=1;
            bool seen[36]{};int q[36],len=0;
            if(!real[root])q[len++]=root,seen[root]=true;
            for(int j=0;j<len;++j)for(int w:g[q[j]])if(!real[w]&&!seen[w])seen[w]=true,q[len++]=w;
            unsigned found=0;
            bool ok=true;
            for(int v=0;v<N;++v)if((p[v]||h[v])&&!seen[v])ok=false;
            for(int j=0;j<K;++j)if(seen[managed[j]])found|=1u<<j;
            auto a=phase.solve(mask);
            assert(a.reach==found&&a.ok==ok);
            ++queries;
        }
    }
    cout<<"exact set-closure quotient "<<queries<<" BFS queries\n";
}
