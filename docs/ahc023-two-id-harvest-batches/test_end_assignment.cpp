#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
int main(){
    mt19937 rng(2811507);
    const int E=14;int good=0;
    for(int j=0;j<7600;++j){
        const int N=2+rng()%6,M=1+rng()%6;
        vector<pair<int,int>> ids;
        vector<int> plants;
        for(int i=0;i<N;++i)ids.emplace_back(1+rng()%(E-1),i);
        for(int i=0;i<M;++i)plants.push_back(1+rng()%(E-1));
        sort(plants.begin(),plants.end(),greater<>());
        int best=-1;
        auto visit=[&](auto&& self,int k,unsigned unused,int value)->void{
            if(k==M){best=max(best,value);return;}
            for(unsigned mask=unused;mask;mask&=mask-1){
                int x=std::countr_zero(mask);
                if(ids[x].first>=plants[k])self(self,k+1,unused^(1u<<x),value+E-ids[x].first+1);
            }
        };
        visit(visit,0,(1u<<N)-1,0);
        int val=0;set<pair<int,int>> x(ids.begin(),ids.end());
        for(int p:plants){
            auto it=x.lower_bound({p,-1});
            if(it==x.end()){val=-1;break;}
            val+=E-it->first+1;x.erase(it);
        }
        if(val>=0)++good;
        assert(val==best);
        bool hall=true;
        for(int p=1;p<E;++p)
            if(count_if(plants.begin(),plants.end(),[&](int d){return d>=p;})>
               count_if(ids.begin(),ids.end(),[&](auto id){return id.first>=p;}))hall=false;
        assert(hall==(best>=0));
    }
    cout<<"7600 exact nested harvest-ID matchings, "<<good<<" feasible\n";
}
