#pragma GCC optimize("O3")
#include "tree_quota_cut.hpp"
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <random>
#include <tuple>
using namespace std;
using tree_quota_cut::solve;
double reference(const vector<int>& p,const vector<double>& w,const vector<int>& q){
    auto target=q;sort(target.begin(),target.end());
    int n=p.size(),k=q.size();int idx=0;
    vector<int> e;
    int rt=-1;
    for(int i=0;i<n;++i)if(p[i]>=0)e.push_back(i);else rt=i;
    double ans=numeric_limits<double>::infinity();
    for(unsigned S=0;S<(1u<<(n-1));++S)if(std::popcount(S)==k-1){
        vector<int> root(n,-1);
        auto f=[&](auto&& self,int u)->int{
            return root[u]<0?u:root[u]=self(self,root[u]);
        };
        double s=0;
        for(int j=0;j<n-1;++j)if(!(S>>j&1u)){
            int v=e[j],a=f(f,v),b=f(f,p[v]);root[b]=a;s+=w[v];
        }
        vector<int> c(n);
        for(int u=0;u<n;++u)++c[f(f,u)];
        c.erase(remove(c.begin(),c.end(),0),c.end());sort(c.begin(),c.end());
        if(c==target)ans=min(ans,s);
    }
    return ans;
}
void check(const vector<int>& p,const vector<double>& w,const vector<int>& q){
    const auto d=solve(p,w,q);
    const auto r=reference(p,w,q);
    assert(d.cost==r);
    if(!d.feasible()){assert(isinf(d.cost));return;}
    vector<int> sz(q.size()),edge(q.size());
    double x=0;
    for(int i=0;i<(int)p.size();++i){
        const int u=d.group[i];++sz[u];
        if(p[i]>=0&&d.group[p[i]]==u)++edge[u],x+=w[i];
    }
    assert(d.cost==x&&sz==q);
    for(int i=0;i<(int)q.size();++i)assert(edge[i]+1==sz[i]);
}
int main(){
    mt19937 rng(6345771);
    int total=0,valid=0;
    for(int t=0;t<6000;++t){
        int n=1+rng()%12,k=1+rng()%min(6,n);
        vector<int> p(n,-1),perm(n),q(k,1);
        vector<double> w(n);
        std::iota(perm.begin(),perm.end(),0);
        shuffle(perm.begin(),perm.end(),rng);
        for(int i=1;i<n;++i)p[perm[i]]=perm[rng()%i],w[perm[i]]=double(int(rng()%31)-14);
        for(int i=k;i<n;++i)++q[rng()%k];
        check(p,w,q);++total;valid+=solve(p,w,q).feasible();
    }
    const vector<int> p{-1,0,0,0,1,2,3,4,5,6,7,8};
    const vector<double> w{0,3,11,5,3,7,15,8,4,0,9,2};
    auto s=solve(p,w,vector<int>{3,3,3,3});
    assert(s.states==5);
    std::cout<<total<<' '<<valid<<' '<<s.states<<'\n';
}

