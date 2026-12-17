#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "library/polar_joint.hpp"
struct S{
    __uint128_t x=0;
    bool operator==(S y)const{return x==y.x;}
    explicit operator bool()const{return bool(x);}
    S cut(S y)const{return S{x&~y.x};}
    S operator|(S y)const{return S{x|y.x};}
    int size()const{return std::popcount(uint64_t(x))+std::popcount(uint64_t(x>>64));}
    void print()const{
        uint64_t m=x;for(;m;m&=m-1)std::cout<<' '<<std::countr_zero(m);
        for(m=x>>64;m;m&=m-1)std::cout<<' '<<64+std::countr_zero(m);
    }
};
using namespace std;
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int n,d,q;cin>>n>>d>>q;assert(d==2);
    using P=polar::Piece<S>;
    vector<P> v;for(int i=0;i<n;i++)v.push_back({S{(__uint128_t)1<<i},{}});
    map<pair<__uint128_t,__uint128_t>,int> known;
    auto ask=[&](S x,S y){
        assert(q>0&&x&&y&&x==x.cut(y));
        if(auto p=known.find({x.x,y.x});p!=known.end())return p->second;
        --q;cout<<x.size()<<' '<<y.size();x.print();y.print();cout<<'\n'<<flush;
        char ans;cin>>ans;assert(ans=='>'||ans=='<'||ans=='=');
        int c=(ans=='>')-(ans=='<');
        known[{x.x,y.x}]=c;known[{y.x,x.x}]=-c;return c;
    };
    polar::Search<S,decltype(ask)> solver(ask,q);
    P z=solver.run(v,MODE,BRANCH);
    assert(q>=0&&z.pos&&z.neg&&z.cover().x==(((__uint128_t)1<<n)-1)&&z.pos==z.pos.cut(z.neg));
    auto t=solver.st;
    cerr<<"D2 "<<t.stages<<' '<<t.kk_from<<' '<<t.spent_before_branch<<' '<<t.leafs<<' '<<t.updates<<' '<<q<<'\n';
    cerr<<"TAIL "<<t.tails<<' '<<t.oldSigns<<' '<<t.deduced<<' '<<t.signs<<' '<<t.strict<<' '<<t.steps<<' '<<t.perfect<<' '<<t.scanned<<'\n';
    while(q--){cout<<"1 1 0 1\n"<<flush;char c;cin>>c;}
    for(int i=0;i<n;i++)cout<<int((z.pos.x>>i)&1)<<(i+1<n?' ':'\n');
    cout<<flush;
}
