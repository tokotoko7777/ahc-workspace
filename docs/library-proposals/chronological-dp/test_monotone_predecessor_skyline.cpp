#pragma GCC optimize("O3")
#include "monotone_predecessor_skyline.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <vector>
using namespace std;
int main(){
    using Sky=monotone_predecessors::Skyline<105>;
    Sky sample;sample.seed(1,8);sample.append(2,8);sample.append(4,12);
    auto same=sample.best([](int p){return p<=2?5:1;});
    assert(same.predecessor==1&&same.value==13&&sample.size()==2);
    sample.seed(5,-40);sample.append(7,-10);sample.append(8,-15);
    same=sample.best([](int p){return p<7?10:-15;});
    assert(same.predecessor==7&&same.value==-25);
    mt19937 rng(4718137);
    uint64_t compared=0,base=0,skyQueries=0,ties=0,resets=0;
    for(int i=0;i<22500;++i){
        const int n=5+rng()%99;
        Sky sky;sky.seed(1,0);
        vector<pair<int,int>> pred{{1,0}};
        for(int q=2;q<=n;++q){
            int bonus[105];bonus[1]=14+rng()%40;
            for(int p=2;p<q;++p)bonus[p]=bonus[p-1]-(rng()%4==0?int(rng()%15):0);
            const auto ref=[&]{
                int best=-10000000,last=-1;
                for(auto[p,a]:pred){++base;const int value=a+bonus[p];
                    ties+=value==best;if(value>best)best=value,last=p;
                }
                return pair{last,best};
            }();
            auto got=sky.best([&](int p){return bonus[p];},&skyQueries);
            assert(got.predecessor==ref.first&&got.value==ref.second);++compared;
            if(rng()%17==0){++resets;sky.seed(q,got.value);pred={{q,(int)got.value}};}
            else if(rng()%4!=0){sky.append(q,got.value-1);pred.emplace_back(q,(int)got.value-1);}
        }
    }
    cout<<compared<<" exact predecessor-and-tie decisions, "<<resets<<" mandatory resets, "<<ties
        <<" evaluated ties; "<<base<<" -> "<<skyQueries<<" bonus queries (not time)\n"<<flush;
    assert(compared>1000000&&ties>10000&&resets>50000&&2*skyQueries<base);
}
