#pragma GCC optimize("O3")
#include "exact-interval-mst-guard.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <tuple>
#include <vector>
using namespace std;
using namespace ahc_mst_restriction_guard;
using E=pair<int,int>;using P=array<int,2>;
const int N=14,J=8;
using State=array<P,N>;
using Plan=array<int,J>;
struct RNG{
    uint64_t s;
    uint64_t get(){s^=s>>12;s^=s<<25;s^=s>>27;return s*2685821657736338717ULL;}
    int in(int l,int h){return l+get()%(h-l+1);}
};
struct Box{
    P lo,hi;
    P world(RNG& r)const{return {r.in(lo[0],hi[0]),r.in(lo[1],hi[1])};}
    P center()const{return {(lo[0]+hi[0])/2,(lo[1]+hi[1])/2};}
};
int floor_len(P a,P b){
    int x=a[0]-b[0],y=a[1]-b[1],v=x*x+y*y;int z=int(sqrt(double(v)));
    while((z+1)*(z+1)<=v)++z;
    while(z*z>v)--z;
    return z;
}
int id(int a,int b){auto [x,z]=minmax(a,b);return x*N+z;}
vector<int> cities(int v){vector<int> out;for(unsigned w=v;w;w&=w-1)out.push_back(countr_zero(w));return out;}
struct Scene{
    int kind,L;array<Box,N> R;
    Plan asks;
    array<Interval,N*N> w;
    Scene(uint64_t z,int f,int L):kind(f),L(L){
        RNG r{z};
        for(int i=0;i<N;++i){
            P p;
            int wx=0,wy=0;
            if(kind==0){
                p={r.in(-500,500),r.in(-500,500)};wx=r.in(20,210);wy=r.in(20,210);
            }else if(kind==1){
                constexpr P center[]{P{0,0},P{-260,-80},P{250,100},P{12,300}};
                const P m=center[min(3,i/4)];
                const int s=i<4?65:160;
                p={m[0]+r.in(-s,s),m[1]+r.in(-s,s)};wx=r.in(2,140);wy=r.in(3,130);
            }else if(kind==2){
                constexpr P center[]{P{700,0},P{-660,220},P{40,500},P{-50,-470}};
                const auto a=center[min(3,i/4)];
                p={a[0]+r.in(-95,95),a[1]+r.in(-95,95)};wx=r.in(7,160);wy=r.in(6,130);
            }else{
                p={r.in(-600,600),r.in(-570,570)};wx=r.in(20,635);wy=r.in(20,620);
            }
            R[i]={{p[0]-wx/2,p[1]-wy/2},{p[0]+wx-wx/2,p[1]+wy-wy/2}};
        }
        for(int a=0;a<N;++a)for(int b=a+1;b<N;++b){
            P lo{},hi{};
            for(int j=0;j<2;++j){
                lo[j]=max({0,R[a].lo[j]-R[b].hi[j],R[b].lo[j]-R[a].hi[j]});
                hi[j]=max(abs(R[a].lo[j]-R[b].hi[j]),abs(R[a].hi[j]-R[b].lo[j]));
            }
            w[id(a,b)]={floor_len(lo,{0,0}),floor_len(hi,{0,0}),uint64_t(id(a,b))};
        }
        for(int i=0;i<J;++i){
            int anchor=(kind==1?r.in(0,6):r.in(0,N-1));
            const auto p=R[anchor].center();
            vector<pair<int,int>> distances;
            for(int j=0;j<N;++j)if(j!=anchor){
                const auto q=R[j].center();
                distances.emplace_back(floor_len(p,q)+r.in(0,60+kind*30),j);
            }
            sort(distances.begin(),distances.end());
            const int n=r.in(3,min(L,kind==1?4:5)), k=kind==1&&i%2==0?6:0;
            int m=1<<anchor;vector<int> choice;
            for(int j=0;j<n-1+k;++j)choice.push_back(distances[j].second);
            if(k)for(int i=int(choice.size())-1;i>0;--i)swap(choice[i],choice[r.in(0,i)]);
            for(int j=0;j<n-1;++j)m|=1<<choice[j];
            if(i==4&&L>3&&i%2==0){
                const auto old=cities(asks[1]);if(old.size()<unsigned(L)){
                    m=asks[1];for(auto [_ , t]:distances)if(!(m>>t&1)){m|=1<<t;break;}
                }
            }
            if(i==7&&z%9==0)m=asks[0];
            asks[i]=m;
        }
    }
    State world(RNG& r)const{State a;for(int j=0;j<N;++j)a[j]=R[j].world(r);return a;}
    Interval bound(int a,int b)const{return w[id(a,b)];}
};
struct Gate{
    int admitted=0,cheap=0,exact=0,more=0,threshold=0;
    array<unsigned,J>A{},B{};
};
Gate compile(const Scene& s){
    Gate g;
    for(int i=0;i<J;++i)for(int j=i+1;j<J;++j){
        const int a=s.asks[i],b=s.asks[j],all=a|b;
        if(a==b||(a&b)==a||(a&b)==b||popcount(unsigned(all))>s.L)continue;
        ++g.admitted;
        const auto A=cities(a),B=cities(b),X=cities(b&~a),Y=cities(a&~b);
        auto w=[&](int a,int b){return s.bound(a,b);};
        const auto u=check(A,X,w),v=check(B,Y,w);assert(u&&v);
        const bool known=u->preserve_a&&v->preserve_a;
        const auto p=exact_preserve(A,X,w),q=exact_preserve(B,Y,w);
        assert(p.status!=Exact::invalid&&q.status!=Exact::invalid);
        g.threshold+=p.thresholds+q.thresholds;
        const bool safe=p.status==Exact::guaranteed&&q.status==Exact::guaranteed;
        assert(!known||safe);
        if(known){++g.cheap;g.A[i]|=1u<<j;g.A[j]|=1u<<i;}
        if(safe){++g.exact;g.B[i]|=1u<<j;g.B[j]|=1u<<i;}
        g.more+=safe&&!known;
    }
    return g;
}
Plan match(array<unsigned,J> G){
    int v[1<<J]{},p[1<<J];
    for(int m=1;m<(1<<J);++m){
        const int i=countr_zero(unsigned(m));const int r=m^(1<<i);
        v[m]=v[r];p[m]=-1;
        for(unsigned may=r&G[i];may;may&=may-1){
            const int j=countr_zero(may);
            if(v[r^(1<<j)]+1>v[m])v[m]=v[r^(1<<j)]+1,p[m]=j;
        }
    }
    Plan o;o.fill(-1);
    for(int m=(1<<J)-1;m;){
        const int i=countr_zero(unsigned(m)),j=p[m];m^=1<<i;
        if(j>=0){o[i]=j;o[j]=i;m^=1<<j;}
    }
    return o;
}
struct Tree{
    vector<E> e;
    Tree part(int m)const{
        Tree out;
        for(auto [a,b]:e)if((m>>a&1)&&(m>>b&1))out.e.emplace_back(a,b);
        return out;
    }
};
Tree oracle(int m,const State& c){
    vector<tuple<int,int,int>> q;
    const auto v=cities(m);
    for(int x:v)for(int y:v)if(x<y)q.emplace_back(floor_len(c[x],c[y]),x,y);
    sort(q.begin(),q.end());
    array<int,N> p;iota(p.begin(),p.end(),0);Tree z;
    for(auto [w,a,b]:q){
        int u=p[a],v=p[b];if(u==v)continue;
        for(auto& j:p)if(j==u)j=v;
        z.e.emplace_back(a,b);
    }
    sort(z.e.begin(),z.e.end());
    assert(z.e.size()+1==v.size());return z;
}
Tree prim(int m,const State& w){
    auto v=cities(m);
    int seen=1<<v[0];Tree z;
    while(seen!=m){
        tuple<int,int,int> best{INT32_MAX,-1,-1};
        for(int u:v)for(int t:v)if(u<t&&bool(seen>>u&1)!=bool(seen>>t&1))
            best=min(best,{floor_len(w[u],w[t]),u,t});
        const auto [d,a,b]=best;assert(a>=0);
        z.e.emplace_back(a,b);seen|=(1<<a)|(1<<b);
    }
    sort(z.e.begin(),z.e.end());return z;
}
struct Run{
    int asks=0,merges=0,cached=0;
};
Run transact(const Scene& s,const State& w,const array<Tree,J>& desired,const Plan& p,map<int,Tree>& shared){
    vector<pair<int,Tree>> evidence;
    auto get=[&](int m)->const Tree&{
        auto [i,b]=shared.try_emplace(m);
        if(b)i->second=oracle(m,w);
        return i->second;
    };
    auto cached=[&](int m)->bool{
        for(auto& [q,e]:evidence)if((m&q)==m&&e.part(m).e.size()+1==popcount(unsigned(m)))return true;
        return false;
    };
    Run r;int complete=0;
    for(int i=0;i<J;++i){
        if(complete>>i&1)continue;
        const int x=s.asks[i];
        if(cached(x)){
            ++r.cached;continue;
        }
        const int j=p[i];
        if(j>i&&!(complete>>j&1)&&!cached(s.asks[j])){
            const int m=x|s.asks[j];assert(popcount(unsigned(m))<=s.L);
            const auto& response=get(m);
            const auto a=response.part(x),b=response.part(s.asks[j]);
            assert(a.e==desired[i].e&&b.e==desired[j].e);
            evidence.emplace_back(m,response);evidence.emplace_back(x,a);evidence.emplace_back(s.asks[j],b);
            complete|=1<<j;++r.asks;++r.merges;continue;
        }
        evidence.emplace_back(x,get(x));++r.asks;
    }
    for(int i=0;i<J;++i)assert(cached(s.asks[i]));
    return r;
}
uint64_t cpu(){timespec x{};auto e=clock_gettime(CLOCK_THREAD_CPUTIME_ID,&x);assert(e==0);return x.tv_sec*UINT64_C(1000000000)+x.tv_nsec;}
