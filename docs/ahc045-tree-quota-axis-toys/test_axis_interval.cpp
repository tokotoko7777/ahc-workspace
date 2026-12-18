#pragma GCC optimize("O3")
#include "axis_ordinal.hpp"
#include <random>
#include <iostream>
using namespace axis_ordinal045;
int main(){
    std::mt19937 rng(429155);
    int64_t visits=0;
    for(int i=0;i<5000;++i){
        const int u=rng()%7,axis=rng()%2,lo=int(rng()%30)-13,hi=lo+int(rng()%25),at=lo+int(rng()%(hi-lo+1));
        std::array<Pt,7> p;
        for(auto& x:p)for(int& z:x)z=int(rng()%51)-25;
        std::vector<Constraint> cs;
        std::vector<std::pair<int,int>> ev;
        for(int q=0;q<16;++q){
            int a,b,c,d;
            do{
              a=rng()%7;b=rng()%7;c=rng()%7;d=rng()%7;
              if(a>b)std::swap(a,b);
              if(c>d)std::swap(c,d);
            }while(a==b||c==d||std::pair{a,b}==std::pair{c,d}||(a!=u&&b!=u&&c!=u&&d!=u));
            const bool strict=std::pair{a,b}<std::pair{c,d};
            cs.push_back({a,b,c,d,strict});
            auto r=allowed(cs.back(),p,u,axis,lo,hi);
            for(int k=0;k<r.n;++k){ev.emplace_back(r.items[k].lo,1);ev.emplace_back(r.items[k].hi+1,-1);}
            const int original=p[u][axis];
            for(int x=lo;x<=hi;++x){
                ++visits;
                p[u][axis]=x;
                bool want;
                if((a==u||b==u)&&(c==u||d==u))want=dist2(p[c],p[d])<=dist2(p[a],p[b]);
                else want=exact(cs.back(),p);
                bool yes=false;
                for(int k=0;k<r.n;++k)yes|=r.items[k].lo<=x&&x<=r.items[k].hi;
                assert(want==yes);
            }
            p[u][axis]=original;
        }
        Choice best={lo,-1};
        for(int x=lo;x<=hi;++x){
            p[u][axis]=x;int ok=0;
            for(auto c:cs){
                if((c.ea==u||c.eb==u)&&(c.fa==u||c.fb==u))
                    ok+=dist2(p[c.fa],p[c.fb])<=dist2(p[c.ea],p[c.eb]);
                else ok+=exact(c,p);
            }
            if(ok>best.score||(ok==best.score&&std::pair{std::abs(x-at),x}<std::pair{std::abs(best.x-at),best.x}))
                best={x,ok};
        }
        auto actual=pick(lo,hi,at,ev);
        assert(actual.x==best.x&&actual.score==best.score);
    }
    std::cout<<"5000 sweeps, "<<visits<<" axis-condition reference queries\n";
}

