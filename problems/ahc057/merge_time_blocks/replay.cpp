#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
int main(int argc,char** argv){
    if(argc!=3)return 2;
    ifstream in(argv[1]),out(argv[2]);
    int n,T,m,k,L;assert(in>>n>>T>>m>>k>>L);
    vector<double> x(n),y(n),vx(n),vy(n);
    for(int i=0;i<n;++i)assert(in>>x[i]>>y[i]>>vx[i]>>vy[i]);
    vector<array<int,3>> act;int t,a,b;
    while(out>>t>>a>>b){
        assert(0<=t&&t<T&&0<=a&&a<n&&0<=b&&b<n&&a!=b);
        act.push_back({t,a,b});
    }
    out.clear();string rest;assert(!(out>>rest));
    assert(int(act.size())==n-m);
    // Input output order is irrelevant between timestamps. Stable handling
    // within a timestamp mirrors the submitted sequence, no analytic jumps.
    stable_sort(act.begin(),act.end(),[](auto c,auto d){return c[0]<d[0];});
    vector<int> group(n),count(n,1),small(n);
    for(int i=0;i<n;++i)group[i]=small[i]=i;
    vector<vector<int>> members(n);
    for(int i=0;i<n;++i)members[i].push_back(i);
    int at=0,cost=0,distinct=0,last=-1;
    auto norm=[&](double z){
        auto r=std::fmod(z,L);return r<0?r+L:r;
    };
    for(int now=0;now<T;++now){
        while(at<int(act.size())&&act[at][0]==now){
            auto [tt,i,j]=act[at++];
            if(last!=tt)++distinct,last=tt;
            int g=group[i],h=group[j];
            assert(g!=h&&count[g]+count[h]<=k);
            const double half=L*.5;
            double dx=norm(x[i]-x[j]+half)-half,dy=norm(y[i]-y[j]+half)-half;
            cost+=lround(sqrt(dx*dx+dy*dy));
            double sx=(vx[i]*count[g]+vx[j]*count[h])/(count[g]+count[h]);
            double sy=(vy[i]*count[g]+vy[j]*count[h])/(count[g]+count[h]);
            for(int u:members[h]){group[u]=g;members[g].push_back(u);}
            members[h].clear();
            for(int u:members[g]){vx[u]=sx;vy[u]=sy;}
            count[g]+=count[h];count[h]=0;
            small[g]=min(small[g],small[h]);
        }
        for(int i=0;i<n;++i){x[i]=norm(x[i]+vx[i]);y[i]=norm(y[i]+vy[i]);}
    }
    assert(at==n-m);
    int alive=0;
    for(int s:count)if(s){assert(s==k);++alive;}
    assert(alive==m);
    int64_t score=llround(1e6*log2(double(L)*(n-m)/(cost+1)));
    uint64_t digest=1469598103934665603ULL;
    for(int u=0;u<n;++u)digest=(digest^uint64_t(small[group[u]]+1))*1099511628211ULL;
    cout<<cost<<' '<<score<<' '<<distinct<<' '<<digest<<'\n';
}
