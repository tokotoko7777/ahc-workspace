#pragma GCC optimize("O3")
#include "lazy-conditioned-sampler.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
using namespace std;
using namespace ahc_lazy_conditioned_sampler;
uint64_t hash64(uint64_t z){
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;
    z=(z^(z>>27))*0x94d049bb133111ebULL;
    return z^(z>>31);
}
int main(){
    using P=Plan<int,8>;
    auto draw=[](uint64_t a,size_t i){return int(hash64(a*0x9e3779b97f4a7c15ULL+i*0xd1342543de82ef95ULL)%29);};
    {
        P x({{7,1},{4}}, {1,0});
        P::World out;out.fill(-1);const auto frozen=out;Work work;
        auto reject=[](size_t i,const auto& x){
            assert(i==1&&x.size()==1&&x.variable(0)==4);
            return false;
        };
        const auto a=x.attempt(7,out,draw,reject,work,10);
        assert(a==Outcome::rejected&&out==frozen&&work.draws==1&&work.predicates==1);
        auto good=[](size_t,const auto&){return true;};
        const auto b=x.attempt(7,out,draw,good,work,4);
        assert(b==Outcome::exhausted&&out==frozen&&work.draws==4&&work.predicates==3);
        const auto c=x.attempt(7,out,draw,good,work,100);
        assert(c==Outcome::accepted&&out!=frozen&&work.draws==12&&work.predicates==5);
        for(size_t i=0;i<out.size();++i)assert(out[i]==draw(7,i));
    }
    {
        // No constraints: all variables must still be sampled on success.
        P x({},{});P::World out{};Work w;
        auto bad=[](size_t,const auto&){abort();return false;};
        assert(x.attempt(2,out,draw,bad,w,8)==Outcome::accepted&&w.draws==8&&w.predicates==0);
        auto a=out;assert(x.attempt(3,out,draw,bad,w,15)==Outcome::exhausted&&a==out);
    }
    {
        P x({{}},{0});P::World out{};Work w;
        auto invalid=[](size_t,const auto& support){assert(support.size()==0);return support[0]==0;};
        try{x.attempt(0,out,draw,invalid,w);assert(false);}catch(const out_of_range&){}
        assert(w.draws==0&&w.predicates==1);
    }
    const vector<P::Support> support{{0,3,5},{1,5},{1,0,0},{4,6},{7,6,4}};
    const auto pred=[](size_t q,const auto& v){
        int z=0;for(size_t i=0;i<v.size();++i)z+=int(i+1)*v[i];
        return (z+int(q))%5<=2;
    };
    const P active(support,{2,0,4,3,1}),reference(support,{0,1,2,3,4});
    Work total0,total1;int pass=0;
    for(int i=0;i<360000;++i){
        P::World a,b;a.fill(-2);b=a;
        const auto x=reference.attempt(i,a,draw,pred,total0,UINT64_MAX,Mode::eager);
        const auto y=active.attempt(i,b,draw,pred,total1,UINT64_MAX,Mode::lazy);
        assert(x==y&&a==b);
        pass+=x==Outcome::accepted;
    }
    assert(pass>5000&&total0.draws>total1.draws);
    int failure=0;
    try{P y({{1},{7}},{0,0});}catch(const invalid_argument&){++failure;}
    try{P y({{8}},{0});}catch(const out_of_range&){++failure;}
    try{P y({{7}},{1});}catch(const invalid_argument&){++failure;}
    try{P y({{7}},{});}catch(const invalid_argument&){++failure;}
    assert(failure==4);
    cout<<"360000 attempts, "<<pass<<" identical accepts; draws "<<total0.draws<<" -> "<<total1.draws
        <<"; 4 invalid plans; protected pending output on budget exhaustion\n";
}
