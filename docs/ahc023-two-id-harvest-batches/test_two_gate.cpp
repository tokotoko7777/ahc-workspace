#pragma GCC optimize("O3")
#include "two_gate_atlas.hpp"
#include <algorithm>
#include <random>
#include <iostream>
using namespace std;
int main(){
    mt19937 rng(317751);
    uint64_t total=0,covers=0;
    for(int j=0;j<4200;++j){
        const int W=2+rng()%5,H=2+rng()%5,N=W*H;
        vector<vector<int>> g(N);
        auto edge=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int v=0;v<N;++v){
            if(v%W+1<W&&(v<W||rng()%4))edge(v,v+1);
            if(v/W+1<H&&(v%W==0||rng()%4))edge(v,v+W);
        }
        vector<int> state(N,-1),idCell(N);
        for(int v=0;v<N;++v)if(rng()%2)state[v]=v;
        iota(idCell.begin(),idCell.end(),0);
        const int root=rng()%N;
        ahc_two_gate::Atlas atlas(g,root,state);
        for(int i=-1;i<N;++i)for(int k=i;k<N;++k){
            bool see[36]{};int q[36],sz=0;
            auto can=[&](int v){return state[v]<0||state[v]==i||state[v]==k;};
            if(can(root))q[sz++]=root,see[root]=true;
            for(int z=0;z<sz;++z)for(int v:g[q[z]])if(!see[v]&&can(v))q[sz++]=v,see[v]=true;
            for(int v=0;v<N;++v){
                assert(atlas.reaches(v,i,k,idCell)==see[v]);++total;
                const auto& p=atlas.route(v);
                bool enough=p.free||binary_search(p.single.begin(),p.single.end(),i)||
                    binary_search(p.single.begin(),p.single.end(),k)||
                    binary_search(p.chain.begin(),p.chain.end(),make_pair(i,k));
                assert(enough==see[v]);++covers;
            }
        }
    }
    cout<<"BFS exact "<<total<<", emitted witnesses "<<covers<<"\n";
}
