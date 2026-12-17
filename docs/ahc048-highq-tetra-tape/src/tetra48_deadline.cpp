#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include <sys/resource.h>
#include <time.h>
#include "tetra48.hpp"
using namespace std;
using namespace tetra48;
static I decimal_scaled(string s){
    auto at=s.find('.');
    if(at==string::npos)return 100000LL*stoll(s);
    string suffix=s.substr(at+1);
    assert(0<suffix.size()&&suffix.size()<=5);
    while(suffix.size()<5)suffix.push_back('0');
    return 100000LL*stoll(s.substr(0,at))+stoll(suffix);
}
static V color(istream& in){
    V x{};
    for(auto& z:x){string s;assert(in>>s);z=decimal_scaled(s);assert(0<=z&&z<=100000);}
    return x;
}
struct Template {std::array<V,4> tube;V goal;W cap19;};
static vector<Template> read(const vector<string>& files) {
    vector<Template> t;
    mt19937_64 g(1458138946113026242ULL);
    for(auto& name:files){
        ifstream in(name);assert(in);
        int n,k,h,turns,d;assert(in>>n>>k>>h>>turns>>d);
        assert(n==20&&k==4&&h==1000);
        array<V,4> c;
        for(auto& x:c)x=color(in);
        for(int i=0;i<h;++i){
            const auto z=color(in);
            if(i%17)continue;
            W caps{};
            do{for(auto& u:caps)u=g()%20;}while(accumulate(caps.begin(),caps.end(),0)<19);
            t.push_back({c,z,caps});
        }
    }
    return t;
}
static vector<Input> prepare(const vector<Template>& t,int q,bool limited){
    assert(q%19==0);
    vector<Input> u;u.reserve(t.size());
    for(auto& p:t){
        W c{q,q,q,q};
        if(limited)for(int i=0;i<4;++i)c[i]=p.cap19[i]*(q/19);
        u.push_back({q,c,p.tube,p.goal});
    }
    return u;
}
static double cpu(){
    timespec d{};clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&d);
    return d.tv_sec+d.tv_nsec*1e-9;
}
int main(int argc,char**argv) {
    assert(argc>=6);
    const string mode=argv[1];const int q=stoi(argv[2]);
    const bool limited=string(argv[3])=="caps";
    assert(limited||string(argv[3])=="full");
    const int repeats=stoi(argv[4]);
    const auto t=read(vector<string>(argv+5,argv+argc));
    const auto U=prepare(t,q,limited);
    if(mode=="accuracy"){
        const auto L=prepare(t,19,limited);
        int win=0,tie=0;
        long double sum19=0,suma=0,maxa=0;
        Count count1,count2;
        for(int i=0;i<int(U.size());++i){
            const auto x=nearest<true,true>(L[i],&count1),y=nearest<true,true>(U[i],&count2);
            const auto lo=__int128(x.error)*q*q,hi=__int128(y.error)*19*19;
            W emb=x.weight;for(auto& m:emb)m*=q/19;
            assert(legal(U[i],emb));
            assert(__int128(error(U[i],emb))*19*19==lo&&hi<=lo);
            const auto z=exhaustive(U[i]);assert(y==z);
            win+=hi<lo;tie+=hi==lo;
            const auto a=sqrtl(x.error)/(19.L*100000),b=sqrtl(y.error)/(q*100000.L);
            sum19+=a;suma+=b;maxa=max(maxa,a-b);
        }
        cout<<"accuracy\t"<<q<<'\t'<<argv[3]<<'\t'<<U.size()<<'\t'<<win<<'\t'<<tie<<'\t'
            <<setprecision(15)<<sum19<<'\t'<<suma<<'\t'<<maxa<<'\t'<<count1.pairs<<'\t'<<count2.pairs<<'\n';
        return 0;
    }
    assert(mode=="brute"||mode=="two"||mode=="fixed"||mode=="adaptive");
    auto go=[&](const Input& t){
        if(mode=="brute")return exhaustive(t);
        if(mode=="two")return nearest<false,false>(t);
        if(mode=="fixed")return nearest<false,true>(t);
        return nearest<true,true>(t);
    };
    using Clock=chrono::steady_clock;
    const auto wall0=Clock::now();const auto time0=cpu();
    uint64_t fingerprint=1469598103934665603ULL;
    const auto mix=[&](uint64_t x){fingerprint=(fingerprint^x)*1099511628211ULL;};
    int processed=0;
    if(repeats>0){
        for(int k=0;k<repeats;++k)for(auto& z:U){
            const auto a=go(z);mix(a.error);for(auto x:a.weight)mix(x);++processed;
        }
    }else{
        const double budget=-double(repeats)/1000;
        for(;;){
            const auto a=go(U[processed%U.size()]);
            // Count only work whose answer was ready before the same CPU deadline.
            if(cpu()-time0>budget)break;
            mix(a.error);for(auto x:a.weight)mix(x);++processed;
        }
    }
    const auto cpu_s=cpu()-time0;const auto wall=chrono::duration<double>(Clock::now()-wall0).count();
    rusage res{};getrusage(RUSAGE_SELF,&res);
    cout<<mode<<'\t'<<q<<'\t'<<argv[3]<<'\t'<<repeats<<'\t'<<U.size()<<'\t'<<processed
        <<'\t'<<setprecision(12)<<cpu_s<<'\t'<<wall<<'\t'<<res.ru_maxrss<<'\t'<<fingerprint<<"\n";
}
