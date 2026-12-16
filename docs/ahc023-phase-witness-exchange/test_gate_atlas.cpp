
#include "single_blocker_index.hpp"
#include <iostream>
#include <random>
#include <array>
#include <set>
int main() {
    std::mt19937 r(20261216);
    int tested=0,singular=0,falseIndependent=0;
    for(int run=0;run<240;++run){
        int H=4+r()%6,W=4+r()%6,N=H*W,root=r()%N;
        std::vector<std::vector<int>> g(N);
        auto edge=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int i=0;i<N;++i){if(i%W+1<W&&r()%5)edge(i,i+1);if(i/W+1<H&&r()%5)edge(i,i+W);}
        std::array<std::vector<int>,2> owner;
        std::array<std::vector<std::vector<char>>,2> bfs;
        for(int day=0;day<2;++day){
            owner[day].assign(N,-1);
            for(int z=0;z<N;++z)if(r()%3==0)owner[day][z]=z;
            bfs[day].clear();
            for(int k=-1;k<N;++k){
                std::vector<char> seen(N);
                std::vector<int> q;
                auto allowed=[&](int p){return owner[day][p]<0||owner[day][p]==k;};
                if(allowed(root))q.push_back(root),seen[root]=1;
                for(int i=0;i<int(q.size());++i)for(int v:g[q[i]])if(!seen[v]&&allowed(v))q.push_back(v),seen[v]=1;
                bfs[day].push_back(std::move(seen));
            }
        }
        one_gate::Atlas a(g,root,owner[0]),b(g,root,owner[1]);
        for(int v=0;v<N;++v){
            std::set<int> found;
            a.common(v,b,[&](int x){found.insert(x);});
            bool w0=0,w1=0,bothAlready=bfs[0][0][v]&&bfs[1][0][v],possible=0;
            for(int k=0;k<N;++k){
                const bool k0=bfs[0][k+1][v],k1=bfs[1][k+1][v];w0|=k0;w1|=k1;possible|=k0&&k1;
                assert(a.supports(v,k)==k0&&b.supports(v,k)==k1);
                assert(bool(found.count(k))==(k0&&k1&&!bothAlready));
                singular+=2;
            }
            falseIndependent+=w0&&w1&&!possible;
            ++tested;
        }
    }
    std::cout<<tested<<" targets / "<<singular<<" per-phase checks; "<<falseIndependent<<" false cross-phase independent approvals\n";
}
