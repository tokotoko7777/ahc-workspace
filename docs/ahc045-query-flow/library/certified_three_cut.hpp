#pragma once
// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-query-flow
// MIT. A fixed-quota three-piece rearrangement certified by one MST reply.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <span>
#include <tuple>
#include <utility>
#include <vector>
namespace ahc_three_cut {
struct Choice {
    int a=-1,b=-1;
    std::array<unsigned,3> mask{};
};
inline Choice choose(std::span<const std::pair<int,int>> tree,
                  const std::array<unsigned,3>& old,std::span<const float> key) {
    int n=tree.size()+1;
    assert(3<=n&&n<=15&&tree.size()==key.size());
    const unsigned total=(1U<<n)-1;
    assert((old[0]|old[1]|old[2])==total&&std::popcount(old[0])+std::popcount(old[1])+std::popcount(old[2])==n);
    int which[15],degree[15]{},q[3]{},id[14]{};
    std::array<std::array<std::pair<int,int>,15>,15> adj;
    std::array<unsigned,14> cut{};
    for(int i=0;i<n;++i)for(int j=0;j<3;++j)if(old[j]>>i&1U){which[i]=j;++q[j];}
    for(int j=0;j<n-1;++j){
        auto [a,b]=tree[j];assert(0<=a&&a<n&&0<=b&&b<n&&a!=b);
        adj[a][degree[a]++]={b,j};adj[b][degree[b]++]={a,j};
        const int x=which[a],y=which[b];
        if(x!=y)id[j]=1<<(x+y-1);
    }
    auto dfs=[&](auto&& self,int a,int p)->unsigned{
        unsigned s=1U<<a;
        for(int i=0;i<degree[a];++i){
            auto [b,j]=adj[a][i];if(b==p)continue;
            cut[j]=self(self,b,a);s|=cut[j];
        }
        return s;
    };
    const unsigned seen=dfs(dfs,0,-1);assert(seen==total);
    Choice best;float rank=-1;int closeness=-1;
    for(int i=0;i<n-1;++i)if(id[i])for(int j=0;j<i;++j)if(id[j]&&id[j]!=id[i]){
        const unsigned x=cut[i],y=cut[j],z=x&y;
        std::array<unsigned,3> cc;
        if(!z)cc={x,y,total^x^y};
        else if(z==x)cc={x,y^x,total^y};
        else {assert(z==y);cc={y,x^y,total^x};}
        int have[3];for(int i=0;i<3;++i)have[i]=std::popcount(cc[i]);
        const float v=key[i]+key[j];
        if(best.a>=0&&v<rank)continue;
        int perm[3]{0,1,2};
        do{
            if(have[perm[0]]!=q[0]||have[perm[1]]!=q[1]||have[perm[2]]!=q[2])continue;
            std::array<unsigned,3> s{cc[perm[0]],cc[perm[1]],cc[perm[2]]};
            if(s==old)continue;
            const int order=std::popcount(s[0]&old[0])+std::popcount(s[1]&old[1])+std::popcount(s[2]&old[2]);
            if(best.a<0||v>rank||(v==rank&&order>closeness)){rank=v;closeness=order;best={j,i,s};}
        }while(std::next_permutation(perm,perm+3));
    }
    return best;
}
} // namespace ahc_three_cut
