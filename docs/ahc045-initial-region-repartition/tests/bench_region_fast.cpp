#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../proposal/region_mst_dp.hpp"
#include "../proposal/region_mst_fast.hpp"
using namespace std;
struct R{int n;vector<int> cap,w;};
uint64_t d1(const vector<R>& xs,int repeats){
    uint64_t h=0;for(int z=0;z<repeats;++z)for(auto& a:xs){
        auto m=quota_region::all_subset_msts(a.n,[&](int x,int y){return a.w[x*a.n+y];});
        auto r=quota_region::exact_masks(a.n,a.cap,m);
        h=h*1000003+int(r.score);
    }
    return h;
}
uint64_t d0(const vector<R>& xs,int repeats){
    uint64_t h=0;for(int z=0;z<repeats;++z)for(auto& a:xs){
        auto n=a.n;
        vector<double> m(1<<n,0);
        for(unsigned T=1;T<(1u<<n);++T){
            auto K=popcount(T);
            if(K<2||find(a.cap.begin(),a.cap.end(),K)==a.cap.end())continue;
            array<int,16> links;links.fill(99999);
            links[countr_zero(T)]=0;
            int sum=0;
            unsigned left=T;
            while(left){
                int at=-1;
                for(unsigned s=left;s;s&=s-1){auto u=countr_zero(s);if(at<0||links[u]<links[at])at=u;}
                left^=1u<<at;sum+=links[at];
                for(unsigned s=left;s;s&=s-1){auto u=countr_zero(s);links[u]=min(links[u],a.w[at*n+u]);}
            }
            m[T]=sum;
        }
        auto r=quota_region::exact_masks(n,a.cap,m);
        h=h*1000003+int(r.score);
    }
    return h;
}
uint64_t d2(const vector<R>& xs,int repeats){
    uint64_t h=0;for(int z=0;z<repeats;++z)for(auto& a:xs){
        auto m=quota_region::subset_msts_half(a.n,[&](int x,int y){return a.w[x*a.n+y];});
        auto r=quota_region::exact_masks_fast(a.n,a.cap,m);
        h=h*1000003+int(r.score);
    }
    return h;
}
int main(int argc,char** argv){
    assert(argc==2);ifstream in(argv[1]);assert(in);
    vector<R> rs;
    for(int n,k;in>>n>>k;){
        assert(2<=n&&n<=14&&2<=k&&k<=4);
        R r{n,vector<int>(k),vector<int>(n*n)};for(int& x:r.cap)assert(bool(in>>x));
        for(int& x:r.w)assert(bool(in>>x));
        assert(accumulate(r.cap.begin(),r.cap.end(),0)==n);rs.push_back(move(r));
    }
    assert(!rs.empty());
    using C=chrono::steady_clock;
    int reps=4;
    for(const auto& a:rs){
        auto f=[&](int x,int y){return a.w[x*a.n+y];};
        auto orig=quota_region::all_subset_msts(a.n,f),now=quota_region::subset_msts_half(a.n,f);
        assert(orig==now);
        auto x=quota_region::exact_masks(a.n,a.cap,orig),y=quota_region::exact_masks_fast(a.n,a.cap,now);
        assert(x.score==y.score&&x.masks==y.masks);
    }
    for(int j=0;j<7;++j){
        uint64_t a,b,c;double ta,tb,tc;
        auto time=[&](auto f,uint64_t& s){
            auto st=C::now();s=f(rs,reps);return chrono::duration<double>(C::now()-st).count();
        };
        if(j%3==0){ta=time(d0,a);tb=time(d1,b);tc=time(d2,c);}
        else if(j%3==1){tb=time(d1,b);tc=time(d2,c);ta=time(d0,a);}
        else{tc=time(d2,c);ta=time(d0,a);tb=time(d1,b);}
        assert(a==b&&b==c);
        cout<<rs.size()<<' '<<reps<<' '<<ta<<' '<<tb<<' '<<tc<<' '<<tb/tc<<' '<<a<<'\n';
    }
}
