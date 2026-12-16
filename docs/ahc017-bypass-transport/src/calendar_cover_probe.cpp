#define AHC017_NO_MAIN
#include "engine-repriced.cpp"
#include <fstream>
#include <bit>
namespace cover17 {
using Mask=std::vector<uint64_t>;
struct Column{int parent;I64 cost;Mask roads;};
struct Search{
    static constexpr I64 inf=(1LL<<59);
    std::vector<std::vector<Column>> rows;
    std::vector<int> best,current;
    Mask used,all;
    long long nodes=0,cheap=0,unreachable=0,infeasible=0;bool timed=false;
    I64 score=inf;
    TP deadline;
    int budget=12000;
    explicit Search(int d,int m):rows(d),best(d,-1),current(d,-1),used((m+63)/64),all(used.size(),~0ULL){
        if(m%64)all.back()=(1ULL<<(m%64))-1;
    }
    bool disjoint(const Mask& a,const Mask& b)const{
        for(size_t j=0;j<a.size();++j)if(a[j]&b[j])return false;
        return true;
    }
    void dfs(unsigned remain,I64 cost){
        if(timed)return;
        if(++nodes>budget||((nodes&31)==0&&SearchClock::now()>=deadline)){timed=true;return;}
        if(!remain){
            if(used==all&&cost<score){best=current;score=cost;}
            return;
        }
        int pick=-1,small=99;
        I64 floor=cost;
        Mask supported=used;
        for(unsigned r=remain;r;r&=r-1){
            int d=std::countr_zero(r),m=0;I64 least=inf;
            for(const auto& c:rows[d])if(disjoint(c.roads,used)){
                ++m;least=std::min(least,c.cost);
                for(size_t j=0;j<used.size();++j)supported[j]|=c.roads[j];
            }
            if(!m){++infeasible;return;}
            if(m<small){small=m;pick=d;}
            floor+=least;
            if(floor>=score){++cheap;return;}
        }
        if(supported!=all){++unreachable;return;}
        for(const auto& c:rows[pick])if(disjoint(c.roads,used)){
            for(size_t j=0;j<used.size();++j)used[j]^=c.roads[j];
            current[pick]=c.parent;
            dfs(remain^(1u<<pick),cost+c.cost);
            for(size_t j=0;j<used.size();++j)used[j]^=c.roads[j];
        }
    }
};
}
#ifndef AHC017_COVER_NO_MAIN
int main(int argc,char** argv){
    if(argc<4)return 2;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Roads r;if(!r.read())return 3;
    Graph g(r);std::vector<std::pair<int,int>> xy(r.n);
    for(auto& q:xy)std::cin>>q.first>>q.second;
    const int parents=argc-1;auto roots=sparse17::balanced(xy);
    std::vector<std::vector<int>> colors(parents,std::vector<int>(r.m));
    for(int i=0;i<parents;++i){
        std::ifstream f(argv[i+1]);std::vector<int> used(r.d);
        for(int& d:colors[i]){f>>d;--d;assert(d>=0&&d<r.d);++used[d];}
        assert(*std::max_element(used.begin(),used.end())<=r.k);
    }
    std::vector<int> variable;
    for(int e=0;e<r.m;++e){
        bool diff=false;
        for(int i=1;i<parents;++i)diff|=colors[i][e]!=colors[0][e];
        if(diff)variable.push_back(e);
    }
    cover17::Search exact(r.d,variable.size());
    std::vector<I64> parent_price(parents);
    int option_count=0;
    auto start=SearchClock::now();
    for(int j=0;j<parents;++j){
        Distances work(g,colors[j]);
        std::vector<cover17::Mask> mask(r.d,cover17::Mask(exact.used.size()));
        for(size_t t=0;t<variable.size();++t)mask[colors[j][variable[t]]][t/64]|=1ULL<<(t%64);
        for(int d=0;d<r.d;++d){
            I64 cost=0;int identical=-1;
            for(const auto& c:exact.rows[d])if(c.roads==mask[d]){identical=c.parent;cost=c.cost;break;}
            if(identical<0){
                for(int k=0;k<6;++k){
                    int t=(k*3+1)%roots.count;bool conn=false;
                    cost+=I64(roots.weight[t])*work.full_sum(roots.source[t],d,&conn);assert(conn);
                }
                exact.rows[d].push_back({j,cost,std::move(mask[d])});++option_count;
            }
            parent_price[j]+=cost;
        }
    }
    for(auto& row:exact.rows)std::sort(row.begin(),row.end(),[](const auto& a,const auto& b){
        return std::pair(a.cost,a.parent)<std::pair(b.cost,b.parent);
    });
    int before=std::min_element(parent_price.begin(),parent_price.end())-parent_price.begin();
    std::fill(exact.best.begin(),exact.best.end(),before);exact.score=parent_price[before];
    const I64 initial=exact.score,price_us=batch17::micro(start);
    start=SearchClock::now();exact.deadline=start+std::chrono::milliseconds(160);
    exact.dfs((1u<<r.d)-1,0);
    const I64 cover_us=batch17::micro(start);
    std::vector<int> out(r.m,-1);std::vector<int> keep(r.d);
    for(int d=0;d<r.d;++d)for(int e=0;e<r.m;++e)if(colors[exact.best[d]][e]==d){
        assert(out[e]<0);out[e]=d;++keep[d];
    }
    assert(std::none_of(out.begin(),out.end(),[](int d){return d<0;}));
    for(int d=0;d<r.d;++d)assert(keep[d]<=r.k);
    for(int e=0;e<r.m;++e)std::cout<<out[e]+1<<(e+1==r.m?'\n':' ');
    std::cerr<<"cover_variables="<<variable.size()<<" cover_options="<<option_count
        <<" cover_cost="<<exact.score<<" cover_parent_cost="<<initial<<" cover_parent="<<before
        <<" cover_gain="<<initial-exact.score<<" cover_nodes="<<exact.nodes
        <<" cover_timeouts="<<exact.timed<<" cover_price_us="<<price_us<<" cover_search_us="<<cover_us
        <<" cover_lower="<<exact.cheap<<" cover_impossible="<<exact.infeasible
        <<" cover_missing="<<exact.unreachable<<'\n';
}
#endif
