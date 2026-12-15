#define AHC034_LOANS_TEST
#include "loan.cpp"
#include <map>

using namespace soil;
struct Brute {
    const Problem& p;
    const Route& route;
    const Occurrence o;
    const Mode mode;
    int M;
    map<vector<int>,ll> cache;
    array<int,V> h;
    static constexpr ll BIG=(1LL<<55);

    Brute(const Problem& pp,const Route& r,Mode a)
       :p(pp),route(r),o(r),mode(a),M(total_supply(pp)),h(pp.height){}

    ll dfs(int t,int load){
        if(t==int(route.size())){
            if(load||any_of(h.begin(),h.end(),[](int x){return x!=0;}))return BIG;
            return 0;
        }
        vector<int> key{t,load};
        for(int i=0;i<V;++i)if(o.count[i])key.push_back(h[i]);
        if(auto at=cache.find(key);at!=cache.end())return at->second;
        ll best=BIG;
        const int u=route[t],save=h[u];
        for(int d=-load;d<=M-load;++d){
            if(mode==Sign){
                if(p.height[u]>=0&&(d<0||d>save))continue;
                if(p.height[u]<0&&(d>0||d<save))continue;
            }
            if(mode==Store&&save-d<min(0,p.height[u]))continue;
            if(t==o.last[u]&&d!=save)continue;
            h[u]-=d;
            ll z=dfs(t+1,load+d);
            h[u]+=d;
            if(z==BIG)continue;
            best=min(best,z+abs(d)+(t+1<int(route.size())?100+load+d:0));
        }
        cache[std::move(key)]=best;
        return best;
    }
};

Problem problem(){
    Problem p;
    for(int a=0;a<V;++a)for(int b=0;b<V;++b)p.dist[a][b]=distance_manhattan(a,b);
    return p;
}
int main(){
    {
        auto p=problem();p.height[1]=-1;p.height[21]=1;
        Route r{0,1,21,20,0};
        Occurrence o(r);
        assert(!sign_feasible(p,r,o)&&loan_feasible(p,r,o));
        assert(allocate(p,r,Sign,Time::max(),false).status==0);
        assert(allocate(p,r,Store,Time::max(),false).status==0);
        auto f=allocate(p,r,Loan,Time::max(),false);
        assert(f.status==1&&f.cost.value()==407&&f.cost.borrow==1);
    }
    {
        auto p=problem();p.height[0]=1;p.height[21]=-1;
        Route r{0,1,2,3,2,1,21};
        auto s=allocate(p,r,Sign,Time::max(),false);
        auto a=allocate(p,r,Store,Time::max(),false);
        auto b=allocate(p,r,Loan,Time::max(),false);
        assert(s.status==1&&a.status==1&&b.status==1);
        assert(s.cost.value()==608&&a.cost.value()==606&&b.cost.value()==606);
    }
    mt19937 g(340632);
    array<int,3> yes{},no{};
    int versus=0,store_better=0,loan_better=0,open=0;
    auto p=problem();
    for(int i=0;i<1200;++i){
        p.height.fill(0);
        const int l=3+g()%8;
        Route r{0};
        for(int j=1;j<l;++j){
            const int a=r.back(),y=a/N,x=a%N;
            vector<int> n;
            if(y>0)n.push_back(a-N);if(x>0)n.push_back(a-1);
            if(y<2)n.push_back(a+N);if(x<2)n.push_back(a+1);
            r.push_back(n[g()%n.size()]);
        }
        for(int j=0;j<2;++j){
            ++p.height[r[g()%r.size()]];
            --p.height[i%7?r[g()%r.size()]:(g()%3)*N+g()%3];
        }
        const Occurrence o(r);
        const bool m=sign_feasible(p,r,o),b=loan_feasible(p,r,o);
        array<ll,3> cost{};
        for(int k=0;k<3;++k){
            const Mode z=Mode(k);
            auto got=allocate(p,r,z,Time::max(),false);
            ll want=Brute(p,r,z).dfs(0,0);
            const bool ok=want!=Brute::BIG;
            assert(ok==(got.status==1));
            if(z==Sign||z==Store)assert(ok==m);
            if(z==Loan)assert(ok==b);
            if(ok){assert(got.cost.value()==want);++yes[k];}
            else ++no[k];
            cost[k]=want;++versus;
        }
        if(cost[1]<cost[0])++store_better;
        if(cost[2]<cost[1])++loan_better;
        if(b&&!m)++open;
    }
    cout<<"MATCH "<<versus<<" brute checks; feasible "<<yes[0]<<'/'<<yes[1]<<'/'<<yes[2]
        <<" infeasible "<<no[0]<<'/'<<no[1]<<'/'<<no[2]<<" for monotone/storage/loans\n";
    cout<<"GATE same for storage; true loan-only feasible "<<open
        <<"; storage improvement "<<store_better<<"; loan improvement "<<loan_better<<'\n';
    cout<<"fixtures: empty-cell borrowing 407; storage loop 608 to 606\n";
}
