#define AHC048_DOSE_TEST
#define AHC048_MIRROR 1
#include "fraction_bus_study.cpp"
#ifndef AHC048_SUBSET
#define AHC048_SUBSET 1
#endif
vector<int> subpalette(const vector<C>& p,int m){
    const int n=p.size();vector<int> ids(n),extreme(n);iota(ids.begin(),ids.end(),0);
    for(int x=-1;x<=1;++x)for(int y=-1;y<=1;++y)for(int z=-1;z<=1;++z)if(x||y||z){
        double best=-10;int k=0;
        for(int i=0;i<n;++i){double t=p[i][0]*x+p[i][1]*y+p[i][2]*z;if(t>best)best=t,k=i;}
        ++extreme[k];
    }
    auto distance=[](C a,C b){double v=0;for(int k=0;k<3;++k)v+=(a[k]-b[k])*(a[k]-b[k]);return v;};
    while(int(ids.size())>m){
        double least=1e10;int pick=-1;
        for(int i:ids){
            double d=10;
            for(int j:ids)if(j!=i)d=min(d,distance(p[i],p[j]));
            double value=d*(1+4*extreme[i]);
            if(value<least)least=value,pick=i;
        }
        assert(pick>=0);
        ids.erase(find(ids.begin(),ids.end(),pick));
    }
    return ids;
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Plate source;
    if(!(cin>>source.N>>source.K>>source.H>>source.T>>source.D))return 1;
    source.tube.resize(source.K);source.target.resize(source.H);
    for(auto& c:source.tube)for(double& x:c)cin>>x;
    for(auto& c:source.target)for(double& x:c)cin>>x;
    const auto stop=Clock::now()+chrono::milliseconds(260);
    vector<tuple<double,int,int>> offers;
    for(int q=2;q<=10;++q)for(int k:{source.K,16,14,12}){
        if(k>source.K||!arrangement(source.N,(k+(source.N-1)/q-1)/((source.N-1)/q)))continue;
        if(!AHC048_SUBSET&&k!=source.K)continue;
        long long c=1;for(int i=1;i<=q;++i)c=c*(k+i-1)/i;
        if(c>275000)continue;
        int bound=clamp((source.T-2*source.H-(3*q+3)*k)/(4*q),0,source.H);
        if(!bound)continue;
        double strength=double(q)*bound*bound*double(k+10)/(source.H*source.H*(source.K+10));
        offers.emplace_back(-strength,q,k);
    }
    sort(offers.begin(),offers.end());offers.erase(unique(offers.begin(),offers.end()),offers.end());
    Plate best=source;vector<int> ids(source.K);iota(ids.begin(),ids.end(),0);
    best.q=2;best.per=(source.N-1)/2;best.bands=(source.K+best.per-1)/best.per;
    best.count.assign(source.K,0);
    double e=0.;
    for(const auto& x:source.target){
        int k=0;double v=DBL_MAX;
        for(int j=0;j<source.K;++j){
            double z=0.;for(int t=0;t<3;++t)z+=(x[t]-source.tube[j][t])*(x[t]-source.tube[j][t]);
            if(z<v)v=z,k=j;
        }
        e+=sqrt(v);
        array<uint8_t,10> a{};a[0]=255;a[1]=k;best.recipes.push_back(a);
    }
    best.emit();long long value=1+llround(1e4*e);int tried=0;
    stable_sort(offers.begin(),offers.end(),[&](const auto& a,const auto& b){
        bool x=(get<1>(a)==4&&get<2>(a)==source.K),y=(get<1>(b)==4&&get<2>(b)==source.K);
        return x>y;
    });
    for(auto [priority,q,k]:offers){
        if(Clock::now()>=stop)break;
        auto s=source;s.K=k;
        auto map=subpalette(source.tube,k);s.tube.resize(k);
        for(int i=0;i<k;++i)s.tube[i]=source.tube[map[i]];
        auto score=s.solve(q,stop,true);++tried;
        if(score<value)value=score,best=std::move(s),ids=std::move(map);
    }
    if(value==LLONG_MAX)return 8;
    for(auto& op:best.ops)if(op[0]==1)op[3]=ids[op[3]];
    best.print();
    cerr<<"FRACTION "<<best.q<<' '<<best.used<<' '<<best.pours<<' '<<value<<' '<<tried<<'\n';
}
