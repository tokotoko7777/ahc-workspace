#pragma GCC optimize("O3")
#include "deadline_inventory.hpp"
#include <bit>
#include <iostream>
#include <random>
#include <vector>
using namespace std;
using namespace ahc_inventory;
Evaluator::Value brute(const vector<Slot>& s,const vector<Crop>& c){
    // DP over the original IDs, independently enumerating skipped and assigned slots.
    vector<int> vals(1u<<c.size(),-1),next;vals[0]=0;
    for(auto [p,d]:s){
        next=vals;
        for(unsigned m=0;m<vals.size();++m)if(vals[m]>=0)
          for(unsigned j=0;j<c.size();++j)if(!(m>>j&1)&&c[j].harvest==d&&c[j].deadline>=p){
              int& v=next[m|(1u<<j)];v=max(v,vals[m]+d-c[j].deadline+1);
          }
        vals.swap(next);
    }
    int m=-1,w=-1;
    for(unsigned k=0;k<vals.size();++k)if(vals[k]>=0){
        int count=popcount(k);
        if(count>m||(count==m&&vals[k]>w))m=count,w=vals[k];
    }
    return {int(s.size())-m,w};
}
int main(){
    mt19937 rng(902103);
    int checks=0,fully=0;
    for(int t=0;t<6200;++t){
        vector<Crop> crops;vector<Slot> a,b,c;
        int take=rng()%11;
        auto entry=[&](){int d=2+rng()%6,p=1+rng()%(d-1);return pair{p,d};};
        auto make=[&](vector<Slot>& vec){int n=rng()%5;for(int i=0;i<n;++i){auto [p,d]=entry();vec.push_back({p,d});}};
        for(int i=0;i<take;++i){auto [p,d]=entry();crops.push_back({p,d});}
        make(a);make(b);make(c);
        Evaluator price(crops);
        auto check=[&](vector<Slot> q,vector<Slot> z){
            q.insert(q.end(),z.begin(),z.end());
            const auto x=price.inspect(),y=brute(q,crops);
            assert(x.failed==y.failed&&x.area==y.area);++checks;fully+=x.valid();
        };
        price.apply(a,1);price.apply(b,1);check(a,b);
        price.apply(a,-1);price.apply(c,1);check(b,c);
        price.apply(c,-1);price.apply(a,1);check(a,b);
        price.apply(b,-1);price.apply(a,-1);check({},{});
    }
    cout<<checks<<" exact comparisons; complete assignments "<<fully<<"\n";
}
