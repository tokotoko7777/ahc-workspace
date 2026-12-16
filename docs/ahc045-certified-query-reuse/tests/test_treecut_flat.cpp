#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../proposal/size_preserving_mst_cut_flat.hpp"
#include "size_preserving_mst_cut_ref.hpp"
using namespace std;
using Edges=vector<pair<int,int>>;
struct Case {int n,na;Edges t;};
vector<pair<int,uint32_t>> check(const auto& x) {
    vector<pair<int,uint32_t>> a;
    for(auto c:x)a.emplace_back(c.edge,c.a);
    return a;
}
using Clock=chrono::steady_clock;
template<bool Flat> double speed(const vector<Case>& cases,uint64_t &h){
    uint64_t s=0;const auto b=Clock::now();
    for(int r=0;r<13;++r)for(const auto& c:cases){
        auto f=[&]{
            if constexpr(Flat)return ahc045_treecut_flat::options(c.n,c.na,c.t);
            else return ahc045_treecut_slow::options(c.n,c.na,c.t);
        }();
        for(auto cut:f)s=s*32416190071ULL+cut.a+cut.edge;
    }
    h=s;return chrono::duration<double>(Clock::now()-b).count();
}
int main(int argc,char**argv){
    mt19937 rg(42374900);
    vector<Case> cases;
    int count=0;
    if(argc==2){
        ifstream f(argv[1]);
        for(int n,na;f>>n>>na;){
            Edges t;
            for(int i=1,a,b;i<n;++i){assert(bool(f>>a>>b));t.emplace_back(a,b);}
            cases.push_back({n,na,move(t)});
            ++count;
        }
        assert(count>0);
    }
    for(int z=0;z<77000;++z){
        int n=2+rg()%29, a=1+rg()%(n-1);
        vector<int> ids(n);iota(ids.begin(),ids.end(),0);shuffle(ids.begin(),ids.end(),rg);
        Edges t;
        for(int j=1;j<n;++j)t.emplace_back(ids[j],ids[rg()%j]);
        shuffle(t.begin(),t.end(),rg);
        cases.push_back({n,a,move(t)});
    }
    for(auto& c:cases)assert(check(ahc045_treecut_slow::options(c.n,c.na,c.t))==check(ahc045_treecut_flat::options(c.n,c.na,c.t)));
    cout<<"fixed traces "<<count<<" random "<<cases.size()-count<<" order+mask exact\n";
    for(int round=0;round<7;++round){
        uint64_t a,b;
        double previous,flat;
        if(round%2){previous=speed<false>(cases,a);flat=speed<true>(cases,b);}
        else {flat=speed<true>(cases,b);previous=speed<false>(cases,a);}
        assert(a==b);
        cout<<fixed<<setprecision(6)<<previous<<" "<<flat<<" "<<previous/flat<<" "<<a<<"\n";
    }
}
