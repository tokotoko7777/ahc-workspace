#define AHC061_DIFFERENTIAL
#include "region.cpp"
#include <random>
#include <iostream>
int main(){
    std::mt19937 gen(190226844);
    long long maps=0,labels=0,plans=0,looped=0;
    for(int i=0;i<1000;++i){
        Problem p;
        p.N=10;p.T=100;p.M=3+i%6;p.U=1+i%5;p.s.owner.fill(-1);
        const int m=p.M;
        for(int u=0;u<100;++u){
            p.V[u]=300+gen()%1501;
            const int x=u/10,y=u%10;
            if(x)p.adjacent[u].push_back(u-10);if(x<9)p.adjacent[u].push_back(u+10);
            if(y)p.adjacent[u].push_back(u-1);if(y<9)p.adjacent[u].push_back(u+1);
            p.s.owner[u]=(int(gen()%(m+5))-5);
            if(p.s.owner[u]<0)p.s.owner[u]=-1;
            else p.s.level[u]=1+gen()%p.U;
        }
        std::array<bool,100> occ{};
        for(int j=0;j<m;++j){
            int c=gen()%100;while(occ[c])c=(c+1)%100;
            p.s.owner[c]=j;p.s.level[c]=1+gen()%p.U;p.s.piece[j]=c;occ[c]=true;
        }
        const auto b=p.compact(p.s);
        const int target=gen()%100;
        for(int q=0;q<m;++q){
            const auto d=p.route_dist(b,q,p.s.piece[q],false),r=p.route_dist(b,q,target,true);
            std::array<int,100> d0,r0;
            d0.fill(Problem::route_inf);r0.fill(Problem::route_inf);
            d0[p.s.piece[q]]=0;r0[target]=0;
            auto c=[&](int u){int x=p.s.owner[u];return x==q?0:x<0?1:p.s.level[u];};
            for(int t=0;t<100;++t){
                bool change=false;
                for(int u=0;u<100;++u)for(int v:p.adjacent[u]){
                    if(d0[u]+c(v)<d0[v])d0[v]=d0[u]+c(v),change=true;
                    if(r0[v]+c(v)<r0[u])r0[u]=r0[v]+c(v),change=true;
                }
                if(!change)break;
            }
            assert(d[target]==r[p.s.piece[q]]);
            for(int u=0;u<100;++u){assert(d[u]==d0[u]&&r[u]==r0[u]);labels+=2;}
            maps+=2;
        }
        std::vector<std::pair<double,int>> ranked;
        for(int a:p.allowed(p.s,0))ranked.emplace_back(p.V[a],a);
        std::sort(ranked.rbegin(),ranked.rend());
        p.route=p.make_region_plan(b,ranked,i%33);
        if(p.route.goal<0)continue;
        ++plans;
        const int a=p.route.first;
        assert((p.legal(b,0)&p.bit(a))&&p.entry_cost(b,0,a)==1&&p.route.steps==p.route.back[a]+1);
        assert(p.route.steps>=2&&p.route.steps<=6);
        const auto own_dist=p.route_dist(b,0,b.piece[0],false);
        for(int j=1;j<m;++j)assert(p.route_dist(b,j,b.piece[j],false)[p.route.goal]>=own_dist[p.route.goal]-1);
        std::array<Problem::Greedy,8> foe;
        for(int j=1;j<m;++j)foe[j].legal_mask=p.legal(b,j);
        const int c=p.advance_region(b,foe);
        if(c>=0){assert(p.legal(b,0)&p.bit(c));++looped;}
    }
    assert(labels>=1000000&&maps>=2000&&plans>=10&&looped>=10);
    std::cout<<"maps "<<maps<<" exact labels "<<labels<<" initial plans "<<plans<<" first follow valid "<<looped<<"\n";
}
