#pragma GCC optimize("O3")
#include "tree_quota_cut.hpp"
#include <cassert>
#include <iostream>
#include <vector>
#include <span>
#include <algorithm>
// Three branches of lengths 4, 3, 5. The middle branch is behind the
// expensive edge. A fixed DFS order cannot cut its internal interval out
// as one of two contiguous ranges while preserving the other range.
int main(){
    using namespace std;
    const vector<int> parent{-1,0,1,2,3,0,5,6,0,8,9,10,11};
    vector<double> w(parent.size(),1);w[0]=0;w[5]=100;
    const vector<int> quota{3,10};
    const auto answer=tree_quota_cut::solve(parent,w,quota);
    assert(answer.feasible()&&answer.cost==11);
    for(int i=0;i<(int)parent.size();++i)
        assert(answer.group[i]==(i>=5&&i<=7?0:1));
    const int n=parent.size();
    vector<vector<int>> dist(n,vector<int>(n,100000));
    for(int i=0;i<n;++i)dist[i][i]=0;
    for(int i=1;i<n;++i)dist[i][parent[i]]=dist[parent[i]][i]=int(w[i]);
    for(int k=0;k<n;++k)for(int i=0;i<n;++i)for(int j=0;j<n;++j)
        dist[i][j]=min(dist[i][j],dist[i][k]+dist[k][j]);
    auto mst=[&](int a,int b){
        vector<int> d(b-a,100001);vector<bool> used(b-a);
        d[0]=0;int sum=0;
        for(int step=a;step<b;++step){
            int u=-1;
            for(int i=a;i<b;++i)if(!used[i-a]&&(u<0||d[i-a]<d[u-a]))u=i;
            sum+=d[u-a];used[u-a]=true;
            for(int i=a;i<b;++i)if(!used[i-a])d[i-a]=min(d[i-a],dist[u][i]);
        }
        return sum;
    };
    const int sequential=min(mst(0,3)+mst(3,n),mst(0,10)+mst(10,n));
    assert(sequential>answer.cost);
    cout<<"tree_cut="<<answer.cost<<" fixed-dfs="<<sequential<<" states="<<answer.states<<'\n';
}

