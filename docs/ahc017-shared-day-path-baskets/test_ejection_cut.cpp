#pragma GCC optimize("O3")
#define AHC017_NO_MAIN 1
#define AHC017_PAIR_RESET 2
#define AHC017_PAIR_RESET_SORT 1
#define AHC017_FIXED_PROPOSALS 1
#include "engine-ejection.cpp"
I64 get_floyd(const Roads& r,const std::vector<int>& x,int day,const Sites& s){
    constexpr int oo=100'000'000;
    int d[15][15]{};
    for(int i=0;i<r.n;++i)for(int j=0;j<r.n;++j)d[i][j]=i==j?0:oo;
    for(int e=0;e<r.m;++e)if(x[e]!=day){
        const auto z=r.e[e];d[z.a][z.b]=d[z.b][z.a]=std::min(d[z.a][z.b],z.w);
    }
    for(int k=0;k<r.n;++k)for(int i=0;i<r.n;++i)for(int j=0;j<r.n;++j)
        d[i][j]=std::min(d[i][j],d[i][k]+d[k][j]);
    I64 weight=0;
    for(int i=0;i<s.count;++i)for(int v=0;v<r.n;++v){
        int a=d[s.source[i]][v];if(a>=oo)return share17::INF;
        weight+=I64(a)*s.weight[i];
    }
    return weight;
}
int main(){
    std::mt19937 rng(16161617u);
    int proposals=0,accepted=0,rejected=0,cut=0;
    for(int trial=0;trial<2000;++trial){
        Roads r;r.n=6+rng()%8;r.d=5;r.adj.resize(r.n);r.seen.resize(r.n);r.bfs.resize(r.n);
        std::vector<int> x;
        auto graph_edge=[&](int a,int b,int day){
            const int id=r.e.size();
            r.e.push_back({a,b,2+int(rng()%60)});
            r.adj[a].emplace_back(b,id);r.adj[b].emplace_back(a,id);
            x.push_back(day);
        };
        for(int i=0;i<r.n;++i)graph_edge(i,(i+1)%r.n,-1);
        for(int i=0;i<r.n+int(rng()%r.n);++i){
            const int a=rng()%r.n,b=(a+2+rng()%(r.n-2))%r.n;
            graph_edge(a,b,-1);
        }
        r.m=x.size(); r.d=3+int(rng()%3);
        r.k=(r.m+r.d-1)/r.d+int(rng()%2);
        std::vector<int> cap(r.d),order(r.m);std::iota(order.begin(),order.end(),0);
        std::shuffle(order.begin(),order.end(),rng);
        bool found_start=true;
        for(int e:order){
            const int beg=rng()%r.d; int chosen=-1;
            for(int a=0;a<r.d;++a){const int d=(beg+a)%r.d;if(cap[d]>=r.k)continue;
                x[e]=d;
                if(r.reaches(x,d,e)){chosen=d;break;}
            }
            if(chosen<0){found_start=false;break;}
            ++cap[chosen];
        }
        if(!found_start)continue;
        const Graph g(r);Distances sys(g,x);Sites s{};
        s.count=5;
        for(int i=0;i<s.count;++i)s.source[i]=i,s.weight[i]=1+rng()%7;
        std::vector<Tree> tree(r.d*s.count);
        I64 cost=0;
        for(int i=0;i<r.d;++i)for(int j=0;j<s.count;++j){
            auto& t=tree[i*s.count+j];
            assert(sys.initialize(t,s.source[j],i));cost+=I64(s.weight[j])*t.sum;
        }
        bundle17::Bucket index(r.d,x);std::vector<unsigned> ver(r.d,1);
        sparse17::Price guide{r,g,s,tree,x,cap,index,s.count};
        reset17::Reset live(s.count);
        SearchStats stats;
        std::vector<int> best=x;
        for(int iter=0;iter<5;++iter){
            int a=rng()%r.m,b=rng()%r.m;
            Proposal p{a,b,x[a],x[b],true};
            if(x[a]==x[b])continue;
            ++proposals;
            const auto old=x;
            const auto old_load=cap;
            auto before=cost;
            const bool accept=live.try_for(r,g,s,tree,sys,guide,x,cap,index,ver,p,TP{},stats,cost,best);
            if(accept){assert(cost<before&&best==x);++accepted;}
            else{assert(x==old&&cap==old_load&&cost==before);++rejected;}
            std::vector<int> found(r.m);
            I64 full=0;
            for(int d=0;d<r.d;++d){
                assert(cap[d]==std::count(x.begin(),x.end(),d)&&cap[d]<=r.k);
                for(int i=0;i<int(index.lists[d].size());++i){
                    const int e=index.lists[d][i];assert(index.pos[e]==i&&x[e]==d);++found[e];
                }
                const I64 exact=get_floyd(r,x,d,s);
                assert(exact<share17::INF);
                full+=exact;
                for(int j=0;j<s.count;++j)assert(sys.full_sum(s.source[j],d)==tree[d*s.count+j].sum);
            }
            assert(full==cost&&std::all_of(found.begin(),found.end(),[](int a){return a==1;}));
        }
    }
    assert(reset17::profile.eject_cut>0);
    std::cout<<proposals<<" complete pair rebuild checks, "<<accepted<<" accepts, "<<rejected<<" rollback, "
        <<reset17::profile.moved<<" changed repair assignments, "<<reset17::profile.eject_wins<<" exact ejections, "<<reset17::profile.eject_cut<<" cut triggers\n";
}
