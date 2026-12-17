#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "k5_plane_kernel.hpp"
using namespace std;
using namespace exact5grid;
struct Case {string label; T t; vector<V> g;};
struct Pair {Ans q19,q38;friend bool operator==(const Pair&,const Pair&)=default;};
Case read_case(const string& f) {
    ifstream in(f);int n,k,h,T,D;in>>n>>k>>h>>T>>D;assert(in&&n==20&&k==5&&h==1000);
    Case out;out.label=f;
    auto read=[&](V& v){for(I& x:v){double d;in>>d;x=llround(100000*d);assert(in&&0<=x&&x<=100000);}};
    for(auto& v:out.t)read(v);
    out.g.resize(h);for(auto& v:out.g)read(v);
    return out;
}
template<int Arm,bool C=false>
Pair two(const Bank& b,V g,Counts& c19,Counts& c38){
    auto a=exact<Arm,C>(b,g,19,c19);
    auto z=exact<Arm,C>(b,g,38,c38,Arm>=3?&a:nullptr);
    return {a,z};
}
void toy(){
    mt19937_64 rng(480502);
    int all=0, cmp_brute=0;
    for(int c=0;c<240;++c){
        T t;V g;
        const int q=(c<160)?1+c%13:(c%2?19:38);
        for(auto& u:t)for(I& x:u)x=c<120?(rng()%9):(rng()%100001);
        for(I& x:g)x=c<120?(rng()%9):(rng()%100001);
        if(c%9==0)t.fill(t[0]);
        if(c%9==1)for(int i=0;i<5;++i)t[i][2]=0; // coplanar, not necessarily collinear
        if(c%9==2)for(int i=0;i<5;++i)t[i]={I(25000)*i,I(25000)*i,I(25000)*i};
        if(c%9==3)t[3]=t[4]; // fixed pair flat
        if(c%9==4)t={V{0,0,100000},V{100000,0,0},V{0,100000,0},V{100000,100000,100000},V{0,0,0}};
        if(c%9==5)for(int i=0;i<5;++i)t[i][2]=t[i][1]+2>=100000?100000:t[i][1]+2;
        Bank b(t);Counts a;
        auto base=exact<0>(b,g,q,a);
        if(c<160||c%4==0){assert(base==exhaustive(t,g,q));++cmp_brute;}
        auto half=q%2?Ans{}:exact<0>(b,g,q/2,a);
        const Ans* w=q%2?nullptr:&half;
        assert(base==exact<1>(b,g,q,a)&&base==exact<2>(b,g,q,a)&&base==exact<3>(b,g,q,a,w)&&base==exact<4>(b,g,q,a,w));
        ++all;
    }
    cerr<<"toy_comparisons "<<all<<" exhaustive "<<cmp_brute<<"\n";
}
template<int Arm>
void validation(const Case& t,const Bank& b,int idx,const vector<Pair>& base){
    Counts u,v;
    for(int i=0;i<int(t.g.size());++i){
        const auto r=two<Arm,true>(b,t.g[i],u,v);
        assert(r==base[i]);
    }
    for(auto [q,c]:array<pair<int,Counts>,2>{{{19,u},{38,v}}}) {
        cout<<idx<<','<<Arm<<','<<q<<','<<t.g.size()<<','<<c.pairs<<','<<c.plane_drop<<','<<c.plane_zero<<','<<c.plane_saved<<','<<c.inner<<','
            <<c.interval_tests<<','<<c.interval_empty<<','<<c.interval_saved<<','<<c.seeded<<'\n';
    }
}
void validate(int argc,char** argv){
    toy();
    cout<<"case,arm,q,targets,pairs,plane_drop,plane_zero,plane_saved,inner,interval_tests,interval_empty,interval_saved,seeded\n";
    for(int f=2;f<argc;++f){
        const auto t=read_case(argv[f]); Bank b(t.t);
        vector<Pair> z;Counts s;
        for(int i=0;i<int(t.g.size());++i){
            auto g=t.g[i];const auto r=two<0>(b,g,s,s);
            if(i<16){assert(r.q19==exhaustive(t.t,g,19));assert(r.q38==exhaustive(t.t,g,38));}
            z.push_back(r);
        }
        validation<0>(t,b,f-2,z);
        validation<1>(t,b,f-2,z);
        validation<2>(t,b,f-2,z);
        validation<3>(t,b,f-2,z);
        validation<4>(t,b,f-2,z);
    }
}
uint64_t shake(uint64_t h,const Ans& a){
    constexpr uint64_t F=1099511628211ULL;
    h=(h^uint64_t(a.err))*F;
    for(int w:a.w)h=(h^uint64_t(w))*F;
    return h;
}
struct Mark {int64_t ns;uint64_t checksum;double cpu;};
template<int Arm>
Mark one(const Case& t,const Bank& b) {
    Counts z;uint64_t h=14695981039346656037ULL;
    const auto start=chrono::steady_clock::now();const clock_t p=clock();
    for(const auto& g:t.g) {
        const auto a=two<Arm>(b,g,z,z);h=shake(shake(h,a.q19),a.q38);
    }
    return {chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now()-start).count(),h,double(clock()-p)/CLOCKS_PER_SEC};
}
void bench(int argc,char** argv) {
    using Fn=Mark(*)(const Case&,const Bank&);const array<Fn,5> funcs={one<0>,one<1>,one<2>,one<3>,one<4>};
    assert(argc>=4);
    const int R=atoi(argv[2]);assert(R>=1);
    vector<Case> all; vector<Bank> banks;
    for(int f=3;f<argc;++f){all.push_back(read_case(argv[f]));banks.emplace_back(all.back().t);}
    cout<<"case,repeat,order,arm,wall_ns,cpu_s,checksum\n";
    vector<uint64_t> canonical(all.size(),0);
    for(int r=0;r<R;++r)for(int f=0;f<int(all.size());++f)for(int p=0;p<5;++p) {
        const int arm=(r+f+((r/5)%2?-p:p)+5)%5; // five shifts then inverse
        const Mark z=funcs[arm](all[f],banks[f]);
        if(r==0&&p==0)canonical[f]=z.checksum;else assert(z.checksum==canonical[f]);
        cout<<f<<','<<r<<','<<p<<','<<arm<<','<<z.ns<<','<<setprecision(9)<<z.cpu<<','<<z.checksum<<'\n';
    }
}
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc>=2);
    if(string(argv[1])=="validate")validate(argc,argv);
    else if(string(argv[1])=="bench")bench(argc,argv);
    else return 1;
}
