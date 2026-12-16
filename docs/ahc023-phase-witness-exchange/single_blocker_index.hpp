
#ifndef AHC_SINGLE_BLOCKER_INDEX_HPP
#define AHC_SINGLE_BLOCKER_INDEX_HPP
#include <algorithm>
#include <cassert>
#include <vector>
namespace one_gate {
// A support group of zero means ANY (already reachable). A support group of
// one means impossible with one removal. Other groups contain sorted item IDs.
// Nodes are closed by at most one item. Removing item g opens its closed nodes;
// for this problem a crop occupies only one cell, per phase. Consequently each
// distinct nonnegative item ID must occur at most once in a graph.
struct Atlas {
    std::vector<int> group;
    std::vector<std::vector<int>> ids;
    Atlas()=default;
    Atlas(const std::vector<std::vector<int>>& graph,int root,const std::vector<int>& owner)
        :group(graph.size(),-1),ids(2) {
        const int n=group.size();
        assert(n==int(owner.size()));
        std::vector<int> q(n);
        auto explore=[&](int u,int mark){
            int len=1;q[0]=u;group[u]=mark;
            for(int j=0;j<len;++j)for(int v:graph[q[j]])if(group[v]<0&&owner[v]<0)
                q[len++]=v,group[v]=mark;
        };
        if(owner[root]<0)explore(root,0);
        for(int u=0;u<n;++u)if(owner[u]<0&&group[u]<0){
            const int p=ids.size();ids.emplace_back();explore(u,p);
        }
        for(int u=0;u<n;++u)if(owner[u]>=0){
            bool exterior=u==root;
            for(int v:graph[u])exterior|=group[v]==0;
            if(!exterior){group[u]=1;continue;}
            for(int v:graph[u])if(owner[v]<0&&group[v]>1)ids[group[v]].push_back(owner[u]);
            group[u]=ids.size();ids.push_back({owner[u]});
        }
        for(auto& e:ids){std::sort(e.begin(),e.end());e.erase(std::unique(e.begin(),e.end()),e.end());}
    }
    bool supports(int v,int id) const {
        if(group[v]==0)return true;
        const auto& r=ids[group[v]];
        return std::binary_search(r.begin(),r.end(),id);
    }
    template<class F> void common(int v,const Atlas& other,F&& fn) const {
        const int a=group[v],b=other.group[v];
        if(a==1||b==1||(a==0&&b==0))return;
        const auto& x=ids[a];const auto& y=other.ids[b];
        if(!a){for(int q:y)fn(q);return;}
        if(!b){for(int q:x)fn(q);return;}
        int i=0,j=0;
        while(i<int(x.size())&&j<int(y.size())){
            if(x[i]<y[j])++i;else if(y[j]<x[i])++j;
            else {fn(x[i]);++i;++j;}
        }
    }
};
} // namespace one_gate
#endif
