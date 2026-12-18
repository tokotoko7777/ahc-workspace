// https://github.com/tokotoko7777/ahc-workspace
#ifndef AHC_WORKSPACE_TREE_QUOTA_CUT_HPP
#define AHC_WORKSPACE_TREE_QUOTA_CUT_HPP
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <vector>

namespace tree_quota_cut {
struct Result {
    double cost=std::numeric_limits<double>::infinity();
    std::vector<int> group;
    int states=0;
    std::int64_t visited=0;
    bool feasible()const{return !group.empty();}
};

// Weighted tree on vertices [0,n), with parent[r]=-1 and weight[v]
// for the edge to its parent. Minimize total weight of kept edges among
// partitions into connected components of the labeled sizes. Labels
// with identical size share states; positive finite edge weights are
// not needed (any finite weights work). Limit k so states stay small.
//
// For a node after some child subtrees, the size of its open component
// is (# vertices processed) - sum of already closed group quotas.
// So a state only records how many of each distinct size are closed.
inline Result solve(std::span<const int> parent,std::span<const double> weight,
                    std::span<const int> quotas) {
    int n=parent.size(),k=quotas.size();
    assert(n>0&&parent.size()==weight.size()&&1<=k&&k<=6);
    assert(std::accumulate(quotas.begin(),quotas.end(),0)==n);
    Result ans;
    std::vector<int> kinds;
    for(int z:quotas){assert(z>=1);kinds.push_back(z);}
    std::sort(kinds.begin(),kinds.end());
    kinds.erase(std::unique(kinds.begin(),kinds.end()),kinds.end());
    int d=kinds.size(),K=1,root=-1;
    std::vector<int> radix(d),stride(d);
    std::vector<std::vector<int>> ids(d);
    for(int i=0;i<k;++i){
        int u=std::lower_bound(kinds.begin(),kinds.end(),quotas[i])-kinds.begin();
        ids[u].push_back(i);
    }
    for(int j=0;j<d;++j)stride[j]=K,radix[j]=ids[j].size()+1,K*=radix[j];
    assert(K<=(1<<k));
    ans.states=K;
    std::vector<std::vector<int>> children(n);
    for(int a=0;a<n;++a){
        if(parent[a]<0){assert(root<0);root=a;}
        else {assert(0<=parent[a]&&parent[a]<n&&parent[a]!=a);children[parent[a]].push_back(a);}
    }
    assert(root>=0);
    std::vector<int> order{root};
    for(int k=0;k<int(order.size());++k)for(int v:children[order[k]])order.push_back(v);
    assert(int(order.size())==n);
    std::vector<int> sum(K),max_free(K);
    std::vector<unsigned char> cnt(K*d);
    for(int a=0;a<K;++a){
        for(int i=0;i<d;++i){
            int x=(a/stride[i])%radix[i];cnt[a*d+i]=x;sum[a]+=x*kinds[i];
            if(x+1<radix[i])max_free[a]=kinds[i];
        }
    }
    std::vector<std::vector<int>> compat(K);
    for(int a=0;a<K;++a)for(int b=0;b<K-a;++b){
        bool ok=true;for(int i=0;i<d;++i)if(cnt[a*d+i]+cnt[b*d+i]>=radix[i]){ok=false;break;}
        if(ok)compat[a].push_back(b);
    }
    const double inf=std::numeric_limits<double>::infinity();
    struct Choice {int left=-1,right=-1,close=-2;};
    std::vector<double> dp(n*K,inf),next(K);
    std::vector<Choice> tape((n-1)*K);
    std::vector<int> off(n),sz(n,1);int offset=0;
    for(int u=0;u<n;++u){off[u]=offset;offset+=children[u].size();}
    for(int b=n-1;b>=0;--b){
        int u=order[b],used=1;double* row=&dp[u*K];row[0]=0;
        for(int j=0;j<int(children[u].size());++j){
            int v=children[u][j];
            const auto* dr=&dp[v*K];
            std::fill(next.begin(),next.end(),inf);
            auto* back=&tape[(off[u]+j)*K];
            auto save=[&](int slot,double c,int a,int b,int clos){
                if(c<next[slot])next[slot]=c,back[slot]={a,b,clos};
            };
            for(int a=0;a<K;++a)if(row[a]<inf)
                for(int b:compat[a])if(dr[b]<inf){
                    ++ans.visited;
                    const int s=a+b,opens=used+sz[v]-sum[s];
                    assert(opens>=2);
                    const double c=row[a]+dr[b]; 
                    if(opens<=max_free[s])save(s,c+weight[v],a,b,-1);
                    const int size=sz[v]-sum[b];
                    const auto it=std::lower_bound(kinds.begin(),kinds.end(),size);
                    if(it!=kinds.end()&&*it==size){
                        const int t=it-kinds.begin(),target=s+stride[t];
                        if(cnt[s*d+t]+1<radix[t]&&used-sum[a]<=max_free[target]){
                            save(target,c,a,b,t);
                        }
                    }
                }
            std::copy(next.begin(),next.end(),row);used+=sz[v];
        }
        sz[u]=used;
    }
    int closed=-1,kind=-1;
    for(int t=0;t<d;++t){
        const int a=K-1-stride[t];
        if(dp[root*K+a]<ans.cost)ans.cost=dp[root*K+a],closed=a,kind=t;
    }
    if(kind<0)return ans;
    ans.group.assign(n,-1);
    std::vector<int> at(d);
    auto label=[&](int t){assert(at[t]<(int)ids[t].size());return ids[t][at[t]++];};
    auto dfs=[&](auto&& self,int u,int a,int h)->void{
        ans.group[u]=h;
        for(int j=int(children[u].size())-1;j>=0;--j){
            auto ch=tape[(off[u]+j)*K+a];assert(ch.left>=0&&ch.right>=0&&ch.close>=-1);
            self(self,children[u][j],ch.right,ch.close>=0?label(ch.close):h);
            a=ch.left;
        }
        assert(a==0);
    };
    dfs(dfs,root,closed,label(kind));
    return ans;
}
} // namespace tree_quota_cut
#endif

