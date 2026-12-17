#pragma GCC optimize("O3")
#include "../library/window-wall-transition.hpp"
#include "../library/rail-subset-shortage.hpp"
#include <array>
#include <functional>
#include <iostream>
#include <random>
#include <set>
using namespace std;
using namespace wall_window;
int main(){
    mt19937 rng(31924126);
    auto block=[&](){
        Walls f;
        for(int j=0;j<13;++j){
            int k=1+rng()%12,z=k+1+rng()%5;
            f.push_back({int(rng()%2),int(rng()%6),k,z});
        }
        return canonical(std::move(f));
    };
    auto ref=[&](const Walls& a,const Walls& b){
        set<array<int,3>> x,y;
        for(auto s:a)for(int j=s.lo;j<s.hi;++j)x.insert({s.axis,s.line,j});
        for(auto s:b)for(int j=s.lo;j<s.hi;++j)y.insert({s.axis,s.line,j});
        vector<array<int,3>> diff;set_symmetric_difference(x.begin(),x.end(),y.begin(),y.end(),back_inserter(diff));return int(diff.size());
    };
    int total=0,alen=0;
    for(int j=0;j<600;++j){
        const int d=1+rng()%5;
        Walls pre=block(),aft=block();
        const Walls *left=j&1?nullptr:&pre,*right=j&2?nullptr:&aft;
        vector<vector<State>> day(d);
        for(auto& q:day)for(int s=0;s<4;++s){
            auto a=block(),b=block();assert(ref(a,b)==difference(a,b));++total;
            q.push_back({std::move(a),int(rng()%180),s==0||rng()%3});
        }
        const auto path=fit(day,left,right);
        long long best=1LL<<50;
        auto brute=[&](auto f,int t,const Walls* prev,long long x)->void{
            if(t==d){best=min(best,x+(right?ref(*prev,*right):0));return;}
            for(auto& q:day[t])if(q.permitted)f(f,t+1,&q.walls,x+q.unary+(prev?ref(*prev,q.walls):0));
        };
        brute(brute,0,left,0);assert(path.cost==best);
        const int n=1+rng()%7,W=1+rng()%10,H=1+rng()%9;
        vector<int> a(n);for(auto& q:a)q=1+rng()%65;
        rail_subset::Strip strip(a,W);
        for(unsigned m=1;m<(1U<<n);++m)if(popcount(m)<=H){
            int best=1<<20;
            auto go=[&](auto f,unsigned u,int h,int cost)->void{
                if(!u){best=std::min(best,cost);return;}
                int i=countr_zero(u);
                for(int q=1;q<=h-popcount(u)+1;++q)f(f,u&(u-1),h-q,cost+max(0,a[i]-q*W));
            };
            go(go,m,H,0);assert(best==strip.loss(m,H));++alen;
        }
    }
    std::cout<<total<<" sampled interval changes, 600 complete window DPs, "<<alen<<" exact area subsets\n";
}
