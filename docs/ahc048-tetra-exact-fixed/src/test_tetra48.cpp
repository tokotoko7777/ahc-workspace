#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "tetra48.hpp"
using namespace std;
using namespace tetra48;
static void check(const Input& p,Count& A,Count& B,Count& C,Count& D){
    const auto slow=exhaustive(p,&A);
    Count w1,w2,w3;
    const auto simple=nearest<false,false>(p,&w1);
    const auto fixed=nearest<false,true>(p,&w2);
    const auto fast=nearest<true,true>(p,&w3);
    assert(slow==simple&&simple==fixed&&fixed==fast);
    if(slow.feasible()){
        assert(legal(p,fast.weight)&&fast.error==error(p,fast.weight));
        auto [i,j,k,l]=order(p,true);
        assert(w3.pairs==uint64_t(pair_volume(p.q,p.cap[i],p.cap[j],p.cap[k]+p.cap[l])));
        assert(w3.pairs<=w2.pairs);
    }else assert(!w1.pairs&&!w2.pairs&&!w3.pairs);
    auto add=[](Count& x,const Count& y){
        x.pairs+=y.pairs;x.evaluations+=y.evaluations;x.flat+=y.flat;x.boundaries+=y.boundaries;x.bisectors+=y.bisectors;
    };
    add(B,w1);add(C,w2);add(D,w3);
}
int main() {
    mt19937_64 g(13347577914555152793ULL);
    uint64_t evaluated=0;
    Count a,b,c,d;
    const int qs[]={1,2,3,4,5,9,12,15,16,19,28,38,62,76,95,120};
    for(int q:qs){
        for(int m=0;m<900;++m){
            Input p{};p.q=q;
            for(int k=0;k<4;++k){
                p.cap[k]=m%17==0?q:m%13==0?0:g()%(q+1);
                for(auto& x:p.tube[k])x=m%2?g()%100001:25000*(g()%5);
            }
            for(auto& x:p.goal)x=m%2?g()%100001:12500*(g()%9);
            if(m%11==0)p.tube[1]=p.tube[0];
            if(m%7==0)p.tube[3]=p.tube[2];
            if(m%23==0)for(auto& x:p.tube)x=p.tube[0];
            check(p,a,b,c,d);++evaluated;
        }
    }
    for(int q=1;q<=9;++q)for(int x=0;x<=q;++x)for(int y=0;y<=q;++y)
        for(int u=0;u<=q;++u)for(int v=0;v<=q;++v){
            // Deliberately construct a large number of ties, repeated colors, and exact boundaries.
            Input p{q,{x,y,u,v},{{V{0,0,0},V{2,0,0},V{0,0,0},V{2,0,0}}},V{1,0,0}};
            check(p,a,b,c,d);++evaluated;
        }
    Input half{3,{3,0,0,3},{{V{0,0,0},V{0,0,0},V{0,0,0},V{2,0,0}}},V{1,0,0}};
    assert((nearest<true,true>(half).weight==W{2,0,0,1}));
    assert(d.flat&&d.boundaries&&d.bisectors);
    cout<<evaluated<<" fixtures, exhaustive "<<a.evaluations<<" points.\n";
    cout<<"two-candidate "<<b.pairs<<' '<<b.evaluations<<", one-best "<<c.pairs<<' '<<c.evaluations
        <<", adaptive "<<d.pairs<<' '<<d.evaluations<<'\n';
    cout<<"adaptive boundary "<<d.boundaries<<", flat "<<d.flat<<", half-integer ties "<<d.bisectors<<'\n';
}
