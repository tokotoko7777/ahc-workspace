#pragma GCC optimize("O3")
#include "../library/earliest-window-coverage.hpp"
#include <iostream>
#include <random>
int main(){
    using namespace earliest_window;
    std::mt19937 rng(69058219);
    int compare=0;
    for(int i=0;i<900;++i){
        int n=3+rng()%12,k=1+rng()%n,a=n-k+1,until=1+rng()%90;
        std::vector<int> free(n*n);for(int& z:free)z=rng()%9?int(rng()%63):NEVER;
        auto live=free;std::vector<char> mark(n*n);
        for(int j=0;j<n;++j){
            const int v=rng()%free.size();if(free[v]==0){mark[v]=1;live[v]=until;}
        }
        const auto old=anchors(free,n,k),after=anchors(live,n,k);
        auto moved=old;
        std::vector<int> ref(n*n,NEVER),ref2(n*n,NEVER);
        for(int u=0;u<a;++u)for(int v=0;v<a;++v){
            int t=0,m=0;bool hit=false;
            for(int x=u;x<u+k;++x)for(int y=v;y<v+k;++y){
                const int w=x*n+y;
                t=std::max(t,free[w]);m=std::max(m,live[w]);hit|=mark[w];
            }
            if(hit)moved[u*a+v]=std::max(moved[u*a+v],until);
            assert(t==old[u*a+v]&&m==after[u*a+v]);
            for(int x=u;x<u+k;++x)for(int y=v;y<v+k;++y){
                int w=x*n+y;
                ref[w]=std::min(ref[w],t);ref2[w]=std::min(ref2[w],m);
            }
        }
        assert(moved==after);
        const auto b=coverage(old,n,k),c=coverage(after,n,k);
        assert(b==ref&&c==ref2);
        auto [base,delta]=opportunity(b,c,0,until);
        long long b2=0,d2=0;
        for(int t=0;t<until;++t)for(int v=0;v<n*n;++v){
            b2+=ref[v]<=t;d2+=ref[v]<=t&&ref2[v]>t;
        }
        assert(base==b2&&delta==d2);
        compare+=n*n;
    }
    std::cout<<compare<<" grid cells: anchors, covering-window earliest availability, and time integration all exact\n";
}
