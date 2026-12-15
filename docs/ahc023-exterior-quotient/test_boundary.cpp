#pragma GCC optimize("O3")
#include "boundary.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <random>
#include <set>
using namespace std;
struct Fixture {
    vector<vector<int>> adj;
    vector<int> local,region;
    int root,n;
    vector<unsigned char> w[2],d[2];
};
Fixture get(mt19937& r,bool grid){
    const int W=grid?20:5, H=grid?20:5, N=W*H;
    Fixture a; a.n=N;a.root=(r()%H)*W;
    a.adj.resize(N);a.local.assign(N,-1);
    auto edge=[&](int v,int u){a.adj[v].push_back(u),a.adj[u].push_back(v);};
    for(int i=0;i<N;++i){
        if(i%W+1<W&&r()%5)edge(i,i+1);
        if(i+W<N&&r()%4)edge(i,i+W);
    }
    a.region={int(r()%N)};a.local[a.region.front()]=0;
    int want=1+r()%20;
    for(int i=0;i<(int)a.region.size()&&(int)a.region.size()<want;++i)
        for(int u:a.adj[a.region[i]])if(a.local[u]<0){
            a.local[u]=a.region.size();a.region.push_back(u);
            if((int)a.region.size()==want)break;
        }
    for(int p=0;p<2;++p)for(int i=0;i<N;++i){
        a.w[p].push_back(p==0?r()%4==0:a.w[0][i]);
        a.d[p].push_back(!a.w[p][i]&&r()%9==0);
    }
    return a;
}
vector<char> dfs(const Fixture& a,const vector<unsigned char>& wall,int removed=-1){
    vector<char> ok(a.n);
    if(a.root==removed||wall[a.root])return ok;
    vector<int> q{a.root};
    ok[a.root]=true;
    for(int i=0;i<(int)q.size();++i)for(int u:a.adj[q[i]])
        if(u!=removed&&!wall[u]&&!ok[u])ok[u]=true,q.push_back(u);
    return ok;
}
void check(const Fixture& a,int p,const boundary::Frame& f){
    const auto live=dfs(a,a.w[p]);
    bool v=true;
    for(int i=0;i<a.n;++i)if(a.d[p][i]&&!live[i])v=false;
    assert(v==f.valid());
    for(int x:a.region){
        int k=a.local[x];
        assert(bool(f.live&boundary::bit(k))==bool(live[x]));
        bool expected=false;
        if(live[x]){
            const auto after=dfs(a,a.w[p],x);
            for(int u=0;u<a.n;++u)if(live[u]&&a.d[p][u]&&!after[u])expected=true;
        }
        assert(bool(f.bad&boundary::bit(k))==expected);
    }
}
int main(){
    mt19937 rng(5023607);
    int tot=0;long long bits=0;
    for(int j=0;j<4200;++j){
        auto a=get(rng,j%5==0);
        for(int p=0;p<2;++p){
            boundary::Frame f;
            f.init(a.adj,a.root,a.region,a.local,a.w[p],a.d[p]);f.refresh();
            check(a,p,f);
            bits+=a.region.size();++tot;
        }
    }
    for(int j=0;j<3200;++j){
        auto a=get(rng,j%5==0);
        boundary::Frame x,y;
        int m[512];
        x.init(a.adj,a.root,a.region,a.local,a.w[0],a.d[0],m);
        y=x;y.retarget(a.d[1],m);
        x.refreshPair(y);check(a,0,x);check(a,1,y);
    }
    cout<<"3200 paired-month topologies and 6400 demand phases agree with full replay.\n";
    cout<<tot<<" independent quotient graphs match full reachability and "<<bits<<" articulation/demand deletions\n";
}
