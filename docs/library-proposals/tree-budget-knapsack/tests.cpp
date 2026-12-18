#include "tree_budget_portfolio.hpp"
#include <iostream>
#include <random>
#include <functional>

int main(){
    constexpr int N=9,K=9;
    using Model=portfolio::Forest<N,K>;
    std::mt19937 rng(21928191);
    int total=0,states=0;
    for(int rep=0;rep<3300;++rep){
        Model p;
        constexpr int root=N-1;
        int sz=2+rep%7;
        p.node[root]={-1,0,0,0,0};
        for(int j=0;j<sz;++j){
            int u=rng()%(j+1);if(u==j)u=root;
            p.node[j]={u,(int)(rng()%4),(int)(rng()%61)-20,(int)(rng()%3),(int)(rng()%51)-14};
        }
        assert(p.go()&&p.reachable==sz+1);
        Model::Row truth=Model::unreachable();
        std::array<int,N> f{},b{};f.fill(Model::BAD);b.fill(Model::BAD);
        std::array<bool,N> used{};used[root]=true;
        std::array<int,N> upgrade{};
        const auto examine=[&](auto&& self,int i,int spent,int val)->void {
            if(spent>K)return;
            if(i==sz){
                ++states;
                truth[spent]=std::max(truth[spent],val);
                for(int j=0;j<sz;++j)if(used[j]){
                    f[j]=std::max(f[j],val);
                    if(upgrade[j])b[j]=std::max(b[j],val);
                }
                return;
            }
            used[i]=false;upgrade[i]=0;
            self(self,i+1,spent,val);
            const auto q=p.node[i];
            if(!used[q.parent])return;
            used[i]=true;
            for(int j=0;j<=q.units;++j){
                upgrade[i]=j;
                self(self,i+1,spent+q.cost+j,val+q.reward+j*q.unit_reward);
            }
            used[i]=false;upgrade[i]=0;
        };
        examine(examine,0,0,0);
        assert(p.best==Model::max_score(truth)&&p.down[root]==truth);
        for(int x=0;x<sz;++x){
            assert(p.forced_node[x]==f[x]&&p.forced_upgrade[x]==b[x]);++total;
            for(bool bank:{false,true}){
                Model::Certificate c;
                const bool ok=p.reconstruct(c,x,bank);
                assert(ok==((bank?b[x]:f[x])>Model::BAD));
                if(!ok)continue;
                int spent=0,gain=0;
                for(int v=0;v<sz;++v)if(c.selected[v]){
                    auto n=p.node[v];
                    assert(c.selected[n.parent]&&c.upgrades[v]<=n.units);
                    spent+=n.cost+c.upgrades[v];
                    gain+=n.reward+c.upgrades[v]*n.unit_reward;
                }
                assert(spent==c.spent&&spent<=K&&gain==c.value&&gain==(bank?b[x]:f[x]));
            }
        }
    }
    Model broken;broken.node[8]={-1,0,0,0,0};broken.node[0]={1,1,1,0,0};broken.node[1]={0,1,1,0,0};
    assert(!broken.go());
    broken.node[1]={-2,0,0,0,0};assert(!broken.go());
    Model numeric;numeric.node[8]={-1,0,0,0,0};
    numeric.node[0]={8,1,2147483647,0,0};assert(!numeric.go());
    numeric.node[0]={8,-1,1,0,0};assert(!numeric.go());
    numeric.node[0]={8,2147483647,1,1,1};assert(numeric.go()&&numeric.forced_node[0]==Model::BAD);
    Model::Certificate absent;
    assert(!numeric.reconstruct(absent,-2,false)&&!numeric.reconstruct(absent,-1,true));
    // Connector 0 buys both 1 and 2. A given budget cannot charge it twice.
    Model pick;pick.node[8]={-1,0,0,0,0};
    pick.node[0]={8,2,1,0,0};pick.node[1]={0,1,12,0,0};pick.node[2]={0,1,14,0,0};
    pick.node[3]={8,1,10,0,0};pick.node[4]={8,0,0,2,6};
    assert(pick.go());
    assert(pick.down[8][4]==27 && pick.down[8][5]==37 && pick.forced_upgrade[4]==49);
    std::cout<<"forest exact masks/fixed upgrades: "<<total<<" checks on "<<states<<" feasible allocations\n";
}
