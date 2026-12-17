#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../proposal/region_mst_dp.hpp"
using namespace std;
int main(){
    mt19937 r(3250439);int64_t ntest=0;
    for(int iter=0;iter<650;++iter){
        int n=3+r()%9;int W[16][16]{};
        for(int i=0;i<n;++i)for(int j=0;j<i;++j)W[i][j]=W[j][i]=int(r()%31)-12;
        const unsigned top=1u<<n;
        auto got=quota_region::all_subset_msts(n,[&](int a,int b){return W[a][b];});
        for(unsigned s=1;s<top;++s){
            ++ntest;
            vector<tuple<int,int,int>> E;
            for(int i=0;i<n;++i)if(s>>i&1)for(int j=0;j<i;++j)if(s>>j&1)E.emplace_back(W[i][j],i,j);
            sort(E.begin(),E.end());
            int p[16],value=0;iota(p,p+n,0);
            auto root=[&](int a){while(p[a]!=a)a=p[a];return a;};
            for(auto [w,a,b]:E){a=root(a);b=root(b);if(a!=b)p[a]=b,value+=w;}
            assert(got[s]==value);
        }
        int a=1+r()%(n-2),b=1+r()%(n-a-1);int k[3]{a,b,n-a-b};
        auto P=quota_region::exact_masks(n,k,got);
        double brute=1e9;
        const unsigned full=top-1;
        for(unsigned i=1;i<full;++i)if(popcount(i)==a){
            unsigned u=full^i;
            for(unsigned j=u;j;j=(j-1)&u)if(popcount(j)==b)brute=min(brute,got[i]+got[j]+got[u^j]);
        }
        assert(P.score==brute);
        unsigned union0=0;
        for(int i=0;i<3;++i){assert(!(union0&P.masks[i])&&popcount(P.masks[i])==k[i]);union0|=P.masks[i];}
        assert(union0==full);
        auto price=[&](int s,int l){return got[((1u<<l)-1)<<s];};
        auto D=quota_region::ordered(k,price);
        int p[3]{0,1,2};brute=1e9;
        do {double t=0;int s=0;for(int i:p){t+=price(s,k[i]);s+=k[i];}brute=min(brute,t);}while(next_permutation(p,p+3));
        assert(D.score==brute);
        double roll=0;int s=0;
        for(int i=0;i<3;++i){roll+=price(s,k[D.slots[i]]);s+=k[D.slots[i]];}
        assert(roll==brute);
    }
    cout<<ntest<<" exact subset MSTs against Kruskal; 650 arbitrary region partitions and 650 order DPs against brute force\n";
}
